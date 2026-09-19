# Tareas permanentes

20 sep 2026. El jugador confirma funcionamiento y autoriza el commit tras
revisar el log sin encontrar fallos.

## Prueba del jugador y alcance

Log de la sesión iniciada a las 04:21:26, revisado hasta las 04:33:09:
NVDA disponible y configuración `language=en`, conservada. A las 04:21:50
se abre Majjno con Guardaespaldas: Caitlin y Quedarse cerca: Caitlin. Se recorren
ambas filas. A las 04:21:57 se elimina la primera y el foco lee la restante;
a las 04:22:01 se elimina la última y anuncia lista vacía. Las dos operaciones
registran `confirmed 1`. A las 04:22:09 cierra y restaura el teclado habilitado.
Las siete solicitudes de voz de Jobs retornan true. Sin errores, excepciones
ni fallos de voz registrados en el log revisado.

La confirmación del jugador es general. Esta sesión no registra operaciones de
subir/bajar ni alternancias con J, y no acredita por separado listas largas,
selección múltiple, cambios de dueño o cargas mientras la lista está abierta.
Las comprobaciones simuladas de esos casos conservan ese alcance limitado.

Release x64 v100 compilada con /W4 /WX, sin errores ni avisos, e instalada
mediante tools/dev-install.ps1. DLL y español instalado coinciden por SHA-256.
25 archivos protegidos conservan sus huellas: configuraciones, copias y
marcadores, incluidos controls.cfg, Plugins_x64.cfg, data/mods.cfg y RE_Kenshi.ini.
DLL: `5F805ECE400EBC9DB6090DD6272594EE850EA9F7267B1FFDE3F65FAF2FCD3E98`.
Español: `1962E4DEDCB9F858163F830255CE212BDF3912641B0692AE6D99024ABBE5B016`.

Mayús+J abre el panel de trabajos del personaje principal. La captura de Majjno
contiene «Guardaespaldas: Caitlin» y «Quedarse cerca: Caitlin». Se leen las filas
originales, incluido el objetivo, y se quita únicamente el prefijo numérico del
productor para no repetir la posición. La lista visible se desplaza al foco.

Controles: arriba/abajo recorre; Ctrl+arriba/abajo mueve un puesto; Suprimir
elimina; Intro repite; Retroceso/Mayús+J cierra. Inicio/Fin seleccionan extremos.
La apertura enfoca directamente la primera tarea. Al mover se conserva la
identidad, al borrar se enfoca la siguiente o, al final, la anterior.
Mensajes: «Subida. 1 de 2», «Eliminada. 1 de 1. Quedarse cerca: Caitlin»,
«Sin tareas», «Ya está arriba», «Sin cambios». Sin guía repetida por pulsación.

## Contrato nativo comprobado

Se consultaron el ejecutable local de RE_Kenshi Steam 1.0.65, los exports de
KenshiLib.dll y la tabla Steam_1.0.65.br. Las RVA siguientes documentan evidencia;
el mod llama a las funciones importadas, no fija direcciones.

- `OrdersPanel::refreshOrders`, 0x725880: produce las filas desde
  `ordersCharacter`, `Character::getPermajobCount/getPermajobData`, guarda
  `OrderData*` en cada ItemBox y conserva el desplazamiento.
- `OrderData::updateText`, 0x724180: número, descripción nativa y objetivo si
  corresponde. Es el texto usado por las celdas originales.
- `OrdersPanel::notifyStartDropOrder`, 0x720860, y `notifyRequestDropOrder`,
  0x720880: comprueban origen/destino del arrastre.
- `notifyEndDropOrder`, 0x725ac0: llama `Character::movePermajob` sobre
  `ordersCharacter` y refresca el panel. No difunde a toda la selección.
- `OrdersPanel::removeJob`, 0x725a70: lee el índice de OrderData, llama
  `Character::removePermajob` y refresca. Es el handler de la X, mediante
  `OrderCellView::onRemove`, 0x725d80. Se invoca con un OrderData temporal cuyo
  índice ha sido revalidado; así no depende de que la celda esté materializada
  ni presta una referencia que el propio refresco invalida.
- `OrdersReceiver::movePermajob`, 0x506e10: elimina e inserta el puntero en el
  índice de destino. Para posiciones contiguas equivale a intercambiarlas.
  El lector valida los dos límites antes de solicitarlo por los delegates.

No se modifica directamente el contenedor de tareas. Se reconsulta el panel
antes de editar y se compara la secuencia resultante después. Identidad:
propietario completo, token opaco del Tasker, tipo mediante getter, sujeto completo
y ubicación mediante getter. Los tokens nunca se desreferencian entre fotogramas.
Dos textos iguales no confunden tareas distintas. Una lista que ha cambiado
se anuncia y requiere una nueva pulsación antes de editar.

## J y estado de Tareas

Corrección a la investigación inicial: en el ejecutable instalado,
`InputHandler::initialise` (0x363660; llamada en 0x3641bd) registra `toggle_jobs`
sin tecla predeterminada. `controls.cfg` tampoco le asigna ninguna. La referencia
comunitaria a J no prueba la asignación de esta instalación.

J se implementa en el mod y pulsa el mismo botón que el menú Mayús+A:
`OrdersPanel::chaseCheckBox`. El callback nativo decide los destinatarios y se
relee el estado; no se invierte un booleano suponiendo éxito. Se reserva la tecla
en el mapa GLOBAL de la sesión, manteniendo EDITOR y sin editar controls.cfg.
Mayús+J coincide con sus modificadores exactos y no activa también J.
Las cinco asignaciones tienen configuración y valores predeterminados internos.

El estado desactivado no implica detener todos los trabajos. El productor nativo
mantiene activos los `unSkippableJob`; el historial del juego menciona medicina,
seguir y guardaespaldas. La lista conserva el estado de cada fila del juego.

## Ciclo de vida y prueba

70 comprobaciones por idioma pasan con el código real de JobsAccess, Keys,
Modal, GameplayInput, Config, L10n y Text, usando una frontera simulada para
objetos/controles y captura de voz. Otras 10 comprueban teclas personalizadas.
Incluyen los dos trabajos de la captura, rechazo nativo, cambios externos,
etiquetas duplicadas, lista larga/vacía, borrado mantenido, restauración de pausa,
visibilidad y pérdida de foco, cambio de dueño durante arrastre, carga anidada
y destrucción de la raíz. No ejecutan Kenshi ni validan la percepción con NVDA.

Modal conserva/restaura la pausa previa y GameplayInput retiene el teclado;
el foco MyGUI evita que las teclas alcancen campos de texto. IUnlinkWidget
protege raíz y receptor de teclado. Cambio de personaje/propietario, foco,
carga anidada, reconstrucción del HUD o regreso al título termina la sesión.
Una generación invalida el trabajo posterior a callbacks que cambian la sesión.
La pulsación de cierre espera a soltarse; las acciones retienen una barrera
para impedir que Suprimir mantenido elimine varias filas.

El plan de prueba original incluía mover ambas tareas de la captura en ambos sentidos,
borrar una y después la última, abrir vacía, cerrar/reabrir, usar J y comprobar
que Mayús+J no cambia el botón. También cambiar personaje, abrir con selección
múltiple, cargar partida y probar una lista larga. La evidencia individual obtenida
y la confirmación general del jugador figuran al principio de este documento.
