# Banco de sonidos del sonar

## Ampliación del 24 sep 2026

animal1.wav, aportado por el jugador, se asigna al radar de animales de Alt+N.
Es PCM mono de 16 bits a 48.000 Hz y se distribuye sin conversión. Usa un canal
independiente del radar de neutrales y de los demás radares.

## Ampliación del 16 sep 2026

Alt+M incluye Focus 6 (PCM mono de 16 bits, 48.000 Hz, 420 ms) y Focus 7
(PCM mono de 16 bits, 44.100 Hz, 937,506 ms). Focus 6 se conserva; Focus 7
se convierte de estéreo a mono, con original en `build/focus67-originals/`.
El radar de neutrales pasa a `unit1.wav`, por indicación del jugador, sin
conversión (PCM mono de 16 bits, 44.100 Hz, 90 ms).
Ver [comprobaciones y prueba pendiente](../../../docs/focus67.md).

## Ampliación del 13 sep 2026

`units.wav`, aportado por el jugador, se asigna al radar de neutrales de Alt+U.

`ally1.wav`, aportado por el jugador, se asigna al radar de personajes aliados
de Alt+A. Es PCM mono de 16 bits a 48 kHz y usa un canal independiente.
Ya es PCM mono de 16 bits, 48.000 Hz y 300 ms; se distribuye sin conversión.
Su reproducción tiene propietario independiente de favoritos, enemigos y
combate. Funcionamiento confirmado por el jugador con NVDA: [radar de neutrales](../../../docs/radar-neutrales.md).

Focus 4 y Focus 5, aportados por el jugador, se incluyen en Alt+M.
Se convierten con FFmpeg a PCM mono de 16 bits y 48.000 Hz, el formato
admitido por MarkerAudio, sin recortar su duración. Los originales de esta
conversión se conservan localmente en `build/focus45-originals/`.
Las medidas y el catálogo siguientes describen el banco sintetizado original,
no estos sonidos añadidos.

## Banco original

El generador y `catalogo.csv` conservan el banco original de 20 sonidos creado
el 8 de septiembre de 2026. La carpeta contiene una selección de 12 WAV:
seis mantienen sus nombres numerados y seis usan los nombres Focus/Alert.
Los demás sonidos del catálogo se pueden regenerar, pero no están incluidos.

Correspondencias verificadas por SHA-256: Focus 1 = 20, Focus 2 = 05,
Focus 3 = 07; Alert 1 = 01, Alert 2 = 14, Alert 3 = 17. Los tres Focus ya
se usan en favoritos; Alert 2 y Alert 3 se asignan al vigía de enemigos por
círculos (más de 50 metros y hasta 50 metros, respectivamente). Alert 1 y los
seis numerados quedan para futuras asignaciones. El jugador confirma el vigía en Kenshi el 10 de septiembre; ver [vigía de enemigos](../../../docs/vigia-enemigos.md).

Todos los WAV tienen **300 ms exactos**, incluidas sus pausas internas:
14.400 muestras, PCM lineal de **16 bits**, **48.000 Hz**, **mono**.

## Timbre y acabado

Todos los osciladores son triangulares, sintetizados mediante armónicos impares
con amplitud proporcional a 1/n² y signos alternos. Se omiten los armónicos por
encima de 10 kHz para suavizar las esquinas y evitar armónicos por encima de
Nyquist. La fundamental va de 220 a 1.320 Hz. Los barridos mantienen la fase
continua; no son sucesiones de tonos cortados.

Cada nota tiene una entrada y salida suaves de seno al cuadrado. Se corrige su
componente continua dentro de la envolvente y se aplica dither TPDF al convertir
a 16 bits, desvanecido en los extremos. Las pausas y las muestras inicial y final
son cero exacto. La normalización aplica una ganancia fija a cada archivo;
conserva las diferencias internas de intensidad, como la respuesta de eco.

La relectura del PCM entregado confirma **cero muestras saturadas**. Los picos
reales medidos por FFmpeg van de **−16,6 a −10,7 dBTP**, por debajo del techo de
trabajo de −6 dBTP. No se aplica recorte, compresión ni limitador. La comodidad
y la facilidad para distinguir los sonidos quedan por comprobar de oído.

## Nivel y cómo se mide

Se utiliza **−23 LUFS ±0,1 LU como referencia de trabajo del banco**.
La [recomendación EBU R 128](https://tech.ebu.ch/publications/r128) fija −23 LUFS
para programas; no es una especificación particular para efectos de sonar.
La [medición momentánea EBU](https://tech.ebu.ch/loudness) usa ventanas de 400 ms,
más largas que estos archivos de 300 ms.

Para obtener una referencia comparable, se mide cada sonido seguido de **100 ms
de silencio**, en un único bloque de 400 ms, con `ebur128` de FFmpeg y ponderación
K. El silencio añadido solo existe en el medidor: **no se guarda en el WAV**.
El valor del catálogo es la lectura integrada de esa referencia de un bloque;
no se presenta como LUFS integrados del archivo de 300 ms aislado. Un medidor
que requiera más duración puede no mostrar un valor para el WAV sin ese relleno.
Se mide como un canal mono, con `dualmono` desactivado.

El generador mide primero para calcular la ganancia y vuelve a medir los 16 bits
releídos del archivo. `catalogo.csv` registra formato, ritmo, frecuencias,
sonoridad de referencia, pico real, pico de muestra, RMS, DC y SHA-256. FFmpeg
informa la sonoridad y el pico real con una cifra decimal.

## Catálogo para escuchar

Los nombres son propuestas de timbre, sin significado de juego asignado.
Las flechas entre frecuencias indican cambios de altura, no dirección espacial.

| Archivo | Diseño | Frecuencias |
|---|---|---|
| 01_tono_brasa.wav | Tono grave, cálido y estable | 220 Hz |
| 02_tono_ambar.wav | Tono medio grave, entrada aterciopelada | 330 Hz |
| 03_tono_faro.wav | Tono medio, sostenido y definido | 660 Hz |
| 04_tono_cristal.wav | Tono agudo que pierde intensidad suavemente | 990 Hz |
| 05_respuesta_octava.wav | Llamada grave y respuesta una octava arriba | 330 → 660 Hz |
| 06_respuesta_quinta.wav | Llamada corta y respuesta más larga | 440 → 660 Hz |
| 07_respuesta_destello.wav | Llamada grave larga y destello agudo breve | 330 → 880 Hz |
| 08_ascenso_seda.wav | Ascenso continuo y uniforme en altura musical | 260 → 780 Hz |
| 09_ascenso_chispa.wav | Ascenso que se acelera | 440 → 1.320 Hz |
| 10_descenso_profundo.wav | Descenso continuo hacia el grave | 660 → 220 Hz |
| 11_descenso_gota.wav | Descenso rápido al principio, final suave | 1.100 → 440 Hz |
| 12_beep_redondo.wav | Un beep redondo, con cuerpo y caída suave | 550 Hz |
| 13_beep_semilla.wav | Un beep más percusivo, con cola decreciente | 880 Hz |
| 14_dos_beeps_iguales.wav | Dos beeps iguales, pausa de 100 ms | 660 / 660 Hz |
| 15_dos_beeps_sincopa.wav | Dos beeps: corto y largo | 440 / 440 Hz |
| 16_dos_beeps_eco.wav | Dos beeps; el segundo tiene menos volumen | 880 / 880 Hz |
| 17_tres_beeps_iguales.wav | Tres beeps iguales, ritmo regular | 660 / 660 / 660 Hz |
| 18_tres_beeps_escalera.wav | Tres beeps que suben | 440 / 660 / 880 Hz |
| 19_tres_beeps_cascada.wav | Tres beeps que bajan | 880 / 660 / 440 Hz |
| 20_tres_beeps_pregunta.wav | Grave, agudo y resolución intermedia | 440 / 880 / 660 Hz |

## Regeneración

Desde la raíz del repositorio, con Python 3.10 o posterior, NumPy y FFmpeg en PATH:

```powershell
python tools/generate-sonar-sounds.py
```

Regenera los veinte WAV y `catalogo.csv`. Las semillas del dither son fijas para
poder reproducir el banco con las mismas versiones de las herramientas. Se puede
elegir otra carpeta con `--output`. La generación usada aquí fue Python 3.12.0,
NumPy 2.4.4 y FFmpeg `2023-01-01-git-62da0b4a74`.

Los sonidos se sintetizan desde cero; no contienen grabaciones ni assets del
juego. Licencia **GPL-3.0**, igual que el proyecto; ver [LICENSE](../../../LICENSE).
