"""Genera el banco original del sonar. Python 3.10+, NumPy y FFmpeg en PATH.

Licencia: GPL-3.0. Ver mod/sounds/sonar/README.md para el criterio de nivel.
"""

from __future__ import annotations

import argparse
import csv
import hashlib
import math
import re
import shutil
import subprocess
import wave
from dataclasses import asdict, dataclass
from pathlib import Path

import numpy as np
from numpy.typing import NDArray

RATE = 48_000
FRAMES = 14_400
METER_FRAMES = 19_200  # 300 ms de sonido + 100 ms de silencio SOLO al medir.
TARGET_LUFS = -23.0
PEAK_CEILING_DBTP = -6.0
HARMONIC_LIMIT_HZ = 10_000
FloatAudio = NDArray[np.float64]


@dataclass(frozen=True)
class Note:
    start_ms: int
    end_ms: int
    start_hz: float
    end_hz: float | None = None
    gain: float = 1.0
    attack_ms: int = 8
    release_ms: int = 20
    decay: float = 0.0
    curve: float = 1.0


@dataclass(frozen=True)
class Sound:
    name: str
    description: str
    notes: tuple[Note, ...]


@dataclass(frozen=True)
class Meter:
    lufs_400ms: float
    true_peak_dbtp: float


@dataclass(frozen=True)
class Report:
    archivo: str
    descripcion: str
    patron: str
    duracion_ms: int
    muestras: int
    frecuencia_hz: int
    bits: int
    canales: int
    lufs_referencia_400ms: float
    pico_real_dbtp: float
    pico_muestra_dbfs: float
    rms_dbfs: float
    media_dc: float
    muestras_saturadas: int
    sha256: str


SOUNDS = (
    Sound("01_tono_brasa", "Tono grave, cálido y estable", (Note(0, 300, 220, attack_ms=12, release_ms=35),)),
    Sound("02_tono_ambar", "Tono medio grave, entrada aterciopelada", (Note(0, 300, 330, attack_ms=25, release_ms=45),)),
    Sound("03_tono_faro", "Tono medio, sostenido y definido", (Note(0, 300, 660),)),
    Sound("04_tono_cristal", "Tono agudo con una caída suave de intensidad", (Note(0, 300, 990, decay=0.65, release_ms=35),)),
    Sound("05_respuesta_octava", "Llamada grave y respuesta una octava arriba", (Note(0, 130, 330), Note(160, 300, 660))),
    Sound("06_respuesta_quinta", "Llamada breve y respuesta más larga, una quinta arriba", (Note(0, 100, 440), Note(140, 300, 660))),
    Sound("07_respuesta_destello", "Llamada grave larga y respuesta aguda breve", (Note(0, 170, 330), Note(210, 300, 880, attack_ms=6, release_ms=16))),
    Sound("08_ascenso_seda", "Ascenso continuo y uniforme en altura musical", (Note(0, 300, 260, 780, attack_ms=12, release_ms=28),)),
    Sound("09_ascenso_chispa", "Ascenso que se acelera hacia un final luminoso", (Note(0, 300, 440, 1320, curve=1.7, release_ms=30),)),
    Sound("10_descenso_profundo", "Caída continua del registro medio al grave", (Note(0, 300, 660, 220, attack_ms=10, release_ms=35),)),
    Sound("11_descenso_gota", "Caída rápida al comienzo, con aterrizaje suave", (Note(0, 300, 1100, 440, curve=0.65, decay=0.5, release_ms=40),)),
    Sound("12_beep_redondo", "Un beep de ataque claro y cuerpo redondo", (Note(0, 300, 550, attack_ms=6, release_ms=55, decay=0.9),)),
    Sound("13_beep_semilla", "Un beep agudo, percusivo, con cola decreciente", (Note(0, 300, 880, attack_ms=6, release_ms=45, decay=2.2),)),
    Sound("14_dos_beeps_iguales", "Dos beeps iguales separados por una pausa amplia", (Note(0, 100, 660), Note(200, 300, 660))),
    Sound("15_dos_beeps_sincopa", "Dos beeps graves: corto y largo, ritmo desigual", (Note(0, 75, 440, attack_ms=6, release_ms=16), Note(125, 300, 440))),
    Sound("16_dos_beeps_eco", "Dos beeps agudos; el segundo responde más bajo de volumen", (Note(0, 100, 880, decay=0.6), Note(180, 300, 880, gain=0.6, decay=0.6))),
    Sound("17_tres_beeps_iguales", "Tres beeps iguales con separación regular", (Note(0, 70, 660), Note(115, 185, 660), Note(230, 300, 660))),
    Sound("18_tres_beeps_escalera", "Tres beeps que suben por un acorde abierto", (Note(0, 70, 440), Note(115, 185, 660), Note(230, 300, 880))),
    Sound("19_tres_beeps_cascada", "Tres beeps que bajan por un acorde abierto", (Note(0, 70, 880), Note(115, 185, 660), Note(230, 300, 440))),
    Sound("20_tres_beeps_pregunta", "Tres beeps: grave, agudo y resolución intermedia", (Note(0, 70, 440), Note(110, 180, 880), Note(220, 300, 660))),
)


def render_note(note: Note) -> tuple[FloatAudio, FloatAudio]:
    """Triangular por serie de Fourier; fase continua incluso en los barridos."""
    count = (note.end_ms - note.start_ms) * RATE // 1000
    end_hz = note.start_hz if note.end_hz is None else note.end_hz
    if not (0 <= note.start_ms < note.end_ms <= 300 and 100 <= min(note.start_hz, end_hz)):
        raise ValueError(f"Nota fuera de límites: {note}")
    if max(note.start_hz, end_hz) >= HARMONIC_LIMIT_HZ:
        raise ValueError(f"Frecuencia demasiado alta: {note}")
    attack = note.attack_ms * RATE // 1000
    release = note.release_ms * RATE // 1000
    if min(attack, release) < 2 or attack + release > count:
        raise ValueError(f"Envolvente fuera de límites: {note}")
    progress = np.linspace(0.0, 1.0, count)
    frequency = note.start_hz * (end_hz / note.start_hz) ** (progress ** note.curve)
    phase = np.zeros(count)
    phase[1:] = np.cumsum((frequency[:-1] + frequency[1:]) * (math.pi / RATE))
    tone = np.zeros(count)
    highest = int(HARMONIC_LIMIT_HZ / max(note.start_hz, end_hz))
    for harmonic in range(1, highest + 1, 2):
        coefficient = (8.0 / math.pi**2) * (-1) ** ((harmonic - 1) // 2) / harmonic**2
        tone += coefficient * np.sin(harmonic * phase)
    envelope = np.exp(-note.decay * progress)
    envelope[:attack] *= np.sin(np.linspace(0.0, math.pi / 2, attack)) ** 2
    envelope[-release:] *= np.sin(np.linspace(math.pi / 2, 0.0, release)) ** 2
    # Corrección de DC dentro de la envolvente: conserva cero en los extremos.
    tone -= np.sum(tone * envelope) / np.sum(envelope)
    return note.gain * tone * envelope, envelope


def synthesize(sound: Sound) -> tuple[FloatAudio, FloatAudio]:
    samples, support = np.zeros(FRAMES), np.zeros(FRAMES)
    previous_end = 0
    for note in sound.notes:
        if note.start_ms < previous_end:
            raise ValueError(f"Notas solapadas en {sound.name}")
        tone, envelope = render_note(note)
        start = note.start_ms * RATE // 1000
        samples[start:start + len(tone)] += tone
        support[start:start + len(tone)] = envelope
        previous_end = note.end_ms
    return samples, support


def measure(samples: FloatAudio, ffmpeg: str) -> Meter:
    """EBU R128 mono; un único bloque de 400 ms con 100 ms de silencio final."""
    result = subprocess.run(
        [ffmpeg, "-hide_banner", "-nostats", "-f", "f64le", "-ar", str(RATE),
         "-ac", "1", "-i", "pipe:0", "-af",
         f"apad=whole_len={METER_FRAMES},ebur128=peak=true:framelog=verbose",
         "-f", "null", "-"],
        input=samples.astype("<f8").tobytes(), capture_output=True, timeout=30,
    )
    log = result.stderr.decode("utf-8", errors="replace")
    if result.returncode:
        raise RuntimeError(f"FFmpeg no pudo medir el sonido:\n{log}")
    loudness = re.findall(r"I:\s*([-+\d.]+) LUFS", log)
    peaks = re.findall(r"Peak:\s*([-+\d.]+) dBFS", log)
    if not loudness or not peaks:
        raise RuntimeError(f"FFmpeg no devolvió sonoridad y pico real:\n{log}")
    return Meter(float(loudness[-1]), float(peaks[-1]))


def dbfs(value: float) -> float:
    if value <= 0 or not math.isfinite(value):
        raise ValueError(f"Amplitud inválida: {value}")
    return 20 * math.log10(value)


def generate(sound: Sound, output: Path, ffmpeg: str, seed: int) -> Report:
    samples, support = synthesize(sound)
    before = measure(samples, ffmpeg)
    samples *= 10 ** ((TARGET_LUFS - before.lufs_400ms) / 20)
    if not np.isfinite(samples).all() or np.max(np.abs(samples)) >= 1.0:
        raise ValueError(f"Saturación antes de cuantizar {sound.name}")
    # TPDF de dos LSB pico a pico; se desvanece en los extremos y calla en pausas.
    random = np.random.default_rng(seed)
    dither = (random.random(FRAMES) - random.random(FRAMES)) * np.minimum(support * 100, 1)
    integers = np.rint(samples * 32768 + dither)
    if np.max(np.abs(integers)) >= 32767:
        raise ValueError(f"Saturación al cuantizar {sound.name}")
    pcm = integers.astype("<i2")
    path = output / f"{sound.name}.wav"
    with wave.open(str(path), "wb") as wav:
        wav.setparams((1, 2, RATE, FRAMES, "NONE", "not compressed"))
        wav.writeframes(pcm.tobytes())
    # Volver a leer y medir el PCM entregado, no solo la señal flotante.
    with wave.open(str(path), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getnframes()) != (1, 2, RATE, FRAMES):
            raise ValueError(f"Formato incorrecto: {path}")
        decoded = np.frombuffer(wav.readframes(FRAMES), dtype="<i2").astype(np.float64) / 32768
    after = measure(decoded, ffmpeg)
    if abs(after.lufs_400ms - TARGET_LUFS) > 0.11 or after.true_peak_dbtp > PEAK_CEILING_DBTP:
        raise ValueError(f"Nivel fuera de objetivo: {sound.name}: {after}")
    if decoded[0] != 0 or decoded[-1] != 0 or np.any(decoded[support == 0] != 0):
        raise ValueError(f"Silencio o extremos incorrectos: {sound.name}")
    if abs(float(np.mean(decoded))) > 1e-5:
        raise ValueError(f"DC excesiva: {sound.name}")
    pattern = "; ".join(
        f"{n.start_ms}-{n.end_ms} ms: {n.start_hz:g}"
        + (f"->{n.end_hz:g}" if n.end_hz is not None else "")
        + f" Hz, amplitud relativa {n.gain:g}" for n in sound.notes
    )
    return Report(
        path.name, sound.description, pattern, 300, FRAMES, RATE, 16, 1,
        after.lufs_400ms, after.true_peak_dbtp,
        round(dbfs(float(np.max(np.abs(decoded)))), 3),
        round(dbfs(float(np.sqrt(np.mean(decoded**2)))), 3),
        float(np.mean(decoded)), int(np.count_nonzero(np.abs(integers) >= 32767)),
        hashlib.sha256(path.read_bytes()).hexdigest(),
    )


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path(__file__).resolve().parents[1] / "mod/sounds/sonar")
    args = parser.parse_args()
    ffmpeg = shutil.which("ffmpeg")
    if ffmpeg is None:
        raise RuntimeError("Se necesita FFmpeg en PATH para normalizar y verificar el banco.")
    names = [sound.name for sound in SOUNDS]
    if len(names) != 20 or len(set(names)) != 20:
        raise ValueError("El banco debe contener veinte identidades distintas.")
    args.output.mkdir(parents=True, exist_ok=True)
    reports = []
    for index, sound in enumerate(SOUNDS):
        report = generate(sound, args.output, ffmpeg, seed=20260908 + index)
        reports.append(report)
        print(f"{report.archivo}: 300 ms; {report.lufs_referencia_400ms:.1f} LUFS (400 ms); {report.pico_real_dbtp:.1f} dBTP", flush=True)
    if len({report.sha256 for report in reports}) != 20:
        raise ValueError("Hay archivos duplicados en el banco.")
    with (args.output / "catalogo.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(asdict(reports[0])))
        writer.writeheader()
        writer.writerows(asdict(report) for report in reports)
    print(f"Banco verificado: {len(reports)} WAV originales en {args.output.resolve()}")


if __name__ == "__main__":
    main()
