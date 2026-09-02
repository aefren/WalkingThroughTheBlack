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

**Hecho por ciegos y para ciegos, y eso ordena el trabajo.** Quien dirige el proyecto y
quien verifica cada cambio es un jugador ciego. No es un dato sobre el público: es la
restricción que decide el **orden** de las fases. Un desarrollador vidente puede
construir algo y llegar hasta ello con el ratón para probarlo, así que puede ordenar el
trabajo por valor o por esfuerzo. Aquí **no se puede alcanzar nada que el mod no haya
hecho alcanzable antes**. En Kenshi una conversación se abre con clic derecho sobre un
personaje, así que el diálogo no se puede probar —ni usar— mientras no funcionen
percibir el entorno, desplazarse hasta un objetivo y darle una orden. La cadena es
**percibir → desplazarse → apuntar → interactuar**, y ningún eslabón se salta ni se
adelanta.

Al planificar, la pregunta de cada paso no es «cuánto vale» sino: *con lo que ya existe,
¿puede un jugador ciego llegar hasta lo que este paso mejora?* Si la respuesta es no, va
después.

**El juego original no se toca.** Todo lo que el mod aporta vive en
`Kenshi\mods\WalkingThroughTheBlack\`. Las únicas tres escrituras fuera de esa carpeta
son una línea en `Plugins_x64.cfg`, otra en `data\mods.cfg` y el `OpenSettingOnStart`
de `RE_Kenshi.ini` —la ventana de ajustes de RE_Kenshi solo se cierra con el ratón, así
que para este jugador no se cierra—, las tres con copia de seguridad, idempotentes y
registradas en un manifiesto.

**Licencia: GPL-3.0**, y no es negociable: el plugin enlaza contra KenshiLib, que es
GPLv3 y exige que sus plugins también lo sean.

### Las tres formas del nombre — no inventar variantes

| Uso | Forma |
|---|---|
| Texto para humanos, voz, README | `Walking Through the Black` |
| Identificador técnico: carpeta de mod, `.dll`, `.mod`, manifiesto | `WalkingThroughTheBlack` |
| Nombres cortos: `.bak`, prefijos de log | `wttb` |

## Estado actual (2 sep 2026)

**Fase 0 cerrada; Fases 1 y 2 en marcha.** De la Fase 0: P0-0 (git), P0-1 (auditoría del
juego virgen), P0-2 (RE_Kenshi v0.3.5 sobre 1.0.68), P0-3 (el mod dice su nombre y
versión), P0-3b (ese anuncio ya no va en un temporizador: lo dispara el hook de
`TitleScreen`), P0-4 (la capa de voz completa), P0-5 (instalador, desinstalador y
empaquetado) y P0-6 (inventario offline de la UI).

**P1-1 hecho y verificado de oído (2 sep 2026): todo el flujo previo a la partida se
navega con teclado y se lee.** Menú principal, elección de comienzo, opciones
avanzadas, creación de personaje, los diálogos de importar y exportar, y los cuadros
de mensaje.

**P2-1 hecho y verificado de oído (2 sep 2026): el estado esencial de la partida ya se
consulta por teclado.** S dice nombre y estado; H, hambre y salud; Mayús+T, día, hora y
dinero; Espacio anuncia pausa/reanudación; F2/F3/F4 anuncian las velocidades. Q, W, E,
A, S y D quedan desligadas de la cámara en memoria, junto con H de su gizmo, sin tocar
`controls.cfg`. Alt y Control anulan los atajos del HUD para que Alt+F4 no anuncie F4.

**P2-2 completo y filtrado, pendiente de verificar de oído (2 sep 2026): Alt+A dice
dónde estás y qué hay.** La lista abre siempre en **aliados**, e izquierda y derecha
recorren aliados → edificios → objetos → recursos → hostiles → neutrales: primero las
cosas, después las personas, para que cada clase quede junto a la suya. La guía cuenta la lista —que es
también como la lista dice cuál de las cuatro es— y después dice dónde estás: rumbo en
rosa de ocho vientos, ciudad, región del bioma y piso si no es el bajo. Cada fila dice
nombre, reloj, distancia y pisos de diferencia si los hay, y guarda el `hand` del
objeto, que es lo que P2-3 y P2-4 entregarán al juego.

El filtro no es comodidad. Kenshi archiva cada lámpara, alfombra, barril y estantería
como `BUILDING`, así que un barrido sin filtrar llenaba las 200 filas con mobiliario a
tres metros y no llegaba nunca a los personajes: el log del 2 sep lo probó, con «0
hostiles» dicho sobre una burbuja del tamaño de una habitación mientras se anunciaban
cien metros de radio. Ahora cada filtro le hace al juego una pregunta de un solo tipo y
el tope se aplica dentro de una categoría, no entre todas. Los aliados, además, se piden
por su nombre —`getAllPlayerCharacters`— y no se cortan por radio.

Y los **edificios llevan un segundo juicio**, porque el tipo no basta: Kenshi archiva un
cartel colgado y una puerta bajo el mismo `BUILDING`. Entra lo que se puede usar
(`getUseableStuff`), lo que es puerta (`isDoor`), lo que se puede entrar (`hasInterior`)
y las tiendas (`isAShop`); los carteles se caen siempre. El barrido pide diez veces el
tope antes de juzgar, porque el corte del motor llega antes que nuestra opinión, y el
mod escribe en el log lo aceptado y lo descartado con su motivo.
`sonar_buildings_interactable_only` lo apaga.

Y hay un tercer juicio, que costó dos intentos: Kenshi **planta marcadores invisibles**
para que sus propios personajes sepan dónde sentarse, dormir o hacer guardia. Son
edificios, dicen que se pueden usar, dicen que son visibles y que están físicamente ahí
—`isPhysical()` no los caza, se probó— y donde dicen que hay algo no hay nada: un
barrido del Hub encontró **58**. Nada en el juego los separa del mobiliario de verdad,
así que se excluyen **por identidad**, con una lista en el `.cfg`
(`sonar_excluded_buildings`) que se compara contra el nombre **y** contra el `stringID`
del FCS. Las dos formas, porque fallan distinto: el nombre se lee pero se traduce, el id
no se lee pero no cambia nunca.

Los **yacimientos van en lista propia**: en un sitio de minería son a lo que has ido, y
en cualquier otro son casi todo lo que hay —un barrido en el Hub dio 96 nodos de cobre y
hierro entre 196 edificios—. Kenshi archiva un nodo de cobre igual que un banco de
trabajo y no hay bandera que los separe, así que se distinguen **por el nombre**, y por
eso los fragmentos a buscar están en el `.cfg` (`sonar_resource_names`) y no en el
código: un nombre cambia con el idioma. El log anota además el `stringID` del FCS de
cada edificio, que es el único nombre que no cambia, para el día que este juicio deje de
hacerse sobre palabras en inglés.

El rumbo va primero porque **todas las horas se miden desde él**; si el juego no lo da,
se dice que no está disponible en vez de inventarlo. Cada arranque del juego estrena
log, y el anterior se guarda una vez como `.prev.log`.

De lo que quedaba pendiente en P2-2 se hizo **el cierre con retroceso**, que no era
comodidad sino infracción de la convención de la Fase 1: Escape lo atiende Kenshi por su
cuenta y vuelve a ser suyo. El reescaneo sin cerrar y el volcado de la instantánea al
log se **descartan** —dar una orden cierra la lista, así que volver a mirar es abrirla
otra vez, y el log ya escribe cada fila aceptada y cada descartada con su motivo—.

**P2-3 hecho y verificado de oído (3 sep 2026): desde una fila del sonar se manda.** Un
objetivo a seis metros se oyó «justo a tu lado» tras ordenar ir hacia él, y hablar dejó
al personaje en `Goal: Talking`. Son las dos teclas que equivalen a los dos clics de Kenshi:
**Intro** manda a los seleccionados hacia esa fila —clic derecho— y **Mayús+Intro** abre
el menú de órdenes del propio juego y lo lee —clic derecho con mayúsculas—, con arriba y
abajo para moverse, Intro para tomar una y retroceso para salir.

Adónde caminar se le pregunta al objetivo con `getPositionForWaypoint`, porque una
puerta contesta con su umbral y no con su centro; la orden sale por
`newPlayerTaskSelectedCharacters(MOVE_CUS_ORDERED, …)` con el `hand` que cada fila
guarda desde P2-2. La orden se da en un mundo congelado y se cumple cuando vuelve a
correr, así que ordenar **cierra la lista**. Lo que se dice al ordenar lo dice el mod:
«X va hacia Y» no existe en ningún registro del juego.

**El menú contextual de Kenshi es un callejón sin salida, y está medido** (3 sep 2026).
`showContextMenu` monta el widget, lo hace visible y le pone el nombre —el log lo dice
seis veces: `menuGUI built, root visible, the game lists 0 orders`—, pero **no llena
`ContextMenu::orders`**: eso lo hace el juego por el camino del ratón, en
`playerControl`, que es privado. Y llenarlo nosotros tampoco vale: `lektor` no tiene
`push_back`, es un puntero crudo del asignador `nedpooling` de Ogre, y reservar aquí
para que el juego libere allí es el error de montón que este proyecto ya pagó una vez.

**Y `getPlayerTaskProbability` tampoco es lo que su nombre dice.** Medido el 3 sep:
acepta exactamente dos de las 291 tareas contra cualquier objetivo —228
`STEALTH_KNOCKOUT` y 246 `KIDNAP_ORDER`—, que son las dos únicas órdenes con porcentaje.
Responde «¿tiene esto una probabilidad?», no «¿se puede?». El otro oráculo,
`isOrderValidForSelection`, dijo que sí a 290 de 290: tampoco filtra.

Así que **la lista sale de lo que el objetivo es** —`isDoor`, `hasDoorLock`,
`hasInterior`, `isAShop`, `getUseableStuff`, `canDismantle`, `isDamaged`; `isDead`,
`isDown`, `isUnconcious`— y se emite con `addOrderSelectedCharacters`. La probabilidad
solo sirve para poner el porcentaje y para **retirar** una orden cuando viene negativa.
El precio es que **los nombres los pone `L10n`**, no Kenshi: el juego los tiene y no los
dibuja nunca sin un ratón encima, que es el único caso en que el §9 lo permite. La tabla
es corta a propósito: una orden ofrecida que no hace nada es peor que una que falta.

Dos trampas más: las teclas del sonar van en el mapa de juego y no en el de menús,
porque `return` ya es «activar» para el cursor de la Fase 1; y la lista de órdenes no
guarda ni un puntero al juego —el objetivo va como `hand`, las órdenes como números—,
porque ahí fuera no hay `IUnlinkWidget` que avise de una muerte.

**P2-3c, el explorador del mundo, está planteado y sin escribir** (§8c). Un cursor que
recorre el mundo como el ratón y dice sobre qué está. No bloquea nada —dar órdenes ya
funciona— pero es la única forma de que Kenshi conteste por sí mismo las dos cosas que
hoy inventa el mod: **cómo se llaman las órdenes** y **cuáles existen**, porque las dos
las produce el juego solo cuando hay un puntero encima del objeto. Lo que lo vuelve
plausible: `InputHandler` expone el ratón entero como miembros públicos —`mPos`,
`mPosAbs`, `mRDown`, `mRight`—, así que no hay que mover el cursor del sistema ni
inyectar en OIS, se escriben los campos como ya se escribe `controlEnabled`. El límite
que no se puede rodear: Kenshi resuelve el clic con un rayo, así que **el sonar alcanza
cosas que el ratón no**, y por eso el explorador complementa la lista en vez de
sustituirla.

**P2-3b hecho y verificado de oído (3 sep 2026): el registro del juego se oye según
ocurre.** La pestaña DIALOGUE de la ventana de M es `ManagementScreen` y tiene
embudo —`addMessage(owner, message, MessageLogColor)`—, así que el módulo `Journal` se
engancha ahí y cada línea se dice sin abrir ninguna ventana, por el canal en cola: lo
que el registro cuenta ya ocurrió —se oyó al barman hablar y Alt+D lo repitió después—. El hook llama primero al original y no toca MyGUI,
porque el `shared_mutex` de la cabecera dice que esas líneas llegan desde hilos que no
son el de UI; `Speech::Say` solo encola, así que encaja.

Y se puede volver sobre ello: **Alt+D** abre las últimas líneas, la más reciente
primero, con arriba y abajo para recorrerlas y retroceso para salir, y con el mundo en
pausa mientras dura. El historial es **copia nuestra** —cien líneas por defecto,
`journal_history`— y no una relectura del `EditBox`: el historial renderizado sigue
siendo el caso del **texto largo** pendiente de la Fase 1, y este paso no lo necesitaba.
La copia se borra al cargar partida, va bajo candado propio porque se escribe desde los
hilos del juego, y se limpia al guardarse y no al hablarse.

El repo está en **GitHub, privado**: `aefren/WalkingThroughTheBlack`, rama `master`.

`v100` es ya **el toolset por defecto**, no una opción: el plugin enlaza
`KenshiLib.lib` y `MyGUIEngine_x64.lib`. Con él vino el cambio de CRT, de estática a
`msvcr100`/`msvcp100`, y el motivo es el **montón**, no el ABI: la CRT estática de
VC++ 2010 crea su propio heap con `HeapCreate`, así que un `std::string` o un delegado
de MyGUI reservado aquí y liberado dentro de `MyGUIEngine_x64.dll` se libera en el
heap equivocado — y eso no falla en la llamada, falla después, en otro sitio, con la
partida sin guardar.

Las cuatro trampas de `v100` están resueltas en el `.vcxproj` y en `src\compatc10\`,
y explicadas en `docs/pasos-iniciales.md` §1.2. La que hay que recordar al leer código:
**`std::to_string` en VC10 solo tiene tres sobrecargas**, así que un `DWORD` o un
`size_t` son ambiguos. Por eso existe `Text::Number`, y por eso no se usa
`std::to_string` en ningún sitio.

Las dependencias viven en `deps\` (gitignorado). Se rehacen clonando dos repos y
extrayendo Boost; **no** se ejecuta el `Setup.bat` de KenshiLib_Examples_deps, que
escribe cuatro variables de entorno de usuario. Instrucciones exactas en
`docs/pasos-iniciales.md` §7.

Lo que existe:

- `docs/pasos-iniciales.md` — **el documento de referencia. Leerlo antes de planificar
  cualquier trabajo.** Hechos verificados de la máquina, decisión de arquitectura,
  contrato de instalación y el orden de trabajo, con el estado de cada ítem al día.
- `docs/primer-mod.md` — la crónica de P0-3, con lo que costó y por qué.
- `src/WalkingThroughTheBlack/` — el plugin. La capa que no toca el juego: `Plugin`,
  `Speech`, `Text`, `L10n`, `Config`, `KeyValues`, `Log`, `Paths`, `Version.h`. La que
  sí: `Game.h` (la única puerta a KenshiLib, MyGUI, Ogre y Boost), `Hooks` (los
  constructores que engancha), `Widgets` (leer el árbol de MyGUI), `Cursor` (dónde
  está el jugador), `Keys` (qué significa cada tecla), `Hud` (las consultas de la
  partida, que se leen de OIS para no robarle el foco a Kenshi), `Sonar` (el cursor
  sobre el mundo, que no recorre widgets porque ahí fuera no hay ninguno) y
  `Journal` (el registro del juego, dicho según llega y repasable después).
- `mod/` — lo que se copia a `mods\WalkingThroughTheBlack\`: `.mod`, `.cfg`,
  `lang/es.lang`, `RE_Kenshi.json`.
- `tools/` — `dev-install.ps1`, `dev-uninstall.ps1`, `map-layouts.ps1`, `_kenshi.ps1`,
  con los `.bat` de la raíz como envoltorio que eleva.
- `installer/` — `_lib.ps1`, `_rekenshi_ini.ps1`, `install.ps1`, `uninstall.ps1`: el
  contrato del §4 y §5. El de `_rekenshi_ini.ps1` es el único archivo del juego que
  editamos y no es del juego: los ajustes de RE_Kenshi. Copia única, compartida con
  `tools/`, porque dos copias derivan y esto escribe en carpeta ajena.
- `packaging/build-release.ps1` — arma `releases/` y el zip.
- `README.md` — el del jugador, en inglés.
- `plugin/RE_Kenshi_v0.3.5/` — RE_Kenshi fijado, con sus licencias; viaja en la release.
- `plugin/Tolk.dll` + `plugin/nvdaControllerClient64.dll`, **x64**.
- `LICENSE` (GPL-3.0), `.gitignore`, este archivo y su gemelo `AGENTS.md`.

Lo que **no** existe todavía: `CHANGELOG.md`.

## Comandos

```bash
# Compilar el plugin (Release x64 con v100 — Debug está roto en este stack).
# v100 es el valor por defecto de WttbToolset y ya no es negociable: el plugin
# enlaza KenshiLib.lib y MyGUIEngine_x64.lib, compiladas con el ABI de 2010.
msbuild src/WalkingThroughTheBlack/WalkingThroughTheBlack.vcxproj /p:Configuration=Release /p:Platform=x64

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

### Cómo lee una pantalla (desde P1-1)

Kenshi no tiene teclado: ni foco, ni orden de tabulación, ni flechas, en ninguna
pantalla. El mod trae el suyo, y son cuatro piezas con una responsabilidad cada una:

- **`Hooks`** engancha *constructores* —`TitleScreen`, `CharacterEditWindow`,
  `OpenSaveFileDialog`, `MessageBoxManager::Box`— y registra la raíz MyGUI de cada
  pantalla con una prioridad. Es lo único que sabe de pantallas concretas, y una
  pantalla nueva cuesta unas pocas líneas aquí.
- **`Widgets`** recorre el árbol y devuelve qué hay, en orden de lectura y partido en
  **secciones**. No sabe qué pantalla es.
- **`Cursor`** guarda dónde está el jugador, se queda con el foco de teclado de MyGUI
  mediante un widget invisible de un píxel, y pulsa con `_riseMouseButtonClick()`, que
  es donde acaba un clic de verdad.
- **`Keys`** traduce tecla a intención, con todo configurable.

El cursor tiene **dos ejes**: las flechas se mueven dentro de un panel y Av Pág / Re
Pág cambian de panel. El motivo está en el editor de personaje: es el personaje a la
izquierda y treinta deslizadores de aspecto a la derecha, y ordenar por filas de
píxeles entrelaza las dos columnas.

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

Y estas, que salieron de la Fase 1 de este proyecto y cada una costó una sesión:

- **Kenshi lee el teclado dos veces, y el mod solo habla por una.** MyGUI lo recibe por
  `injectKeyPress`; el juego lo recibe aparte, de OIS, por su `InputHandler`. Escape se
  atiende por el segundo camino, así que atar «volver» a Escape disparaba las dos cosas:
  el mod cerraba la ventana de opciones avanzadas y Kenshi cerraba toda la pantalla de
  nueva partida detrás. Por eso volver es **retroceso**, no Escape. Antes de atar una
  tecla, preguntarse si el juego ya la usa por su cuenta.
- **La estructura de una pantalla se mide de la geometría, nunca del contenido.**
  Contar elementos para decidir qué panel merece ser sección parecía equivalente y no
  lo era: Kenshi reconstruye las estadísticas de raza y los deslizadores de aspecto
  para cada raza, así que un panel tenía nueve cosas con un Greenlander y seis con un
  Skeleton, cruzaba el umbral en un sentido y no en el otro, y las secciones se movían
  bajo un jugador que acababa de aprendérselas. **La geometría del layout no se mueve.**
- **El mod escribe en el log lo que ve, no solo lo que hace.** Al llegar a una pantalla
  vuelca la lista entera: tipo de widget, nombre del layout, rol, etiqueta, valor y
  sección. Lo que un jugador ciego puede contar es lo que **oye**; lo que nadie puede
  contar es el árbol de widgets de detrás, y ahí ha vivido cada uno de estos fallos.
- **Ningún puntero a widget se guarda sin red.** El cursor se registra en el
  `IUnlinkWidget` de MyGUI y suelta lo prestado en cuanto un widget muere; la lista de
  pantallas es un `std::list` porque registrar ocurre desde constructores del juego que
  corren en mitad de nuestras propias llamadas —pulsar BEGIN construye el editor de
  personaje mientras el código que lo pulsó sigue en la pila.

Y una de siempre:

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
