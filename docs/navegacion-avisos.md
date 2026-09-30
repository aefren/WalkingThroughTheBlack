# Avisos de navegación y cambios de tarea

## 30 sep 2026: los estados del HUD salen de Alt+D

Alt+D queda reservado al diálogo que Kenshi escribe mediante
`ManagementScreen::addMessage`. Los objetivos y alertas de `Watcher` conservan
su voz y sus líneas diagnósticas `Watcher:`, pero ya no llaman a `Journal`. Las
descripciones históricas inferiores de tareas y estados guardados en Alt+D
documentan el comportamiento anterior y quedan sustituidas por esta decisión.
Detalles: [Historial de diálogo accesible](historial-dialogo.md).

El jugador confirma el funcionamiento el 30 de septiembre y autoriza el commit.
El log muestra numerosos cambios de tarea bajo `Watcher:` mientras Alt+D recorre
solo diálogos nativos; no hay errores del historial ni rechazos de Tolk.

## 13 sep 2026: voz solo del personaje seleccionado

El jugador tiene cinco personajes y pide que los cambios de estado automáticos
solo hablen del seleccionado. El último log, sesión del 13 sep hasta las 23:18:14,
registra 537 cambios de tarea entre 23:14:36 y 23:15:29: Alfredin 9, Edden 145,
Jaffar 1, Mike 247 y Nikki 135. Se repite especialmente Manejando una máquina →
Sin objetivo → Manejando una máquina. `ReadPeople` recorre a todos los personajes
propios y `ReadCharacter` enviaba cada cambio a `watch-goal`, sin filtro de
selección ni presupuesto para tareas. Con un único personaje no se veía el problema.

Ahora se resuelve `PlayerInterface::selectedCharacter` en cada fotograma y se
compara con el personaje válido que se está leyendo. Es la selección principal
del HUD, también si hay varios retratos seleccionados; no depende del escuadrón
activo ni de la colección `selectedCharacters`. No se cambia la selección ni
se conserva ese puntero entre fotogramas. Sin seleccionado propio válido no
se emiten avisos de estado del vigía.

El filtro cubre tareas, combate, inconsciencia, derribo, agonía, hemorragia,
hambre, mutilación, muerte y bandas de sangre. Los eventos médicos se filtran
antes de aplicar el presupuesto y calcular el aviso de eventos restantes: los
compañeros de fondo no consumen voz ni provocan ese resumen. Se conserva
`Speech::Queued`, `watch_speak`, la pausa y los tiempos de estabilización.

Todos los personajes siguen actualizando su referencia y conservan sus cambios
en Alt+D y en el log. Seleccionar a otro no repite sus tareas anteriores. El log
de tareas distingue `(selected)` y `(history only)` para revisar la próxima
sesión. La frecuencia de cambios nativos del propio seleccionado se conserva.

Comprobación temporal fuera del repositorio: `Watcher.cpp` completo, con solo
los includes de frontera sustituidos por Kenshi/reloj/voz/historial/localización
simulados, compilado con v100 `/W4 /WX`. 520 comprobaciones pasan; la misma prueba
contra la versión anterior falla 206. Incluye cinco personajes trabajando,
selección múltiple y principal cambiante, selección nula/ajena/inválida, referencias
silenciosas, tareas repetidas/ausentes, ocho señales y sus recuperaciones, bandas
de sangre, prioridades/presupuesto/resumen, conservación de historial, silencio
configurable, pausa/reanudación, reset de HUD/carga y excepciones simuladas.
La frontera no ejecuta Kenshi ni NVDA y no valida por sí sola el orden real
de sus callbacks ni la cola interna del lector de pantalla.

Release x64 v100 `/W4 /WX` compilada con cero errores y cero avisos e instalada
con Kenshi cerrado mediante `tools/dev-install.ps1`. DLL y español instalados
coinciden por SHA-256; 134 archivos protegidos únicos conservan sus hashes,
incluidas partidas, preferencias, favoritos y archivos externos del juego.

El 14 sep 2026 el jugador confirma que el funcionamiento vuelve a ser normal y autoriza el commit. Esta confirmación valida la corrección del exceso de voz; no documenta por separado cada estado médico, selección múltiple, Alt+D ni todas las rutas de carga.

## Historial del 9 sep 2026

9 sep 2026. Solicitado por el jugador: la cancelación debe ser exclusivamente
suya. El monitor deja de llamar a `clearOrders` y `halt` al detectar problemas.

`movement_failure_seconds` pasa de 5 a 20 por defecto. Tras ese margen sin
progreso, o ante `pathFailed`, se encola el aviso con `Speech::Queued`, que
entrega `interrupt=false` a Tolk. La vigilancia continúa: si persiste el
problema vuelve a avisar cada 20 segundos, sin acumular avisos atrasados.
La opción existente sigue siendo configurable (1–60); un valor explícito del
jugador conserva prioridad. El CFG instalado no tenía esa opción escrita.

El reloj cuenta tiempo real con el mundo sin pausa. La pausa manual y los
menús que pausan no consumen el margen. Una tarea distinta de Move order
reinicia la espera. Llegar, dar otro desplazamiento, sustituirlo por una orden
contextual o cancelar con R conservan las salidas previas del seguimiento.
R sigue siendo la cancelación expresa del jugador.

Se conserva la medida de progreso: mejorar en más de un metro la mejor
distancia horizontal al destino inicial. Un rodeo puede producir el aviso
aunque el personaje camine; ahora ese aviso no impide continuar. No se mide
la longitud de ruta ni se afirma que el detector nativo corrobore el bloqueo.

Watcher observa además el texto nativo de la tarea actual con
`AITaskSytem::getCurrentGoalString`, a través de un `dynamic_cast` comprobado
desde `OrdersReceiver`. Así detecta Move order → Aimless → Operating machine
sin deducir el estado a partir de la orden solicitada. Se aplica a los
personajes válidos de la lista del jugador, identificados por índice y serie.
No retiene punteros entre fotogramas ni cambia la selección.

La primera lectura establece la referencia en silencio. Cada texto nuevo no
vacío se anuncia inmediatamente una vez: nombre y tarea. Volver a una tarea
anterior también es un cambio. Datos ausentes no borran la referencia ni
inventan un estado; un muerto no anuncia una tarea residual. Los cambios
durante pausa se observan al reanudar. No se reconstruyen estados intermedios
que el mod no haya podido observar.

Estos cambios van a Alt+D y a voz con `interrupt=false`, sin el límite de
cantidad de los otros avisos del vigía. `watch_speak=false` conserva el
historial y silencia la voz. Los avisos médicos y de combate existentes ya
usan `Speech::Queued` y conservan sus filtros. Las consultas explícitas del
jugador siguen pudiendo interrumpir, conforme al sistema de voz existente.
No se ha añadido una narración de cada animación corporal: se observa la
tarea nativa que corresponde a los ejemplos solicitados.

Verificación: 75 comprobaciones temporales de fragmentos del código real,
con reloj, Kenshi, voz e historial simulados, pasan. Incluyen límites de
20/40/60 segundos, pausa, progreso, llegada, otra tarea, fallo nativo,
fotograma retrasado, desbordamiento del reloj, cancelación manual, conservación
de órdenes, cambios/repetición/ausencia de tareas, personajes separados,
silencio configurable e `interrupt=false`. No ejecutan Kenshi ni NVDA.

Casos sin confirmación individual: dejar una orden sin progreso al menos 40 segundos,
oír dos avisos y comprobar que sigue activa; pausar más de 20 segundos;
cancelar con R; caminar, quedar sin tarea y ordenar minería, oyendo cada cambio
sin interrumpir la lectura anterior.

Release x64 v100 con /W4 /WX compilada sin errores ni avisos. Instalada con
`tools/dev-install.ps1` tras el cierre del juego confirmado por el jugador.
DLL y español coinciden por SHA-256; 15 archivos protegidos de configuración,
favoritos y los tres externos conservan sus hashes. Clave `watch.goal` y sus
dos parámetros coinciden en inglés/español. En esa primera instalación todavía
no había confirmación auditiva. Los cambios simultáneos de inventarios en el espacio de
trabajo pertenecen a otro trabajo y no forman parte de esta verificación.

Instalación posterior conjunta, solicitada expresamente por el jugador:
Release x64 v100 /W4 /WX de todos los archivos actuales, incluido el límite
de recogida de 5 metros descrito en `distancia-inventarios.md`. Sin errores
ni avisos; instalada por `tools/dev-install.ps1`. DLL y español verificados
por SHA-256; los mismos 15 archivos protegidos conservados. Esta compilación
conjunta recibió después la confirmación general del jugador («Funciona bien»)
y autorización de commit el 9 sep 2026. No se documenta por separado cada caso
de avisos repetidos, pausa, cancelación y transición de tarea.
