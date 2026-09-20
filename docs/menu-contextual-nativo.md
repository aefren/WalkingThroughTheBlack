# Menú contextual nativo con Ctrl+Intro

Implementado el 14 de septiembre de 2026. Incluido en el commit autorizado el
15 de septiembre tras confirmar el jugador las acciones nativas y la corrección
del cierre. Las notas siguientes conservan la evidencia de cada revisión; la
confirmación no añade una comprobación visual de cada edificio o estado.

## Revisión del log 18:09–18:11: causa de los menús vacíos

El nuevo log confirma `destroyed 1`, `inventory 0`, cero tareas nativas y
paneles visibles `0/0` en Puerta Defensiva II (18:09:52), Casa-L (18:09:58 y
18:11:00) y Casa de Tormenta Vieja (18:10:46). Se repite con Paul y Nikki como
actores. Es coherente con la salida nativa para las ruinas descrita más abajo;
en estos intentos el lector no está omitiendo órdenes generadas por Kenshi.
La traza corregida distingue esos paneles ocultos de los menús que sí abre.

Anton (18:10:16) genera cuatro tareas: 26, 45, 31 y 225; el panel visible las
ordena como Comerciar, Seguir, Guardaespaldas y Levantar, y el mod lee ese orden.
Esclavo Débil (18:11:20) genera 16 y 5; el panel las ordena como Atacar Objetivo
y Atacar Todo, y la navegación hablada coincide. Se registran movimientos por
las filas y fin de ambas sesiones; no hay solicitud `native release requested`,
por lo que este log no valida la ejecución de órdenes. No hay excepciones ni
fallos de voz registrados. Tampoco se probaron yacimientos ni edificios intactos.
No hay cambios de código ni reinstalación en esta revisión; continúa pendiente
la confirmación del jugador antes del commit.

## Revisión del log 17:52–17:55 y estados MyGUI

La sesión registra siete aperturas con Paul seleccionado. Nikki ofrece cuatro
botones: Comerciar, Seguir, Guardaespaldas y Levantar. El jugador recorre esas
cuatro filas y cierra; no hay solicitud de ejecución nativa en el log. Puerta
Defensiva II (dos intentos), Casa-L (uno), Casa de Tormenta Vieja (dos) y Piedra
Pura (uno) devuelven cero filas. No hay excepciones ni fallos de voz registrados.

La traza anterior «native panels visible 1/0» no demostraba visibilidad real.
En el MyGUI instalado, `getInheritedVisible` devuelve exclusivamente el estado
de los antecesores: una raíz oculta puede devolver true. `getVisible` contiene
su estado propio. Lo mismo sucede con `getEnabled` y `getInheritedEnabled`.
Ahora se exigen ambos estados al leer raíces, filas y porcentajes y al confirmar
un botón; también se exige la visibilidad propia del HUD antes de abrir.

Contraste de MyGUIEngine_x64.dll: `getVisible` RVA `0x1bbfb0` lee `+0x46c`;
`getInheritedVisible`, `0x1bc0c0`, lee `+0x41a`. `_updateVisible`, `0x1c29d0`,
calcula el campo heredado desde los padres y combina ambos al renderizar.
Habilitación: `getEnabled`, `0x1bc020`, y `getInheritedEnabled`, `0x1bc0b0`.
La simulación anterior combinaba los estados dentro de los getters heredados;
al corregir esa frontera, el código anterior falla «disabled never dispatched».
La revisión pasa 127 comprobaciones por idioma, incluidas raíces ocultas
retenidas tras un menú vacío, botones y porcentajes ocultos, deshabilitación
propia y heredada y HUD oculto. No demuestra que ahora aparezcan opciones en
los seis intentos vacíos de esta sesión.

El productor de Kenshi no garantiza un menú para cualquier objeto. En
`showContextMenu`, la rama de objetos (`0x7a6476`–`0x7a6553`) añade opciones
para contenedores o inventarios; un objeto simple sin inventario no recibe
una fila Pick up. Las ruinas ajenas pueden salir antes de construir opciones
cuando `isDestroyed` es cierto (`0x7a6565`–`0x7a6591`). El log anterior no
registraba ese estado de las casas ni de la puerta y no permitía confirmar la
causa concreta. Tampoco hubo un yacimiento en esa prueba; Piedra Pura estaba
en la categoría de objetos sueltos.

La nueva traza añade tipo nativo, indicador de objeto/inventario, estado
`isDestroyed` de edificios y la lista final de tareas del productor. Esta lista
es solo diagnóstico: cuando hay dos paneles puede describir únicamente el
último, y no se usa para añadir filas a la navegación hablada. Ctrl+Intro sigue
leyendo únicamente los botones visibles del menú original.

## Qué cambia

Ctrl+Intro sobre el objetivo del sonar, Alt+A, explorador o favoritos abre
el menú contextual original del clic derecho sostenido. Arriba/abajo recorren
las opciones visibles, cambian el resaltado de sus botones y leen sus captions,
incluidos los porcentajes que muestra el juego. Intro solicita el callback de
la opción. Retroceso cierra los paneles nativos y la lista hablada; desde Alt+A
vuelve a la lista de objetos. Si Kenshi cierra el menú, termina también la sesión
hablada. Pasar el ratón a otra opción cambia la fila hablada.

Kenshi decide qué opciones aparecen, su texto, su orden y el objetivo de cada
panel. Se elimina `BuildActions`, que componía una lista diferente sin mostrar
botones. No se añade Go to, Carry, Follow, Open inventory ni otra entrada cuando
el menú original no la ofrece. Intro fuera del menú solicita ahora la
[acción nativa por defecto](accion-predeterminada.md), incluida la recogida de
objetos aunque su menú sostenido esté vacío. Los captions siguen el idioma del juego; los avisos añadidos se
traducen mediante L10n.

La selección de varios personajes conserva el despacho nativo de grupo. Esto
sustituye también la excepción anterior del sonar que enviaba Put down solo al
principal. La sección Acciones de V mantiene su contrato propio de actuar
únicamente sobre el personaje principal.

Las opciones nativas de saqueo enlazan después con el lector accesible de
inventarios ya existente. Su apertura diferida espera a que Sonar libere Modal;
las comprobaciones de recogida, distancia y pertenencia siguen en Loot. No se
duplica el envío de la orden. El nombre y la presencia de la opción de inventario
dependen ahora del menú nativo, sin garantizar el antiguo segundo puesto tras Use.
La finalización de una orden DISMANTLE sigue usando el recibo nativo existente.

El acceso predeterminado es `key_sonar_actions = ctrl+return, ctrl+numpadenter`.
Ctrl sustituye a Mayús por petición del jugador; la cola de órdenes queda para
una implementación posterior. La configuración instalada no sobrescribe esta
asignación y toma el nuevo valor predeterminado sin modificar las preferencias.

## Investigación

La wiki documenta First Aid y Repairs en el menú de clic derecho sostenido,
y Pick up, Put in y Escape en sus explicaciones de jaulas. Shift tiene otro
significado en las órdenes del juego: puede asignarlas como trabajos permanentes.
Se consultaron [salud](https://kenshi.fandom.com/wiki/Guide_to_Health),
[jaulas](https://kenshi.fandom.com/wiki/Prisoner_Cage),
[ganzúas](https://kenshi.fandom.com/wiki/Lockpicking) y los
[consejos de carga](https://kenshi.fandom.com/wiki/Loading_Screen).
La página general de controles no permitió lectura directa; los comportamientos
se contrastaron con esas páginas y con el ejecutable instalado.

El SDK local y la tabla RVA de RE_Kenshi para Steam 1.0.65 permiten contrastar
estas funciones en `RE_Kenshi/Kenshi_x64.exe`. Las direcciones son evidencia de
investigación, no constantes del plugin:

| Función | Contrato observado |
|---|---|
| `PlayerInterface::mouseScan`, `0x7ff6b0` | Acumula `rmouseTimer` mientras `mRight` está activo. Compara con 0,2 segundos y, si conserva el objetivo, llama a `showContextMenu(true, target)` en `0x80029d`. Algunos objetos tienen apertura inmediata. |
| `ContextMenu::showContextMenu`, `0x7a6020` | Construye las órdenes desde la selección real; puede mostrar dos paneles con objetivos diferentes. El experimento antiguo del sonar con cero órdenes no es un contrato general. |
| `ContextMenuGUI::show`, `0x7a7440` | Crea los botones y sus captions, guarda la tarea como `int` en UserData, añade textos anónimos con el porcentaje y sitúa el panel con `mPosAbs`. No reconstruye un panel que ya está visible. |
| `ContextMenuGUI::optionSelected`, `0x7a7370` | Lee el `int` del botón y el `contextMenuTarget` de su panel; solicita `newPlayerTaskSelectedCharacters` y marca el menú para cierre. |
| `ContextMenu::_destroyMenuGUICheck`, `0x7abd20` | Cierra al soltar el botón que abrió el menú. Respeta `delayedDestroyFlag`, oculta ambos paneles y limpia sus títulos. `update`, `0x805c60`, delega aquí. |

Ctrl+Intro entra directamente en el mismo productor que alcanza el gesto
sostenido, usando el objetivo ya identificado por los cursores accesibles. No
introduce una espera de 0,2 segundos ni un clic de sistema sobre otro objeto.
Abre el menú cerca de la proyección del objetivo; si está fuera de la vista,
lo sitúa en el centro. La posición prestada se restaura en la misma llamada.

El hook de KenshiLib sobre la limpieza presta `mRight=true` exclusivamente
durante la llamada original que comprueba la duración del menú accesible.
No deja un botón pulsado entre fotogramas. Los demás menús y el cierre nativo
explícito conservan la limpieza original. Al abrir y confirmar se prestan
Ctrl/Alt desactivados. Al abrir, Mayús también se limpia; al confirmar, solo se
presta si el jugador usa Mayús+Intro sobre la fila. Así Ctrl+Intro no añade trabajos
accidentalmente y Mayús+Intro reproduce deliberadamente la asignación permanente;
la semántica propia de cada orden sigue siendo de Kenshi.

## Identidad y ciclo de vida

`ContextGui` lee los botones por su geometría y UserData, y sus etiquetas desde
MyGUI. No usa `orders` como índice común para los dos paneles. La cabecera SDK
de ContextMenuGUI duplica ContextMenu con PlayerInterface; se aísla en una unidad
de compilación mediante Game.h, sin modificar dependencias.

La plantilla llama Value al porcentaje, pero el productor dinámico crea TextBoxes
sin nombre, con skin Kenshi_TextboxStandardText. La lectura usa sus tipos y la
geometría dentro del contenedor de cada botón. El simulador también usa nombres
vacíos para no confundir el diseño de referencia con el contrato ejecutado.

Se conservan instantáneas de tareas, captions, nombres de widget e identidades
completas serializadas, sin `hand::operator==`. Cada operación resuelve los
botones de nuevo. Solo se retienen las dos raíces, registradas con IUnlinkWidget;
su destrucción invalida la sesión. Cambio de actor, miembros seleccionados,
pasajero, jaula, grilletes, tarea/objetivo del botón o visibilidad invalida la lista.
Un menú reemplazado por otro objetivo no se cierra al limpiar la sesión anterior.

Antes de confirmar se consulta una instancia temporal construida y destruida
por Kenshi, dentro de la misma llamada de UI, y se exige que siga ofreciendo
la misma opción para el mismo objetivo. Se vuelve a resolver la fila visible
antes de llamar una vez a su callback nativo. No se escribe el lektor nativo.
Las cargas anidadas y la generación de apertura descartan callbacks antiguos.
Pérdida de foco, otra pantalla, título y reconstrucción del HUD cierran la sesión.
Sonar conserva la pausa previa y la barrera de entrada de Modal.

## Comprobaciones y prueba pendiente

Release x64 v100 `/W4 /WX` recompilada y enlazada sin errores ni avisos con la
revisión de visibilidad/habilitación; instalada mediante `tools/dev-install.ps1`.
El acceso sigue en Ctrl+Intro y el CFG instalado no lo sobrescribe.
DLL y español instalados coinciden por SHA-256; 104 archivos protegidos conservan
sus hashes, incluidas partidas, preferencias, ejecutables y configuraciones
externas. SHA-256 de la DLL instalada:
`F78BCF727B81AB573D608D28EF921660237A444BD781A2E3988FA7282F85F263`.

127 comprobaciones por idioma pasan con v100 sobre ContextAccess.cpp y
ContextGui.cpp completos y las funciones reales de acciones de Sonar, con frontera
de juego/MyGUI simulada y L10n/KeyValues/Text reales. Cubren orden geométrico,
porcentajes, segundo panel, resaltado entre paneles, foco de ratón, rechazo de
deshabilitados, callback y objetivo exactos, cierre, sustitución de selección,
dependencias, reciclado de botones, carga anidada durante apertura, excepciones,
restauración de entradas, menú vacío y enlace con el lector de inventarios.

Estas comprobaciones no ejecutan los productores de Kenshi ni demuestran el
aspecto de sus skins, todos los objetivos de edificios, la interacción con otros
mods o la ejecución de tareas reales. La inspección del ejecutable orienta esos
contratos; falta la prueba del jugador.

Probar con una unidad, un edificio y un yacimiento: abrir con Ctrl+Intro,
recorrer la lista y comprobar que las opciones visibles y habladas coinciden;
ejecutar una opción y cerrar otra vez con Retroceso. Repetir desde Alt+A y
favoritos, con pausa previa, con varios seleccionados y, si hay uno disponible,
con un objetivo que muestre dos paneles. Comprobar también el acceso al inventario
cuando el menú lo ofrezca. El log usa los prefijos Context y Sonar: native action.
