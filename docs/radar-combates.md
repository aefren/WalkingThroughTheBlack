# Radar de combates

Adaptación por planta y lowpass confirmada por el jugador el 23 sep:
[comportamiento y validación](radares-plantas-lowpass.md). Alt+C y Alt+F anuncian
solo su planta y reproducen también los grupos de otras plantas.

## Correcciones de revisión del 21 sep 2026

La migración del antiguo Alt+F reconoce ahora mayúsculas y los espacios
admitidos por el lector de teclas: `alt+f`, `Alt+F` y `alt+ f` conservan el
acceso a marcadores mediante Alt+M. Las listas de alternativas, las teclas
desactivadas y las demás combinaciones personalizadas se conservan.
Los errores de consulta, sonido y guardado identifican el radar afectado
en inglés y español.

El intervalo mínimo de 500 ms se aplica dentro de cada radar. Bajas y
personajes peleando tienen turnos independientes y pueden sonar a la vez.

El jugador confirma la apertura de marcadores con Alt+M. El log registra el
menú para shu-shu a las 01:31:11, Focus 1 y siete opciones; Tolk devuelve éxito.
A las 01:31:14 se cierra y restaura el teclado. El CFG instalado no declara
`key_marker_menu`, por lo que usa Alt+M por defecto; esa sesión no prueba la
migración de una asignación antigua ni los nuevos mensajes de error.

Comprobaciones de esta corrección: 12 casos de migración con Config/Keys reales
conservan el archivo de configuración; cubren mayúsculas, espacios, tecla
desactivada, modificadores y listas personalizadas. Otras 16 comprobaciones por
idioma simulan fallos de consulta, carga, observador, audio y guardado y verifican
el radar anunciado. Pasan además las 8.275 comprobaciones por idioma de ambos
radares y las 58 del reproductor. Estos fallos simulados no validan NVDA en el
juego. Frontera local reproducible: `build/pending-review/run-fixes.ps1`.

Release x64 v100 `/W4 /WX` compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1`. DLL y español coinciden con sus fuentes de instalación;
los 44 archivos protegidos conservan sus hashes. SHA-256 de la DLL compilada e
instalada: `2622E7022F25A44C5DF8989EBAA8DE13AC85271FB3AB107D1C0AE3ED3FEEBDD8`.
Pendiente de confirmación auditiva de esta revisión; sin commit.

## Separación del 21 sep 2026

Alt+C queda dedicado a bajas: muerto, muriendo e inconsciente. Excluye el estado
peleando tanto de la voz como de los grupos espaciales. Alt+F solicita una ronda
manual separada que incluye únicamente personajes conscientes en combate y usa
`combat1.wav`; las bajas usan `dead1.wav`. Los estados se mantienen mutuamente
excluyentes mediante la prioridad muerto → muriendo → inconsciente → combate.

Alt+Mayús+C conserva el interruptor automático y ahora actualiza solamente las
bajas. Alt+Mayús+F activa o desactiva de manera independiente el radar automático
de personajes peleando. Ambos valores persisten en `combat-watch.cfg` y pueden
estar activos simultáneamente, con grupos, turnos y voces de audio separados.
El menú de sonidos Focus se mueve de Alt+F a Alt+M; una configuración
anterior que conserve exactamente el conflicto Alt+F se migra en memoria a
Alt+M, sin alterar otras asignaciones personalizadas.

La frontera simulada pasa 8.275 comprobaciones por idioma, incluidas activación,
desactivación, persistencia, simultaneidad y aislamiento de ambos automáticos.
Otras 58 comprobaciones del reproductor con WAV reales confirman que detener o
reiniciar bajas no corta las voces del radar de personajes peleando, ni al revés.

## Revisión del 20 sep 2026

Corregidos dos fallos: `dead1.wav` faltaba en el empaquetado y el instalador
distribuible, y los intervalos de combate se calculaban pero no gobernaban los
pulsos. El instalador también se alinea con los trece sonidos utilizados por
`MarkerAudio`: incorpora Focus 4–7 e item1 y sustituye units por unit1.

Cada grupo conserva el instante de su último pulso entre escaneos. En automático,
la distancia actual decide cuándo vence el intervalo cercano o lejano; el
reescaneo no adelanta ni retrasa ese plazo. Los turnos ya pendientes conservan su
antigüedad y respetan la separación mínima. Alt+C solicita una nueva ronda;
con el automático apagado no se repite. No se acumulan pulsos atrasados.

8.505 comprobaciones por idioma con reloj, juego y audio simulados pasan:
cadencia cercana antes del reescaneo, lejana a través de varios escaneos,
frontera inclusiva, cambio de distancia, ambas clases de sonido, vuelta del
contador de milisegundos, ronda manual y ausencia de ráfagas tras una espera.
75 comprobaciones del reproductor con los trece WAV reales y DirectSound simulado
pasan. El contenido de distribución preparado localmente resuelve 20 archivos,
incluidos los trece sonidos, con listas y hashes coincidentes. Sintaxis de los
scripts comprobada. Esta revisión no acredita percepción auditiva en Kenshi.

El historial siguiente conserva la evidencia de las implementaciones anteriores.

Implementación del 13 de septiembre de 2026. Prueba en Kenshi/NVDA revisada;
el jugador autoriza el commit si la revisión no encuentra bugs. El alcance
comprobado y las rutas pendientes se detallan al final.

## Uso

- **Alt+C** escanea alrededor del personaje seleccionado, anuncia cantidades de
  muertos, moribundos e inconscientes por nombre y estado y solicita una ronda
  `dead1`, incluso con el automático apagado.
- **Alt+F** anuncia únicamente personajes peleando y solicita una ronda
  `combat1`. No activa ningún modo automático.
- **Alt+Mayús+C** activa o desactiva el escaneo automático. Comienza desactivado y
  recuerda la elección en `combat-watch.cfg`, dentro de la carpeta del mod.
- **Alt+Mayús+F** activa o desactiva el escaneo automático de personajes
  peleando. También comienza desactivado y conserva su preferencia por separado.
- Incluye personajes de cualquier facción, también animales y otros miembros
  propios que devuelva la consulta nativa. Excluye al personaje observador.
- Alt+C admite unidades **muertas, inconscientes o muriendo**. Alt+F admite solo
  **peleando**. Una unidad cuenta en una sola lista, con prioridad
  muerto → muriendo → inconsciente → combate.
  No exige haber presenciado el combate: incluye bajas presentes al cargar.
- Los grupos cuyo representante está en combate usan **`sounds/sonar/combat1.wav`**.
  Los grupos cuyo representante está inconsciente, muriendo o muerto usan
  **`sounds/sonar/dead1.wav`**.

No cambia los avisos del Watcher ni el radar de enemigos de Alt+W. Un bandido
consciente que persigue sin estar en modo de combate puede sonar en Alt+W y no
en este radar. Un cadáver puede sonar aquí sin representar un combate activo.

## Consulta y estados

`Sonar::FindCharacters` llama a `GameWorld::getCharactersWithinSphere` con el
mismo origen, escala, anillos de detección y cupos que el sonar de personajes:
radio solicitado, radio/3, radio/10, `sonar_max_results` para ambos cupos y el
observador como exclusión. No aplica el filtro `player->isEnemy` ni cambia el
foco o la categoría de las listas existentes. Descarta identidades inválidas,
objetos sin presencia física, objetos que no sean personajes y duplicados.

`CombatWatcher` consulta los indicadores que ya lee el mod:

| Estado | Lectura nativa |
|---|---|
| Muerto | `Character::isDead()` |
| Muriendo | `MedicalSystem::isProbablyDying()` |
| Inconsciente | `Character::isUnconcious()` |
| Combate | `Character::isInCombatMode(true, true)`, cuerpo a cuerpo y distancia |

Muriendo es el juicio médico nativo, no una garantía de muerte futura. Un personaje
simplemente caído no entra por ese hecho; debe cumplir uno de los cuatro estados.
Sin sistema médico aún pueden leerse muerte, inconsciencia y combate.

Se conservan handles e identidad de base; los punteros del juego se resuelven
durante cada consulta o actualización. Entre escaneos se comprueban nuevamente
validez, identidad, presencia física, estado y radio. La recuperación a un estado
no admitido corta el sonido; la muerte o inconsciencia conservan la pertenencia.
La pérdida de detección nativa se incorpora en el siguiente escaneo.

La consulta nativa limita qué unidades se pueden detectar. Si alcanza su cupo,
el anuncio manual se declara parcial aunque luego descarte unidades. Después
de filtrar y ordenar por distancia e identidad, se conservan como máximo
`sonar_max_results` unidades (200 por defecto); un recorte también se anuncia.
Un error de consulta se distingue de un resultado vacío.

## Agrupación y audio

Reutiliza `HostileGroups::Cover`, la cobertura greedy por círculos del vigía,
y `MarkerMath`/`MarkerAudio`. Cada unidad pertenece a un solo grupo. El sonido
parte del miembro válido más cercano de ese grupo. Paneo, pitch y volumen siguen
las opciones de favoritos: origen en el personaje y orientación de cámara.

Los cambios de estado no duplican unidades ni crean un segundo sonido. El
reescaneo conserva las voces por solapamiento de identidades y la antigüedad de
los turnos pendientes. Solo hay un pulso pendiente por grupo, sin acumular rondas.
Los grupos numerosos pueden alargar la cadencia. La agrupación tiene coste
cuadrático acotado por el cupo; no se ha medido su coste real en Kenshi.

`MarkerAudio::Combat` y `MarkerAudio::Fighting` separan bajas y personajes
peleando entre sí y de favoritos, enemigos y neutrales, aunque coincidan sus
números. Detener o reiniciar un propietario no corta los otros. Sus rondas
son independientes y pueden coincidir en el tiempo.

Menús, pérdida de primer plano, cargas anidadas y título descartan objetivos y
turnos. Al volver al mundo, cambiar de personaje o rehacer el HUD, un radar
activado vuelve a escanear. La pausa manual mantiene el radar. Los fallos de
audio se anuncian una vez; el escaneo manual permite reintentarlos.

## Configuración e instalación

| Clave | Predeterminado | Límites |
|---|---|---|
| `key_combat_watch_scan` | `alt+c` | Asignación configurable |
| `key_combat_fighting_scan` | `alt+f` | Escaneo manual de personajes peleando |
| `key_combat_fighting_toggle` | `alt+shift+f` | Interruptor automático independiente |
| `key_combat_watch_toggle` | `alt+shift+c` | Asignación configurable |
| `combat_watch_radius_metres` | 150 | 1..1000 metros |
| `combat_watch_group_metres` | 40 | 1..1000 metros de radio |
| `combat_watch_near_metres` | 200 | 1..10000 metros |
| `combat_watch_near_ms` | 1000 | 100..60000 milisegundos |
| `combat_watch_far_ms` | 2000 | 100..60000 milisegundos |
| `combat_watch_scan_seconds` | 2 | 1..60 segundos reales |
| `combat_watch_stagger_ms` | 500 | 1..10000 milisegundos |

Desde el 27 sep 2026, esos siete valores `combat_watch_*` controlan únicamente
Alt+C. Alt+F tiene las mismas siete opciones bajo `combat_fighting_*`. Ambos
prefijos incluyen además `panning_strength`, `pitch_scale`,
`pitch_distance_metres`, `fade_metres` y `other_floor_lowpass_hz`, independientes
del audio general una vez migrados. El menú de Ctrl+, ofrece una categoría por
radar y los cambios requieren reinicio.

La primera carga conserva el comportamiento anterior copiando los valores
compartidos a las claves independientes ausentes y guardándolas en el CFG mediante
reemplazo atómico. No sobrescribe valores existentes. Un fallo de escritura deja
el CFG intacto y se registra; la copia independiente queda solo en memoria hasta
que pueda persistirse. Detalles y evidencia: [ajustes del mod](ajustes-mod.md).
El interruptor persistente pertenece al mod, no a la partida.

La prueba del 27 sep confirma la separación tras reiniciar: Alt+C registra radio
de agrupación de 60 m y escaneo de 2 s, mientras Alt+F registra 40 m y 1 s. Alt+C
detecta moribundos y muertos y reproduce dead1; Alt+F no encontró personajes
peleando, por lo que esta sesión no acredita un pulso combat1 real. El CFG conserva
los doce valores de cada radar y no hay excepciones, fallos de audio ni rechazos
de Tolk. El jugador confirma el funcionamiento y autoriza el commit.

Instalación de desarrollo, instalación distribuible y empaquetado incluyen
`combat1.wav` y `dead1.wav`. No se regeneran ni sustituyen los otros sonidos del
jugador.

## Evidencia

El log anterior a esta implementación registra `combat -> yes` de alffredin a
13:33:53.919 y `combat -> no` a 13:34:17.307. El vigía llega a cero enemigos a
13:34:23.234. Entre 13:34:32 y 13:34:49 el sonar conserva diez hostiles y lee
cuatro Hungry bandit distintos en estado `dying`, a 1, 10, 13 y 14 metros.
Es evidencia de moribundos detectables, no de diez muertes ni del nuevo radar.

Comprobaciones temporales en `build/combat-watch-check` (fuera de control de
versiones), con v100, `/W4 /WX` y código real:

- 8.482 en inglés y 8.482 en español, sin fallos. Incluyen agrupación, filtros,
  todas las combinaciones de los indicadores, prioridades, duplicados,
  recuentos, teclas, origen/anillos/cupos de la llamada nativa, radio inclusivo,
  datos ausentes, cambios de estado, pérdida de detección, multitudes, turnos,
  cargas anidadas, pausas, persistencia y aislamiento entre propietarios.
- La función `Sonar::FindCharacters` se extrae del archivo real; el mundo, sus
  resultados, personajes, reloj y salida de voz/audio son simulados. Esto no
  demuestra el comportamiento interno de la consulta nativa de Kenshi.
- 55 comprobaciones del reproductor real con los WAV reales, incluido combat1,
  y controlador DirectSound simulado, sin fallos. Combat1 es PCM mono de
  48.000 Hz y 16 bits, con 14.400 muestras (300 ms). Se comprueban mezcla,
  restauración del búfer, fallos y separación de los tres propietarios.
- Regresión del vigía de enemigos: 8.142 comprobaciones en cada idioma, sin fallos.

Release x64 v100 `/W4 /WX` compilada y enlazada sin errores ni avisos; instalada
mediante `tools/dev-install.ps1`. Las diez claves nuevas y sus parámetros
coinciden en inglés/español. Los tres scripts de instalación/empaquetado pasan
la comprobación sintáctica. DLL, traducción y combat1 instalados coinciden por
SHA-256; 162 archivos protegidos, incluidas partidas y preferencias, conservan
sus hashes. El CFG existente se conserva y las nuevas opciones toman sus
predeterminados. SHA-256 de la DLL instalada:
`5E6B4D65C0F286B045741C49FA37483EB32C5E35385EC6A42CF575B730143882`.

## Revisión de la prueba en juego, 13 sep 2026

Sesión 15:22:19–15:45:22, NVDA activo. El jugador pide revisar el log y autoriza
el commit si no se encuentran bugs. No se encuentran fallos en lo registrado.

- 15:34:41: Alt+C anuncia un Hungry bandit inconsciente a 51,873 m y reproduce
  combat1 con el automático aún apagado.
- 15:34:54: activa el radar automático. A 15:35:59 la lectura manual distingue
  «1 Hungry bandit, dying; 1 Hungry bandit, unconscious».
- 187 escaneos y 302 pulsos combat1. Se verificaron recuentos por instantánea,
  ausencia de duplicados entre grupos, pertenencia del representante y límites
  de radio/mezcla: ninguna inconsistencia. Distancias de 0 a 96,491 m.
- 83 trazas DirectSound de sound 6 registran coincidencia de paneo, frecuencia
  y volumen nativos con los solicitados. Se observan uno y dos grupos y cambios
  de agrupación. Las marcas de tiempo del log no son un reloj exacto de inicios
  del dispositivo y no se usan para certificar el umbral de 500 ms.
- Los menús suspenden el radar y el cierre lo reanuda; los favoritos continúan
  emitiendo. El vigía de Alt+W también se ejecuta, aunque esta parte de la prueba
  no demuestra tres sonidos simultáneos con un enemigo activo.
- Un objetivo transportado se localiza a 0 m, compatible con la posición del
  personaje que lo lleva. El otro grupo desaparece de la consulta al alejarse,
  después de registrar 95,136 m: no demuestra por separado qué filtro nativo
  causó su desaparición.
- El interruptor queda guardado como `enabled = 1`. Quicksave a 15:45:18 devuelve
  éxito; la sesión sigue hasta perder el primer plano a 15:45:22. Sin excepciones
  ni fallos de consulta, Tolk o audio registrados. Los avisos de favoritos
  «unavailable» corresponden a objetivos no disponibles y no prueban un bug.
- La DLL instalada y la compilada conservan el SHA-256 documentado arriba.

No se registran estados `character.fighting` ni `character.dead` en las listas
del radar de esta sesión. Siguen pendientes combate activo entre terceros,
muertos, recuperación, multitudes/cupo parcial, desactivación, reinicio con la
preferencia activa y cargas anidadas con el radar encendido. La prueba del juego
no sustituye todos estos casos ni mide el coste de las consultas.
