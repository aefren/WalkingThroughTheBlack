# Avisos de navegación y cambios de tarea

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
