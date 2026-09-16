# Accesibilidad del menú de escuadrones

## Mayús+número: selección múltiple (16 sep 2026, funcionamiento confirmado)

Kenshi ya ejecuta la selección múltiple con Mayús+1–0. Se añade su anuncio:
«Edden seleccionado. Total: 2» o «Edden deseleccionado. Total: 1», sin salud,
tareas ni lista de nombres. El resultado se consulta en el siguiente HUD; no se
envía otra orden ni se cambia la selección desde el mod. El último personaje
permanece seleccionado si Kenshi rechaza retirarlo; se anuncia su estado real.
Los números sin modificadores conservan su lectura y el enfoque de cámara.

ObserveWorldKey sigue los comandos nativos select_0–select_9 y sus asignaciones,
incluida la alternativa sin modificador cuando la máscara acepta Mayús. Una
asignación explícita de Mayús tiene prioridad. Ctrl/Alt quedan excluidos.
Se conservan solo identidad completa de personaje, escuadrón e índice entre
fotogramas; cambios de posición, identidad, escuadrón, carga, foco o acceso al
mundo descartan el aviso. Un índice vacío no habla. Varios avisos modificados
en el mismo fotograma conservan solo el último y su total real; seleccionar
todos o cambiar escuadrón reemplaza ese pendiente.

El total procede de selectedCharacters.size(), incluyendo personajes
seleccionados de otros escuadrones sin resolverlos ni cargarlos. isObjectSelected determina el estado del
personaje nombrado. No se deduce del personaje principal del HUD. El flanco OIS
y las guardas de ventanas de Hud ya existentes atienden ambos Mayús y evitan
repetir al mantener la tecla. El log registra índice, identidades, estado y total.

Contraste estático en Steam 1.0.65: InputHandler::keyDownEvent 0x360ad0 admite
la alternativa por máscara; initialise registra select_0–select_9 con 0x100.
GameWorld::processKeys 0x7875c0 transmite shift a selectPlayerCharacter 0x7f8510,
que usa el orden del escuadrón actual. _selectPlayerCharacter 0x7f83c0 conserva
el grupo con modificador y alterna pertenencia, salvo el último seleccionado.
El log del jugador de 17:50:09–17:50:21 confirma números simples para Anton,
Nikki, letal y Alfredin; no demuestra selección múltiple ni registra sus miembros.

147 comprobaciones por idioma pasan con la frontera de juego/voz simulada del
arnés local build/squad-check. Cubren adición, retirada, último seleccionado,
total entre escuadrones, décimo puesto, máscaras, conflictos, ausencia de índice,
reordenación, cambio de identidad, carga, foco, controles suspendidos y regresiones
de Squad. No prueban OIS ni la selección ejecutada en una partida real.
El 16 sep el jugador confirma que funciona bien y autoriza el commit. No detalla
por separado adición, retirada, último seleccionado, órdenes al grupo, cambios
de escuadrón ni cargas; la confirmación no se extiende a cada escenario individual.

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
tools/dev-install.ps1. DLL y español coinciden por SHA-256; los 18 archivos
protegidos de configuración y marcadores conservan sus hashes. DLL instalada:
DEFED2CDADE25412E4A0C0C2AE08DF3E6CBEAD8623AF3BE4C9083D62DDCA6436.

## Integración con M (14 sep 2026, funcionamiento confirmado)

Mayús+S abre mediante MapAccess y conserva el cierre directo de la ventana.
Desde el selector de M, Intro entra en el mismo SquadAccess con propiedad
prestada; al salir de su nivel principal se vuelve a las pestañas, manteniendo
visibles los controles nativos y conservando la pausa del coordinador. M cierra
todo salvo durante la edición de texto. La mera visibilidad de Squads ya no
inicia automáticamente su sesión hablada. El jugador confirma funcionamiento;
log 14:23:25–14:23:26 registra apertura y retorno al selector sin errores. Detalles:
[Menú M, Facción e IA](map-faccion-ia.md). La confirmación inferior corresponde
al funcionamiento anterior a esta integración.

Implementación del 13 de septiembre de 2026. Funcionamiento confirmado por el
jugador con NVDA; commit autorizado. Las notas siguientes conservan el historial.

### Confirmación del jugador y revisión del log, 23:07–23:15

Jaffar se traslada a Exploradores a las 23:07:47 y Mike a las 23:08:02. Ambos
arrastres tienen inicio/destino aceptados, comprobación de origen y destino
correcta y registro de su identificador nuevo. Miembros anuncia Jaffar/Mike
inmediatamente; las siguientes flechas recorren esa sección sin salir de ella.
La ventana nativa cierra a las 23:08:12 y vuelven los controles del mundo.

Tab anuncia Exploradores con dos miembros a las 23:08:14 y Sinnombre_0 con tres
a las 23:08:26, con más alternancias hasta las 23:15:05. Seleccionar todos lee
dos seleccionados en Exploradores a las 23:08:17 y tres en Sinnombre_0 a las
23:08:47; se repite la confirmación de Exploradores a las 23:12:48. El jugador
confirma que funciona y solicita el commit. No se registran excepciones ni
fallos de Tolk en la sesión revisada.

La prueba no verifica por separado intercambio, despedida, escuadrones alejados
en la lista, reasignación de teclas ni todas las rutas de carga/cierre. Las
comprobaciones simuladas y sus limitaciones se detallan debajo; no amplían el
alcance de lo confirmado en el juego.

### 13 sep, avisos de Tab y selección de todos

En el mundo, Tab anuncia el nombre nativo del escuadrón activo y su número de
miembros. La tecla grave (`` ` ``) anuncia todos seleccionados únicamente si la consulta
nativa confirma a todos los miembros actuales; en caso parcial lee seleccionados
y total, y distingue escuadrón vacío. No supone que seleccionar todos abarque los
demás escuadrones. Una pulsación con la selección ya completa vuelve a confirmarla.

Hud detecta el flanco de tecla después de las guardas de menús y CanExplore,
consulta la asignación existente de InputHandler::map sin insertar ni llamar al
getBoundCommand inseguro, y reconoce change_squad/select_all. Las asignaciones
instaladas son Tab y GRAVE; una reasignación nativa conserva el aviso. No se envían
eventos, no se invoca selectAll y no se cambian los controles. En el siguiente
HUD actualizado se lee PlayerInterface::getCurrentPlatoon, su ActivePlatoon y
getName/getThings, y se comprueba isObjectSelected para cada personaje propio.
No se usa el personaje principal seleccionado para deducir el escuadrón activo.

La espera conserva solo dos flags de acción; ninguna dirección de juego.
Ambos comandos en el mismo frame forman una lectura. Menús, edición, segundo
plano, controles suspendidos, reconstrucción de HUD, título y cargas descartan
pendientes. Tab conserva su navegación dentro de las listas accesibles.
El aviso utiliza el canal squad-selection; no añade entradas al historial.

Contratos locales: controls.cfg, InputHandler.h, PlayerInterface.h y Platoon.h;
MainBarUpdateHook llama Hud::Update después del original. Steam 1.0.65:
keyDownEvent 0x360ad0; selectAll 0x7f8160 recorre el escuadrón actual y llama
objectSelected para personajes. La lectura se aplaza igual que la selección
numérica existente, sin ejecutar la acción otra vez.

117 comprobaciones por idioma pasan, incluidas las regresiones de Squad y los
casos nuevo escuadrón, espera, ausencia de repetición, todos/parte/ninguno,
selección externa al escuadrón, vacío, reasignación, modificadores, binding nulo,
menú, foco, cargas y dos comandos juntos. Frontera de juego/voz simulada; el
arnés no reproduce todo el bucle de entrada de Kenshi. 40 claves bilingües y
parámetros coinciden. Pendiente probar ambas teclas en Kenshi con NVDA; sin commit.

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada por
tools/dev-install.ps1. DLL/español coinciden por SHA-256 y los 91 archivos
protegidos únicos conservan sus hashes. DLL instalada:
`62E49608276C8C0031FAD922B49EC2D3C8815D403BA60C6FC2ADE78FFCC8EE1A`.

### 13 sep, refresco tras el traslado (log 22:33–22:34)

Jaffar pasa de Sinnombre_0 a Exploradores a las 22:33:54 y Mike a las 22:34:09.
El arrastre llega a las tres etapas nativas; el origen pasa de cinco miembros a
cuatro y después tres, y Exploradores muestra uno tras el primer traslado.
La comprobación posterior dice destino 0 y origen retirado 1:
buscaba el identificador anterior. El usuario confirma los movimientos y que
Miembros exige salir a otra sección y volver. El falso rechazo dejaba abierto
el submenú hasta que la siguiente tecla detectaba que faltaba el origen.

La ruta nativa addCharacterAt (Steam 1.0.65, 0x795a80) retira la entrada del
handle antiguo en el cambio de escuadrón. Antes del callback se resuelven el
personaje y, si corresponde, el intercambiado. Sus direcciones solo se comparan
dentro de esa llamada síncrona; después no se desreferencian ni se retienen entre
teclas. Al volver se leen ambas listas actuales, con handles y pertenencia
validados, y se verifica la presencia/ausencia y posición por esos objetos.
Se devuelve el handle nuevo de la fila de destino para restaurar el foco.
La identidad completa sigue siendo obligatoria antes de iniciar el arrastre.

El éxito cierra el submenú, reconstruye Miembros del destino, selecciona el
personaje con su identidad nueva, revela su retrato y anuncia en una sola salida
el resultado y la fila. Las flechas y otro Intro funcionan sin cambiar de sección.
Un callback aceptado que no mueve nada sigue rechazándose. No se repite la orden.

92 comprobaciones por idioma pasan con frontera simulada. Nueve casos nuevos
cubren invalidación del handle antiguo, refresco/foco/voz inmediatos, navegación,
otro traslado consecutivo, intercambio con dos handles nuevos y callback sin
movimiento. La versión anterior falla cinco de esas comprobaciones por idioma.
La simulación previa conservaba el handle al cambiar de escuadrón; por eso no
detectó este fallo. Pendiente repetir en el juego; no se considera validado el
refresco por estas pruebas y no se hace commit.

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
tools/dev-install.ps1. DLL/español coinciden por SHA-256; los 91 archivos
protegidos únicos, incluidas partidas y preferencias, conservan sus hashes.
DLL: `7B3D1D35E6ACF6D70B4FECD6440D11A671AB87C442C441E8CE61A05A230C9CD2`.

### 13 sep, identidad y submenú de destino (log 22:00–22:01)

Los intentos de Jaffar hacia Exploradores a las 22:00:18 y 22:01:45 registran
la petición y el rechazo genérico, sin entrar en Drop. La sustitución anterior
de eventos no resolvía este fallo previo. MemberIndex comparaba handles mediante
el operator== virtual sobrecargado, problema ya documentado en Pack y Sonar.
Un fragmento compilado con v100 contra el SDK real emite `jmp [rax]` para
`a == b`: slot 0. La tabla nativa 0x16842d0 de Steam 1.0.65 dirige ese slot,
tras su thunk, a 0xcd0c0, la comparación con bool; la comparación con hand está
en el slot 8, 0xcd020. Esto identifica una incompatibilidad de despacho; no
un rechazo de Kenshi por capacidad ni un fallo del arrastre posterior.

SameMember evita ese operador: exige el mismo identificador completo serializado
y el mismo personaje resuelto no nulo durante la llamada. Se aplica a la búsqueda
de miembros y a las dos comprobaciones de retratos. Se conservan las comprobaciones
de pertenencia al escuadrón y los handles; no se retienen punteros entre teclas.
El traslado verifica tanto la aparición en destino como la retirada del origen.

Por petición del jugador, Intro sobre un miembro abre un submenú de los otros
escuadrones en orden nativo. Arriba/abajo elige e Intro mueve al final de ese
escuadrón mediante las etapas nativas de inicio, aceptación y final de arrastre.
Retroceso cancela. Con un único escuadrón, se explica y no se abre el submenú.
La ventana Squads de Kenshi sigue visible y se revela el destino al recorrerlo.
No se requiere elegir un retrato de destino ni confirmar desde otra sección.
El éxito devuelve el foco al personaje trasladado; el rechazo conserva el submenú.
Cambios de lista exigen revisión; desaparición del origen, carga, cierre y pérdida
de foco cancelan. Intercambiar y las demás acciones conservan la sección Acciones.

La frontera simulada anterior implementaba operator== como una comparación
correcta. Con ese operador rechazando copias, la revisión anterior falla 9 de
70 comprobaciones por idioma. No se simula una ejecución completa de la tabla
virtual: el contrato del slot se comprueba aparte con v100 y el ejecutable real.
La corrección y el nuevo menú pasan 83 comprobaciones por idioma, incluidos
destino vacío, capacidad, único escuadrón, segundo destino, cancelación, cambios
de lista, identidad completa, foco final, intercambio y confirmación de despedida.
35 claves bilingües; pendiente repetir el traslado en Kenshi con NVDA. Sin commit.

Compilación de esta revisión: Release x64 v100 /W4 /WX, cero errores y avisos.
Instalada por tools/dev-install.ps1; DLL y español coinciden por SHA-256.
Los 91 archivos protegidos únicos de la instantánea, incluidas partidas y
preferencias, conservan sus hashes. DLL instalada:
`AD24696161EF6876B0C0F6EE9A2BA301D07A7DB959FA63BB1B3EB7B20EB91119`.
Recuento corregido al normalizar rutas: las 142 entradas originales incluían
archivos repetidos con separadores de ruta distintos; todos sus hashes coincidían.

### 13 sep, revisión del fallo de movimiento (21:17–21:20)

El log muestra cinco personajes en Sinnombre_0, creación de Sinnombre_1 y
renombrado a Exploradores. Jaffar no cambia de escuadrón. Bajar miembro y
Despedir también devuelven `native action verified 0`; no hay excepción.
El jugador identifica la salida genérica «Kenshi did not confirm the action»,
no el aviso de paneles reciclados. La lectura de memoria de UI, exclusivamente
lectura y mientras el juego seguía abierto, encontró las dos celdas y sus
wrappers nativos con callbacks de inicio/validación/final presentes. No se
leyó el resultado de cada etapa: el log anterior no lo registraba. Por tanto,
no demuestra por sí solo cuál de las guardas o delegates produjo el rechazo.

Se sustituye la intermediación de eventos sintéticos MyGUI por las funciones
verificadas del propietario SquadManagementScreen: notifyStartDropPortrait,
notifyRequestDropPortrait y notifyEndDropPortrait (y sus variantes Squad).
Se conservan ambas validaciones nativas, la identidad de los wrappers, índices,
handles y el préstamo/restauración de Mayús. No se mueven personajes directamente
con addCharacterAt ni se omite la confirmación de despedida. Las nuevas trazas
registran origen, destino, índices, tamaños, aceptación de cada etapa y la frase
final. La corrección de esta ruta todavía requiere repetir la operación en juego.

Al entrar en Miembros durante un traslado, la guía dice explícitamente qué
personaje se enviará al final de qué escuadrón y qué tecla confirma. Si el destino
está vacío, Intro confirma desde esa fila. Intercambiar con un escuadrón vacío
se explica por separado.

70 comprobaciones por idioma pasan con la frontera simulada actualizada: incluye
callbacks nativos disponibles sin forwarding de eventos de widget, destino vacío,
identificación hablada del destino y ausencia de wrapper. Los 66 casos anteriores
solo modelaban los eventos sintéticos como si fueran llamadas nativas exitosas;
no verificaban esa intermediación en Kenshi. Son 32 claves bilingües en total.
Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
tools/dev-install.ps1. DLL y español coinciden por SHA-256 con los artefactos
compilados; los 101 archivos protegidos de la instantánea previa conservan sus
hashes. DLL: `5D8607E8592E7B169C40FE8909807C72FAF017C90A681B4A2E20C5092BD73870`.
Pendiente NVDA; no se considera confirmado ni se hace commit.

## Uso

Mayús+S abre la ventana de gestión de Kenshi y selecciona su pestaña Squads.
El mod comprueba que la pestaña y la ventana sean visibles antes de leerlas.
S sin modificadores conserva la consulta de estado. El atajo es configurable
con key_squad; las instalaciones antiguas reciben el valor predeterminado
sin sobrescribir su archivo de ajustes.

- Arriba/abajo recorren las filas, incluida una guía en la posición inicial.
- Izquierda/derecha o Re/Av Pág alternan Escuadrones, Miembros y Acciones.
- Intro sobre un escuadrón pasa a sus miembros; sobre un miembro abre destinos.
- Inicio vuelve a la guía; Fin va a la última fila; F1/numérico 5 repiten.
- Mayús+S cierra la ventana y la navegación hablada. Retroceso también cierra,
  salvo al elegir un destino: primero cancela ese movimiento.

Acciones: crear escuadrón, renombrar, eliminar escuadrón vacío, subir/bajar
escuadrón, subir/bajar miembro, mover a otro escuadrón, intercambiar miembros
y despedir. Cada fila de acción identifica el escuadrón y, cuando corresponde,
el miembro seleccionado. Primero hay que seleccionar el miembro sobre el que
se quiere actuar. Crear también está disponible sin seleccionar un escuadrón.

Renombrar enfoca y selecciona todo el campo nativo: escribir, Intro para aplicar,
Escape para cancelar. Retroceso, espacio y flechas siguen siendo edición de texto.
Los cambios se validan por el callback nativo al terminar, una sola vez. Vacío,
pérdida de foco o de primer plano cancelan. Una raíz destruida descarta la edición.

Para mover, Intro sobre el miembro abre los otros escuadrones; arriba/abajo elige
destino e Intro lo traslada al final. La acción Mover abre el mismo submenú.
Con un único escuadrón se anuncia y no se abre. Para intercambiar, activar su
acción, elegir escuadrón, Intro, elegir miembro e Intro. Retroceso cancela.

Despedir abre la confirmación nativa de Kenshi. Se leen la pregunta y sus
respuestas mediante el cursor de confirmaciones existente. El juego conserva
sus restricciones, incluido no despedir al último personaje. Eliminar no borra
escuadrones ocupados ni el último escuadrón.

## Implementación y contratos

SquadAccess sigue el ciclo de ResearchAccess: ManagementScreen::setVisible,
selección de SquadsTab por nombre e índice obtenido del TabControl, pausa y
propiedad de GameplayInput mediante Modal, sumidero MyGUI, barreras de teclas
y registro IUnlinkWidget. También adopta la pestaña cuando se abre visualmente.
Cambiar pestaña, cerrar la ventana, destruir la raíz, reconstruir el HUD o cargar
termina la sesión; las cargas anidadas impiden reaperturas. El cierre conserva
la pausa previa. Las confirmaciones conservan su propio foco y canal de lectura.

La lista de escuadrones sale del ItemBox nativo en su orden, no del mapa de
punteros. Conserva identificadores de Platoon; los miembros conservan handles.
El orden de los miembros sale del contenedor que indexa el callback nativo de
arrastre. Los captions nativos aportan nombre y capacidad cuando la celda está
materializada. La lista completa no depende del número de celdas visibles.
Antes de una acción se comparan las identidades de la instantánea y se resuelven
otra vez los datos actuales. Al revelar una fila se vuelve a comprobar que su
celda y sus retratos pertenezcan al mismo escuadrón y personaje.

Crear llama onAddSquad y eliminar llama removeSquad. Reordenar, mover,
intercambiar y solicitar despedida llaman las funciones del propietario nativo
para StartDrag, RequestDrop y DropResult. No se reconstruyen las listas del juego ni se
escriben sus miembros. InputHandler::shift se presta mediante RAII durante el
arrastre: el intercambio solicitado conserva la semántica nativa y mantener
Mayús por accidente no convierte un movimiento en intercambio. Se verifica
identidad, posición y pertenencia después de la operación.

La confirmación de despedida guarda un handle; un hook multiplugin de
SquadManagementScreen::dismissCharacter lo revalida inmediatamente antes de
aceptar. Cancelar/cargar invalida el puntero pendiente nativo cuando aún existe
su propietario. Un token de dirección, que nunca se desreferencia, permite
rechazar también una aceptación tardía tras destruir la raíz. No se interrumpe
la pregunta nativa con una respuesta genérica del mod.

Fuentes locales contrastadas: Kenshi_OverviewWindow.layout,
Kenshi_SquadBox.layout, Kenshi_SquadsPanel_PortraitCharacter.layout,
SquadManagementScreen.h, ManagementScreen.h, Platoon.h, BaseItemBox.h y
MyGUI_ItemBox.h. Contratos comprobados en el ejecutable instalado Steam 1.0.65,
mediante exports/thunks de KenshiLib y la tabla RVA de RE_Kenshi:

- setVisible: 0x49b780; toggleSquadWindow: 0x7203b0 (solo aplaza la apertura).
- onAddSquad: 0x4910c0; removeSquad: 0x491290; onNameChanged: 0x48d470.
- Inicio/validación/final de arrastre de retratos: 0x48b570, 0x48c060, 0x49a5c0.
- Arrastre de escuadrones: 0x493220; confirmación de despedida: 0x48efa0.
- Actualización de celda: 0x49a9a0; actualización de pantalla: 0x4985f0.

## Comprobaciones y límites

117 comprobaciones temporales por idioma sobre el código real de SquadAccess,
Keys, Modal y GameplayInput, con frontera de Kenshi/MyGUI/voz simulada, pasan.
Cubren apertura visible con un índice de pestaña distinto de cuatro, negativa
nativa a abrir, adopción de ventana, selección, nombres, movimientos/intercambio,
límites de plantilla, filas cambiadas, celdas recicladas, modificaciones prestadas,
confirmación tardía, desaparición del personaje, carga anidada, destrucción,
pérdida de foco, excepción nativa, pausa y barrera de cierre.
El arnés temporal usa MSVC actual; el plugin se compila con el ABI v100 requerido.
Estas simulaciones no ejecutan el juego ni verifican NVDA.

La transferencia entre escuadrones necesita que ambos paneles nativos sigan
materializados a la vez. Si Kenshi recicla el panel de origen al revelar el
destino, el mod rechaza la operación y lo anuncia. Se pueden acercar los
escuadrones con las acciones Subir/Bajar e intentarlo de nuevo. Queda pendiente
verificar en juego los desplazamientos con muchas plantillas y distintas
resoluciones. No se fabrican paneles ni se altera provisionalmente su contenido.

Primera prueba: Mayús+S, recorrer escuadrones y miembros, cambiar secciones,
cerrar con Retroceso y reabrir. Confirmar que la pestaña visible corresponde
a la lectura. Después probar nombres, crear/eliminar un escuadrón vacío,
reordenar y mover/intercambiar; comprobar cancelación de despedida antes de
probar una despedida real. También quedan por oír guardar/cargar, pausas previas
y reapertura tras cambios visuales. No se ha invocado ninguna operación contra
personajes de la partida durante el desarrollo.

Primera compilación e instalación (anterior a las correcciones): Release x64
v100 /W4 /WX, cero errores y
cero avisos. Instalado mediante tools/dev-install.ps1. DLL y español coinciden
por SHA-256 con los archivos del repositorio; los 101 archivos protegidos
(partidas, ajustes y favoritos incluidos) conservan sus hashes. Coinciden
las 29 claves bilingües y sus parámetros. DLL instalada:
6637DBDFDA970CBF6A6F92B87A3B9157D9DF565E40F4D86D9B5A595E86AF4A88.
La instalación no constituye una prueba de funcionamiento en el juego.
