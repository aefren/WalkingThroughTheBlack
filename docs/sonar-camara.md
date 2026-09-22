# Sonar vinculado a la cámara

23 sep 2026. Funcionamiento confirmado por el jugador en partida con NVDA y
commit autorizado. Las confirmaciones anteriores de radares y filtros no se
usaron para validar este cambio de observador.

## Comportamiento

El centro de la cámara determina el origen del sonar, Alt+A/C/F/U/W y los
marcadores: radio de consulta, distancia, dirección, volumen y planta. La posición
del ojo de cámara no interviene: cambiar el zoom no desplaza el origen de escucha.
Los radios configurados y la cadencia de los radares se conservan; mover la cámara
no activa automáticamente un radar apagado. Los pulsos actualizan su posición
espacial y los barridos periódicos incorporan objetivos en la siguiente consulta.

- Una pulsación de 1–0 selecciona mediante Kenshi. Seleccionar no recentra el sonar.
- Dos pulsaciones conservan el enfoque y seguimiento nativos. El sonar acompaña
  entonces al personaje seguido y anuncia «Cámara siguiendo a {nombre}».
- Las flechas parten del centro actual, liberan el seguimiento y mueven la cámara
  y el sonar. Se anuncia «Cámara libre» al salir del seguimiento.
- Alt+A incluye al seleccionado si la cámara no lo sigue y cumple las condiciones
  habituales: pertenece al jugador, está vivo y consciente, y queda dentro del
  radio. También se incluye cuando la cámara sigue a otro personaje. Se excluye
  únicamente cuando la cámara sigue al propio seleccionado.
- La misma exclusión condicional se comparte con las consultas del sonar y la
  disponibilidad de marcadores. Aliados del sonar conserva su alcance sin radio.
- La planta de referencia es la planta actual de cámara. Otras plantas conservan
  los cortes existentes: 100 Hz en radares/Focus y 500 Hz en selección con [ / ];
  Re/Av Pág conserva su sonido original.

Las órdenes y los desplazamientos siguen actuando sobre la selección del juego.
Las descripciones explícitas del trayecto personaje–cursor conservan ese origen.
Los cambios de selección no reinician por sí solos la fila del sonar ni una ronda
manual. Cambiar el objetivo seguido invalida las rondas del observador anterior.
Cambiar de planta conserva una ronda pendiente y actualiza su filtro por pulso.

## Investigación y límites

La [wiki de controles](https://kenshi.fandom.com/wiki/Controls) documenta selección
con 1–0 y doble pulsación para enfocar. La continuidad del seguimiento se contrastó
además en el ejecutable nativo Steam 1.0.65 de RE_Kenshi: `_selectPlayerCharacter`
usa `startTrackCharacter` cuando recibe seguimiento, y este llama a `followObject`.
No se interceptan ni se emulan las teclas numéricas del juego.

RVA nativos contrastados mediante la tabla Steam_1.0.65.br y los trampolines de
KenshiLib.dll:

| Función | RVA |
|---|---|
| `_selectPlayerCharacter` | 0x7F83C0 |
| `startTrackCharacter` | 0x7F4860 |
| `stopTrackCharacter` | 0x7F1BE0 |
| `followObject` / `stopFollowing` | 0x6AED00 / 0x6AED40 |
| `getFollowObject` | 0x7BF860 |
| `getCenter` / `teleport` | 0x100880 / 0x6B00F0 |

`getCenter` lee la posición del nodo que recibe `teleport`: coordenadas absolutas
del mundo. No se añade de nuevo el origen flotante. `Listener` centraliza centro,
orientación, planta y objeto seguido; no sustituye una cámara inválida por la
posición del personaje. `Navigation::ReadView` conserva el contrato del actor.
Explorer sincroniza su cursor antes de cada orden y lectura para no regresar a
coordenadas antiguas después de un enfoque nativo o del movimiento del seguido.
Los anuncios de seguimiento son por transición y la lectura inicial es silenciosa.

## Validación

Pruebas con fronteras nativas simuladas y funciones de producción extraídas:

- `build/camera-listener-check/run.ps1`: 38 comprobaciones de centro independiente,
  zoom, planta, selección, seguimiento, consulta real de personajes, liberación
  con flechas, cursor sincronizado, voz y conservación de la fila activa.
- `build/radar-floor-check/run.ps1`: 278 comprobaciones de los cinco radares en
  ambos idiomas y 192 de DSP/audio. Cámara y actor separados, radio, planta,
  continuidad de rondas y exclusión condicional del aliado seleccionado.
- `marker-routing.ps1` y `focus-routing.ps1` en esa carpeta: 32 comprobaciones
  de selección/Focus en conjunto, incluidas posiciones y plantas independientes.
- `build/radar-floor-check/regress.ps1`: 49.246 regresiones de radares en ambos
  idiomas y 48 de selección de audio.
- `build/misc-sonar-check/run.ps1`: 86 comprobaciones de consultas/categorías por
  idioma, dos de persistencia por idioma y 65 con límites pequeños. Incluye
  edificios, objetos, personajes y disponibilidad de marcadores desde cámara.
- `build/default-check/run.ps1`: 171 comprobaciones por idioma de acciones y
  órdenes, conservando al personaje como actor.

Release x64 v100 `/W4 /WX` compilada sin errores ni avisos. MSBuild moderno con
RCToolPath y MtToolPath del SDK Windows 7.1. Instalada mediante dev-install;
DLL y español coinciden con los archivos compilados/fuente. Los 164 archivos
protegidos (configuración, marcadores y partidas existentes) conservan sus hashes.

DLL SHA-256: `B1D09039B44E0017185B9034D74C5B43290C6771481334D478F6C984FC77D153`.

El jugador confirma que funciona bien. Log 03:37:49–03:40:28: seguimiento de
Majjno mantiene Alt+A en cero; cada transición a cámara libre lo incorpora a
10, 30, 40, 50, 60, 70, 90 y 100 metros, y desaparece fuera del radio. Volver a
seguirlo lo excluye inmediatamente. Los Focus cambian distancia, pan, pitch y
volumen con el centro de cámara; `[ / ]` reproduce item1 para cobre y hierro desde
esa posición. Los controles nativos de audio coinciden con los solicitados. No
hay excepciones, cierres, fallos de Tolk ni fallos de audio. Seis favoritos quedan
`unavailable; sonar=no` al salir del sonar y paran su sonido, comportamiento
esperado. La sesión no prueba por separado cada radar, cada planta ni órdenes.
