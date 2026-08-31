# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Qué es este proyecto

**Walking Through the Black** — mod de accesibilidad para jugadores ciegos de *Kenshi*.
Cuarto proyecto de una serie: sigue a *Fear & Hunger 1*
(`D:\repos\project_accessibility`, terminado), *Graveyard Keeper*
(`D:\repos\grabeyard_keeper_accessibility`) y *The Unseen Banner* / Battle Brothers
(`D:\repos\battle brothers`), de donde se portan directamente los patrones de voz,
sonar, localización e instalación.

El idioma del proyecto es el **español** (docs y conversación). Los textos que el mod
**dice** al jugador son **inglés por defecto**, traducibles vía `L10n`. Los mensajes de
commit, **en inglés**.

**El juego original no se toca.** Todo lo que el mod aporta vive en
`Kenshi\mods\WalkingThroughTheBlack\`. Las únicas dos escrituras fuera de esa carpeta
son una línea en `Plugins_x64.cfg` y otra en `data\mods.cfg`, ambas con copia de
seguridad, idempotentes y registradas en un manifiesto.

**Licencia: GPL-3.0**, y no es negociable: el plugin enlaza contra KenshiLib, que es
GPLv3 y exige que sus plugins también lo sean.

### Las tres formas del nombre — no inventar variantes

| Uso | Forma |
|---|---|
| Texto para humanos, voz, README | `Walking Through the Black` |
| Identificador técnico: carpeta de mod, `.dll`, `.mod`, manifiesto | `WalkingThroughTheBlack` |
| Nombres cortos: `.bak`, prefijos de log | `wttb` |

## Estado actual (1 sep 2026)

**Fase 0 en curso. Todavía no hay código.** Lo que existe:

- `docs/pasos-iniciales.md` — **el documento de referencia. Leerlo antes de planificar
  cualquier trabajo.** Hechos verificados de la máquina, decisión de arquitectura,
  contrato de instalación y el orden de la Fase 0 (P0-0 … P0-6).
- `docs/primer-mod.md` — el paso inmediato: P0-3, el mod que dice nombre y versión.
- `plugin/Tolk.dll` + `plugin/nvdaControllerClient64.dll`, **x64**.
- `LICENSE` (GPL-3.0), `.gitignore`, este archivo.

Lo que **no** existe todavía y no hay que dar por hecho: `src/`, `mod/`, `installer/`,
`packaging/`, ni ningún `.bat`. Los comandos de la sección siguiente son el destino,
no el presente.

Bloqueante inmediato: **falta el toolset `v100`** (compilador VC++ 2010 x64). VS
Community 2026 con C++ ya está instalado, pero solo ofrece v150-v180. Ver
`docs/primer-mod.md`.

## Comandos (destino; ninguno existe aún)

```bash
# Compilar el plugin (Release x64, toolset v100 — Debug está roto en este stack)
msbuild src/WalkingThroughTheBlack.sln /p:Configuration=Release /p:Platform=x64

# Instalar en la copia de Steam para probar
./dev_install.bat

# Retirarlo dejando el juego como vino
./dev_uninstall.bat

# Armar la release distribuible en releases/
./build-release.bat
```

No hay tests, y no los habrá en el sentido habitual: la verificación es auditiva
(ver más abajo).

## Arquitectura

Kenshi es C++ propio sobre OGRE 3D + PhysX, sin scripting expuesto y con la UI en
**MyGUI**. La vía es un **plugin nativo in-process**:

```
kenshi_x64.exe
  └─ Ogre lee Plugins_x64.cfg
       └─ RE_Kenshi.dll        (inyección + sistema de plugins)
            └─ KenshiLib.dll   (estructuras del juego + hooks multiplugin)
                 └─ WalkingThroughTheBlack.dll   ← nuestro código
                      ├─ MyGUI  (leer el árbol de widgets)
                      ├─ hooks  (daño, diálogo, selección, ...)
                      └─ Tolk.dll vía LoadLibrary → NVDA / SAPI
```

La diferencia estructural con Battle Brothers: **la voz vive dentro del proceso del
juego**, así que **no hace falta app compañera ni `play.bat`**. El jugador lanza Kenshi
desde Steam como siempre. Esto se confirma o se cae en P0-3; si se cae, el Plan B
(named pipe + compañera .NET) está diseñado en `docs/pasos-iniciales.md` §2.2 y §4.7.

Un plugin se instala **como un mod normal de Kenshi**: `mods\WalkingThroughTheBlack\`
con el `.dll`, un `RE_Kenshi.json` (`{"Plugins":["WalkingThroughTheBlack.dll"]}`) y un
`.mod` de 46 bytes (cabecera FCS vacía). Punto de entrada:
`__declspec(dllexport) void startPlugin()`.

## Convenciones que vienen de sangre derramada

Salieron de bugs reales en F&H1, Graveyard Keeper y Battle Brothers. No reinventarlas:

- **Dos canales de voz, nunca uno.** *Interrupt* (el último gana) para foco y
  navegación; **cola FIFO** (no se descarta nada) para eventos de juego. Un interrupt
  vacía la cola. Tratarlo todo igual fue el peor bug de F&H1.
- **De-duplicar en la capa de voz**, no en cada hook (ventana de 0,15 s): dos fuentes
  independientes describirán el mismo evento en el mismo frame.
- **La capa de voz nunca tira el proceso**, y aquí importa el doble: corremos *dentro*
  del juego, así que un fallo nuestro es un crash del juego con la partida sin guardar.
  Todo pasa por un `Speech` único; si Tolk falla, degrada a silencio.
- **`clean()` central antes de hablar**, en un solo sitio, nunca en el hook.
- **Leer el texto ya renderizado** (el `Caption` del widget MyGUI), no reconstruirlo
  desde claves de localización. Ir a los datos del FCS solo cuando el dato no esté en
  pantalla.
- **Ningún string hablado se hardcodea en un hook**: va a `L10n`, inglés por defecto.
  Saltárselo costó una auditoría entera en F&H1.
- **Hookear el punto de embudo**, no pantalla a pantalla. Candidatos aquí: la creación
  de ventanas MyGUI y el sistema de mensajes/eventos del juego.
- **Toda constante afinable va a config** (rangos, cadencias, volúmenes, teclas).

Y las dos específicas de este stack, que dicen los propios autores del SDK:

- **Usar `KenshiLib::AddHook`**, nunca MinHook ni Detours de terceros: el sistema de
  KenshiLib está diseñado para que varios plugins hookeen la misma función sin pisarse.
- **No tocar MyGUI desde hilos que no sean el de UI.** La mayoría de sus funciones no
  son thread-safe y el resultado son cuelgues intermitentes. El patrón correcto lo
  enseña el ejemplo *Kill Button*: hookear el constructor de `TitleScreen` y crear la
  UI **sincrónicamente** en el hilo de UI del juego.

Y una de este proyecto:

- **La carpeta del juego no se toca a mano NUNCA.** El único camino hacia
  `C:\Program Files (x86)\Steam\steamapps\common\Kenshi` son `dev_install.bat` /
  `dev_uninstall.bat` en desarrollo e `install.bat` / `uninstall.bat` en release. Aquí
  no hay copia local del juego (11,47 GB, y no hace falta: el mod cabe entero en
  `mods\`), así que se trabaja contra la copia de Steam — con más razón para que solo
  la toquen scripts auditables y reversibles.

## Disciplina de verificación

**Nada está hecho hasta oírlo con NVDA en el juego.** Compilar sin errores no es
verificar; el usuario es jugador ciego real y es quien valida. Al terminar un ítem,
pedir confirmación auditiva explícita antes de darlo por bueno o hacer commit.

## Commits

- Mensajes **en inglés**, cuerpo explicando el porqué.
- **Sin co-autoría**: no añadir `Co-Authored-By`, ni "Generated with Claude Code", ni
  ningún trailer. El único autor es `alfred <24488209+aefren@users.noreply.github.com>`.
