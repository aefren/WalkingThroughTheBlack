# Vigía de enemigos por círculos

Adaptación por planta y lowpass confirmada por el jugador el 23 sep:
[comportamiento y validación](radares-plantas-lowpass.md). Los anuncios se
limitan ahora a la planta del observador; el audio cubre también otras plantas.

Implementado el 10 de septiembre de 2026. Compilado con v100, Release x64,
`/W4 /WX`, sin errores ni avisos. **Funcionamiento confirmado por el jugador con NVDA en Kenshi; commit autorizado tras revisar el log.** No añade dependencias.

Instalado mediante `tools/dev-install.ps1`: DLL, español y los tres Alert coinciden
por SHA-256 con los archivos del repositorio. Los 140 archivos protegidos
comprobados, incluidas partidas, configuración y favoritos, conservan sus hashes.
Las diez claves nuevas tienen traducción y parámetros coincidentes.

## Uso

- **Alt+Mayús+W** activa o desactiva los escaneos automáticos y anuncia el estado.
  Comienza desactivado; recuerda la elección en `hostile-watch.cfg`, dentro del mod.
- **Alt+W** escanea inmediatamente, incluso desactivado, emite una ronda sonora
  y anuncia cantidades por nombre nativo: «3 Slave Master, 2 Dogs, 4 Warmongers».
  No enumera individuos ni añade distancia y dirección a cada nombre.
- Por defecto busca hasta **150 metros** del personaje seleccionado, cada
  **2 segundos reales**. Repite las alertas mientras sigan los enemigos.
- El vigía anterior conserva salud, hambre, combate y cambios de tarea;
  únicamente pierde su antigua detección y anuncio de enemigos recién llegados.

## Detección y agrupación

Reutiliza la consulta de personajes de `Sonar::Query`, su categoría hostil,
la relación nativa `player->isEnemy` y la detección nativa de Kenshi. Descarta
muertos, inconscientes, objetos sin presencia física e identidades inválidas.
Incluye animales si el juego los considera enemigos. No recorre todas las bases
de datos ni descubre unidades que Kenshi no devuelve a esa consulta.

La consulta conserva el límite `sonar_max_results` (200 por defecto). Si alcanza
el cupo nativo o recorta la lista, el anuncio manual dice que el escaneo es parcial;
no presenta sus cantidades como un censo completo. Un error de consulta se
distingue de un resultado vacío. Las distancias usan el plano horizontal y la
escala existente `sonar_units_per_metre`.

`HostileGroups::Cover` implementa greedy set cover sencillo:

1. Cada enemigo ofrece un círculo candidato de **25 metros de radio**, inclusive.
2. Elige el círculo con más enemigos todavía sin asignar. Desempata por distancia
   de su centro al seleccionado y después por identidad estable.
3. Asigna esos enemigos a un grupo y los descuenta de todos los candidatos.
4. Repite hasta asignarlos todos. Un centro ya cubierto puede seguir siendo
   candidato si su círculo contiene otros enemigos sin asignar.

Cada enemigo pertenece a un solo grupo y cuenta una sola vez. Los círculos pueden
solaparse geométricamente; el solapamiento no duplica miembros ni alertas. No hay
encadenamiento de vecinos que extienda un mismo grupo indefinidamente. El método
no garantiza el mínimo global de círculos. Precalcula vecindades y actualiza sus
recuentos: coste y memoria máximos cuadráticos en el número de candidatos.

La pertenencia se recalcula en cada escaneo. Mientras tanto, el audio sigue las
posiciones actuales de los miembros válidos; los movimientos pueden separarlos
más allá del círculo original hasta el próximo escaneo. La pérdida de detección
nativa se incorpora en ese siguiente escaneo; muerte, inconsciencia, pérdida
de identidad, cambio de hostilidad y salida del radio se comprueban entre pulsos.

## Sonido y turnos

Cada grupo produce un sonido desde su enemigo válido más cercano al personaje,
que también decide el nivel de alerta. Así un grupo que cruza el umbral conserva
la advertencia por su amenaza más cercana:

- **15 metros o menos:** `sounds/sonar/alert3.wav`.
- **Más de 15 y hasta 50 metros:** `sounds/sonar/alert2.wav`.
- **Más de 50 metros:** `sounds/sonar/alert1.wav`.

Reutiliza `MarkerMath::Calculate` y `MarkerAudio`, los mismos de Alt+M: origen en
el personaje, orientación horizontal de cámara, paneo angular de potencia
constante y pitch por componente hacia delante/detrás. Conserva las opciones de
marcadores: por defecto una octava cada 100 metros, límite ×0,5..2, y volumen
lineal con mínimo 0,1. La altura no modifica estos controles.

Inicios separados al menos **500 ms**. Cada grupo tiene como máximo un pulso
pendiente. Los grupos nuevos se emparejan con los anteriores por mayor cantidad
de miembros compartidos, sin reutilizar un grupo anterior dos veces. Conservan
la antigüedad de un turno pendiente al reescanear: una ronda larga no se reinicia
desde el primer grupo cada dos segundos. Si hay demasiados grupos, la cadencia
sonora se alarga, sin acumular una cola por cada revisión.

Favoritos y alertas tienen identificadores de audio separados. Detener o reiniciar
uno no corta el otro. Sus turnos son independientes y pueden coincidir.
La separación de 500 ms regula inicios, no garantiza silencio entre sonidos:
un WAV de 300 ms con pitch ×0,5 dura 600 ms.

Menús, pérdida de primer plano y carga suspenden audio y turnos. Al volver al
mundo o cambiar el personaje se escanea de nuevo si está activado. La pausa
manual mantiene las alertas. Un fallo de audio se anuncia una vez; Alt+W permite
reintentarlo. Activar de nuevo también restablece ese estado.

## Configuración

Claves en `WalkingThroughTheBlack.cfg`; si faltan, se usan estos predeterminados.
Reiniciar Kenshi después de editarlas. El instalador conserva el CFG existente.

| Clave | Predeterminado | Valores |
|---|---|---|
| `key_hostile_watch_toggle` | `alt+shift+w` | Asignación de tecla |
| `key_hostile_watch_scan` | `alt+w` | Asignación de tecla |
| `watch_scan_seconds` | `2` | 1..60 segundos enteros |
| `hostile_watch_radius_metres` | `150` | 1..1000 metros |
| `hostile_watch_group_metres` | `40` | 1..1000 metros de radio |
| `hostile_watch_near_metres` | `15` | 1..1000 metros, inclusive |
| `hostile_watch_medium_metres` | `50` | 1..1000 metros, inclusive |
| `hostile_watch_stagger_ms` | `500` | 1..10000 milisegundos |

`watch_hostile_metres` queda retirado y se registra si aparece en un CFG antiguo.
`watch_scan_seconds` conserva su valor personalizado. `hostile-watch.cfg` solo
guarda el interruptor; no es parte de los archivos que copia el instalador.
Desarrollo y release incluyen los tres WAV Alert, sin regenerarlos.

## Evidencia y límites

El log disponible del 9 de septiembre termina a las 16:31:54. Documenta el sonar,
la orientación y los marcadores anteriores; no prueba esta nueva implementación.

Comprobaciones temporales, con v100 y código real:

- **8.142 en inglés y 8.142 en español**, todas pasan. Cubren 511 distribuciones
  de puntos, selección greedy máxima en cada paso, radio inclusivo, cobertura
  única, conteos, teclas, repetición, turnos conservados, cambio de observador,
  suspensión/carga, pausa, identidad, estados excluidos, persistencia y fallos.
  Usan `HostileGroups`, `HostileWatcher`, `Keys`, `Config`, `KeyValues`, `L10n`,
  `Text`, `Bearings` y `MarkerMath` reales; la frontera de Kenshi y el audio son
  simulados. No son una ejecución del recorrido completo de teclado del HUD
  ni una validación de la consulta nativa del juego.
- **42 comprobaciones del reproductor**, todas pasan, con `MarkerAudio` y los
  WAV reales y un controlador DirectSound simulado: parámetros, restauración,
  reemplazo de muestras y aislamiento entre favoritos y alertas.

Lista original de comprobación en Kenshi/NVDA (la evidencia posterior cubre parte): ambas teclas, conteos ante patrullas reales, sonidos a
ambos lados de 50 metros, agrupación de multitudes, paneo y pitch al girar la
cámara, convivencia con favoritos, carga, menús, pausa y persistencia tras
reiniciar. El coste de las consultas y la agrupación no se ha medido en Kenshi.

## Prueba del jugador y revisión del log, 10 sep 2026

El jugador indica que funciona bien y autoriza el commit si la revisión no
encuentra bugs. Sesión examinada: 15:23:14–15:43:54, NVDA activo.
A las 15:35:15 detecta ocho enemigos en un círculo; al separarse, ocho en dos.
Alt+W anuncia a las 15:36:59 «7 Hungry bandit, 1 Hungry bandit leader».
Hay 92 pulsos: ninguno contradice el umbral de 50 metros. El mismo enemigo
recibe Alert 3 a 36,610 m y Alert 2 a 61,879 m; desaparece de la consulta al
alejarse del alcance. La repetición ronda los dos segundos; los grupos esperan
turnos separados y los favoritos siguen emitiendo. Los controles de audio
nativos registrados coinciden con los solicitados. Se registran ambos toggles
y se lee la preferencia activada al iniciar. El vigía original sigue registrando
salud e inconsciencia. No hay excepciones ni fallos de Tolk o del nuevo audio.

La captura muestra pausa, alffredin inconsciente y varias unidades próximas;
no permite identificar inequívocamente su hostilidad ni medir sus distancias.
Las consultas del explorador sin impacto de rayo y los favoritos fuera del sonar
se anuncian como no disponibles: este registro no demuestra un bug en ellos.
No se documentan por separado todos los casos de carga, el límite exacto de
25/50/100 metros, poblaciones que saturen la consulta ni su coste en Kenshi.
