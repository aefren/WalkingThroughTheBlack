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

**Fase 0 cerrada. Hay algo instalable que habla.** P0-0 (git), P0-1 (auditoría del
juego virgen), P0-2 (RE_Kenshi v0.3.5 sobre 1.0.68), P0-3 (el mod dice su nombre y
versión), P0-4 (la capa de voz completa), P0-5 (instalador, desinstalador y
empaquetado) y P0-6 (inventario offline de la UI). Todo lo que se oye, verificado de
oído.

**Lo siguiente es la Fase 1, y su bloqueo está levantado.** `v100` está instalado
(`cl.exe` 16.00.40219.01 SP1, x64, con Windows SDK 7.1) y probado: compila los ejemplos
de KenshiLib —`KillButton` incluido, que es MyGUI + hooks— y también nuestro plugin,
a `/W4` con *warnings as errors*, dependiendo solo de `KERNEL32.dll`.

Tiene cuatro trampas, todas ya resueltas en el `.vcxproj` y en `src\compat\vc10\`, y
todas explicadas en `docs/pasos-iniciales.md` §1.2. La que hay que recordar al leer
código: **`std::to_string` en VC10 solo tiene tres sobrecargas**, así que un `DWORD` o
un `size_t` son ambiguos. Por eso existe `Text::Number`, y por eso no se usa
`std::to_string` en ningún sitio.

Las dependencias viven en `deps\` (gitignorado). Se rehacen clonando dos repos y
extrayendo Boost; **no** se ejecuta el `Setup.bat` de KenshiLib_Examples_deps, que
escribe cuatro variables de entorno de usuario. Instrucciones exactas en
`docs/pasos-iniciales.md` §7.

Lo que existe:

- `docs/pasos-iniciales.md` — **el documento de referencia. Leerlo antes de planificar
  cualquier trabajo.** Hechos verificados de la máquina, decisión de arquitectura,
  contrato de instalación y el orden de la Fase 0 (P0-0 … P0-6), con el estado de cada
  ítem al día.
- `docs/primer-mod.md` — la crónica de P0-3, con lo que costó y por qué.
- `src/WalkingThroughTheBlack/` — el plugin: `Plugin`, `Speech`, `Text`, `L10n`,
  `Config`, `KeyValues`, `Log`, `Paths`, `Version.h`.
- `mod/` — lo que se copia a `mods\WalkingThroughTheBlack\`: `.mod`, `.cfg`,
  `lang/es.lang`, `RE_Kenshi.json`.
- `tools/` — `dev-install.ps1`, `dev-uninstall.ps1`, `map-layouts.ps1`, `_kenshi.ps1`,
  con los `.bat` de la raíz como envoltorio que eleva.
- `installer/` — `_lib.ps1`, `install.ps1`, `uninstall.ps1`: el contrato del §4 y §5.
- `packaging/build-release.ps1` — arma `releases/` y el zip.
- `README.md` — el del jugador, en inglés.
- `plugin/RE_Kenshi_v0.3.5/` — RE_Kenshi fijado, con sus licencias; viaja en la release.
- `plugin/Tolk.dll` + `plugin/nvdaControllerClient64.dll`, **x64**.
- `LICENSE` (GPL-3.0), `.gitignore`, este archivo.

Lo que **no** existe todavía: `deps/` (KenshiLib_Examples_deps, para el día que se
enlace KenshiLib) y `CHANGELOG.md`.

Bloqueante de la **Fase 1**, no de la 0: **no hay toolset `v100`** (VC++ 2010 x64) y
**no se puede instalar** — Microsoft ya no distribuye VS 2010. El único platform
toolset de esta máquina es **`v145`**, con el que todo lo de la Fase 0 compila porque
no enlaza nada de KenshiLib. Hookear sí lo exige. Ver `docs/pasos-iniciales.md` §1.1 y
el riesgo nº 4.

## Comandos

```bash
# Compilar el plugin (Release x64 — Debug está roto en este stack)
msbuild src/WalkingThroughTheBlack/WalkingThroughTheBlack.vcxproj /p:Configuration=Release /p:Platform=x64

# Lo mismo con el toolset de 2010, obligatorio en cuanto se enlace KenshiLib
msbuild src/WalkingThroughTheBlack/WalkingThroughTheBlack.vcxproj /p:Configuration=Release /p:Platform=x64 /p:WttbToolset=v100

# Instalar en la copia de Steam para probar
./dev_install.bat

# Retirarlo dejando el juego como vino
./dev_uninstall.bat

# Armar la release distribuible en releases/ (lee la versión del DLL compilado)
./build-release.bat

# Lo que ejecuta el jugador; ambos elevan y delegan en installer\*.ps1
./install.bat
./uninstall.bat
```

Los dos scripts del instalador aceptan `-GameFolder <ruta>`, que es lo que permite
probarlos contra una carpeta de juego falsa sin tocar la copia de Steam.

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
desde Steam como siempre. **Confirmado de oído en P0-3** (1 sep 2026): el Plan B
(named pipe + compañera .NET) queda archivado en `docs/pasos-iniciales.md` §2.2 y §4.7,
no descartado, por si algún día hiciera falta.

Un plugin se instala **como un mod normal de Kenshi**: `mods\WalkingThroughTheBlack\`
con el `.dll`, un `RE_Kenshi.json` (`{"Plugins":["WalkingThroughTheBlack.dll"]}`) y un
`.mod` de 46 bytes (cabecera FCS vacía). Punto de entrada:
`__declspec(dllexport) void startPlugin()`.

## Convenciones que vienen de sangre derramada

Salieron de bugs reales en F&H1, Graveyard Keeper y Battle Brothers. No reinventarlas
y, desde P0-4, **no reimplementarlas**: ya están, y entre paréntesis va dónde:

- **Dos canales de voz, nunca uno.** *Interrupt* (el último gana) para foco y
  navegación; **cola FIFO** (no se descarta nada) para eventos de juego. Un interrupt
  vacía la cola. Tratarlo todo igual fue el peor bug de F&H1.
  (`Speech::Interrupt` / `Speech::Queued`. `Say()` encola y vuelve: nunca bloquea al
  hilo del juego, y el que habla es un hilo propio.)
- **De-duplicar en la capa de voz**, no en cada hook (ventana de 0,15 s): dos fuentes
  independientes describirán el mismo evento en el mismo frame. (`dedupe_ms`.)
- **La capa de voz nunca tira el proceso**, y aquí importa el doble: corremos *dentro*
  del juego, así que un fallo nuestro es un crash del juego con la partida sin guardar.
  Todo pasa por un `Speech` único; si Tolk falla, degrada a silencio.
- **`clean()` central antes de hablar**, en un solo sitio, nunca en el hook.
  (`Text::Clean`, llamado solo desde `Speech::Say`.)
- **Leer el texto ya renderizado** (el `Caption` del widget MyGUI), no reconstruirlo
  desde claves de localización. Ir a los datos del FCS solo cuando el dato no esté en
  pantalla.
- **Ningún string hablado se hardcodea en un hook**: va a `L10n`, inglés por defecto.
  Saltárselo costó una auditoría entera en F&H1. (`L10n::T` / `L10n::Format`; las
  traducciones son `lang\<código>.lang` junto al DLL.)
- **Hookear el punto de embudo**, no pantalla a pantalla. Candidatos aquí: la creación
  de ventanas MyGUI y el sistema de mensajes/eventos del juego.
- **Toda constante afinable va a config** (rangos, cadencias, volúmenes, teclas).
  (`Config`, sobre `WalkingThroughTheBlack.cfg`. Es del jugador: no se pisa al
  reinstalar.)

Y las dos específicas de este stack, que dicen los propios autores del SDK:

- **Usar `KenshiLib::AddHook`**, nunca MinHook ni Detours de terceros: el sistema de
  KenshiLib está diseñado para que varios plugins hookeen la misma función sin pisarse.
- **No tocar MyGUI desde hilos que no sean el de UI.** La mayoría de sus funciones no
  son thread-safe y el resultado son cuelgues intermitentes. El patrón correcto lo
  enseña el ejemplo *Kill Button*: hookear el constructor de `TitleScreen` y crear la
  UI **sincrónicamente** en el hilo de UI del juego.
- **Tolk, al revés: se carga y se llama siempre desde el mismo hilo, el de la voz.**
  `Tolk_Load` puede crear una voz SAPI por COM, y un objeto COM creado en un hilo y
  usado desde otro falla en el peor momento posible. Un hook nunca llama a Tolk: llama
  a `Speech::Say`, que encola.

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
