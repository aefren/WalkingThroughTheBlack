# Inventario de recursos y recogida del producto minado

Actualización del 30 sep 2026: los resultados de transferencia conservan voz y
registro `Loot:`, pero dejan de guardarse en Alt+D. Alt+D contiene solo diálogo
nativo; las referencias inferiores a ese historial son anteriores al cambio.
Detalles: [Historial de diálogo accesible](historial-dialogo.md).

Actualización del 19 sep 2026: la sesión de inventario de un edificio permite
depositar una unidad de un objeto del inventario principal del personaje en el
edificio. Las secciones equipadas y el contenido de mochilas siguen siendo de
consulta. La transferencia inversa reutiliza el intercambio nativo y confirma
origen/destino por identidad y cantidad; pendiente de prueba dentro de Kenshi.

Actualización del 14 sep 2026: la detección de minerales pasa a la función nativa,
sin comparar nombres. Open inventory se ofrece por inventario nativo existente a
edificios físicos, incluidos recursos y almacenes. Esta nota sustituye las guardas
por `sonar_resource_names` y la API RequestResource descritas históricamente debajo.
Detalles y prueba auditiva pendiente: [Identidad nativa](identidad-nativa.md).

Actualización del 9 sep 2026: el jugador solicita ampliar el límite compartido de recogida de recursos y personajes caídos a **15 metros espaciales inclusive**. El predeterminado y el CFG distribuido usan ahora `loot_pickup_metres = 15`; se conservan altura, comparación sin redondear y restricciones nativas. Los valores personalizados siguen prevaleciendo. Las referencias a 5 metros y sus pruebas más abajo son históricas. Pendiente de validación del nuevo alcance en Kenshi con NVDA.

9 de septiembre de 2026. Apertura y recogida confirmadas por el jugador con NVDA;
commit autorizado tras revisar el log y la captura. La investigación original
del log, captura y wiki queda debajo.

La nueva prueba 10:53 confirma recoger Raw Iron a 87,301 metros. Por petición
del jugador se aplica un límite provisional de 5 metros espaciales inclusive
al recoger, sin redondear y manteniendo la consulta a distancia. Un rechazo
conserva la lista abierta; Retroceso permite cerrar y acercarse con Go to.
Configurable con `loot_pickup_metres = 5`. El jugador confirma el funcionamiento
de la compilación conjunta y autoriza el commit el 9 sep 2026.
Véase [Apertura y distancia de inventarios](distancia-inventarios.md).

## Uso implementado

Seleccionar Iron Resource u otro yacimiento reconocido en el sonar integrado,
Alt+A, el explorador o favoritos. Mayús+Intro abre sus órdenes; después de Use
aparece **Open inventory**. Se solicita la pareja nativa del recurso y del
personaje, sin emitir una orden de IA ni sustituir el trabajo de minería.

- Arriba/abajo recorren las pilas; cada fila dice nombre, cantidad y sección.
- Intro en el lado del recurso recoge una unidad. En el inventario propio, Intro
  deposita una unidad del inventario principal en el edificio. Izquierda/derecha
  o las páginas alternan recurso e inventario propio.
- D describe; F1/numérico 5 repite. Inicio vuelve a la guía y Fin al último objeto.
- Un recurso vacío lo anuncia expresamente y no intenta recoger.
- Retroceso cierra y restaura pausa/controles, esperando soltar la tecla.

La elegibilidad exige un edificio físico reconocido por `sonar_resource_names`
y un inventario nativo existente, también vacío. La apertura vuelve a verificar
esa identidad. No basta con haber asignado un edificio cualquiera a una categoría.
La desaparición o el cambio de personaje terminan la sesión. Distancia insuficiente
pide Go to y volver a abrir; un rechazo por espacio se anuncia sin repetir la orden.
El límite de apertura reutiliza `loot_wait_ms` y cuenta solo tiempo elegible.

La recogida usa `RClickAutoTrade` con comprobaciones nativas de robo y espacio.
Solo se confirma después de verificar pérdida en origen y llegada compatible
en destino, incluida la mochila equipada y las pilas divididas/fusionadas.
Se anuncia la sección real de llegada y se guarda el resultado en Alt+D.
Una respuesta ambigua no provoca un segundo intento.

## Prueba del jugador, 9 sep 2026, 09:10–09:11

El jugador confirma que funciona bien y autoriza el commit si la revisión no
encuentra fallos. El log instalado, sesión iniciada a las 09:08:37 y revisada
hasta las 09:11:23, corrobora este recorrido:

- 09:10:40: el explorador selecciona Iron Resource, identidad
  `742-401611328-2069-11111-0`; sus órdenes incluyen Open inventory después de Use.
- 09:10:50: se solicita TW_LOOTING y se verifica la pareja nativa sin pago.
  La sección de producción se llama `out` y contiene una unidad de Raw Iron,
  identidad `5139-2539306752-0-0-4`. El personaje tiene tres objetos y no mochila.
- 09:11:03: D lee la descripción nativa de Raw Iron, incluidos peso de 9 kg
  y valor de venta de 64 cats. Leer ese valor no constituye una venta.
- 09:11:10: un único intento de recogida recibe aceptación nativa; el origen
  pasa de una fila a cero y el destino de tres a cuatro. La misma identidad
  y cantidad llegan a Inventory. El mod anuncia «Took one Raw Iron. Inventory».
- 09:11:23: se cierra la sesión y se devuelven los controles habilitados.

No se registran excepciones, recogidas sin confirmar ni respuestas falsas de
Tolk en esta sesión. La captura posterior muestra las ventanas cerradas, el
juego pausado y Goal: Operating machine junto al yacimiento. No muestra el
mineral en inventario ni demuestra reanudación de minería o venta. La cantidad
recogida está corroborada por las instantáneas del log, no por la captura.

Esta prueba documenta la apertura desde el explorador, descripción, recogida
de la última unidad y cierre. No documenta por separado I, Alt+D, el anuncio
de vacío, varias unidades por pila, mochila, rechazos, distancia, ambas pausas
ni las otras tres rutas de apertura. No se encontraron fallos en esta revisión.

## Lo observado antes de implementar

El log instalado `mods/WalkingThroughTheBlack/WalkingThroughTheBlack.log`,
sesión iniciada a las 08:22:41 y revisada hasta las 08:23:55, registra:

- 08:22:57: favorito **Iron Resource**, a 7 metros.
- 08:23:03: sus únicas órdenes son **Go to** (29) y **Use** (87).
- 08:23:07: se emite Use contra ese recurso y se devuelven los controles.
- 08:23:17: el HUD de **alffredin** dice **Goal: Operating machine**,
  **Labouring 3**, carga 0 %, 703 cats y día 1, 20:30.
- 08:23:32: Alt+Fin conserva ese Iron Resource, identidad
  `742-401611328-2069-11111-0`, en Very near, centro, a 7 metros.
- 08:23:53: la consulta de estado vuelve a decir Operating machine.

La captura aportada muestra alffredin junto al yacimiento y los mismos datos
del HUD. El panel de trabajos dice que no hay trabajos asignados: se ha dado
una orden de uso, sin un trabajo permanente registrado. No aparece la ventana
de producto del recurso. Ni la captura ni este log permiten contar el mineral,
medir su progreso o afirmar que el almacén esté lleno. Tampoco permiten medir
todo el tiempo de minería anterior que relata el jugador. No se registran
excepciones ni respuestas falsas de Tolk en esta sesión.

## Proceso confirmado en la wiki

La sección Trading de [Getting Started](https://kenshi.fandom.com/wiki/Getting_Started#Trading)
describe recoger el mineral abriendo el saqueo del yacimiento mediante el menú
del botón derecho, o seleccionando el yacimiento y abriendo el inventario del
personaje. Después se transporta el material hasta una tienda y se vende.
Por tanto, trabajar en el recurso y pasar el producto al personaje son dos
operaciones distintas en el recorrido manual.

[Money Making Strategies, Mining Deposits](https://kenshi.fandom.com/wiki/Money_Making_Strategies#Mining_Deposits)
precisa que el depósito acumula un máximo de **cinco unidades** antes de llenarse
y detener el trabajo. Vaciarlo permite continuar; la página especifica la
reanudación para personajes con un trabajo asignado. Que el jugador lleve mucho
tiempo minando hace pertinente consultar ese almacén, pero no demuestra que
su depósito concreto contenga cinco unidades.

El producto de Iron Resource es [Raw Iron](https://kenshi.fandom.com/wiki/Raw_Iron),
con peso de 9 kg por unidad según la wiki. El hierro en bruto puede venderse
siguiendo el recorrido anterior; no es necesario refinarlo para esa venta.
Los precios efectivos deben leerse del comercio de la partida.

Consulta web realizada el 9 sep 2026. Fandom bloqueó la apertura directa de
varias páginas; los pasajes anteriores se recuperaron mediante los resultados
indexados de esas mismas páginas. La wiki confirma la mecánica de juego, no
las funciones internas ni el estado actual del inventario de esta partida.

## Diagnóstico anterior a la implementación

`Sonar.cpp`, en `BuildActions`, ofrecía OPERATE_MACHINERY cuando el edificio tenía
`getUseableStuff()`, pero no una acción para abrir su inventario. LOOT_TARGET
se ofrecía a personajes caídos. Esto explica las dos opciones del log original.

`Loot.cpp` ya resolvía una pareja de inventarios, leía los objetos, permitía
recoger una unidad y verificaba su llegada. Sin embargo, exigía dos personajes
y que el objetivo estuviera caído. Añadir solamente Loot al recurso no bastaba.

Las cabeceras locales de KenshiLib ofrecen estas vías para investigar la
ampliación, sin convertir sus direcciones documentadas en offsets del mod:

| Necesidad | Punto encontrado en el SDK |
|---|---|
| Resolver el inventario del recurso | `Building::getInventory()` |
| Abrir la ventana de un edificio | `ForgottenGUI::showInventoryBuilding(const hand&)` |
| Abrir una pareja nativa | `ForgottenGUI::showTradeWindow(a, b, TW_LOOTING)`; hay que confirmar su recorrido para edificios |
| Comprobar dueño y pareja | `InventoryGUI::getCallbackObject()`, `getInventory()` y `getTrader1Trader2()` |
| Consultar producto, cantidad y lleno/vacío | `StorageBuilding::getProductionItemData()`, `getCurrentProductionQuantity()`, `isProductionFull()` e `isProductionEmpty()` |
| Identificar la salida de producción | `ProductionBuilding` hereda de `StorageBuilding`; su layout declara nombre de salida y barra de progreso |
| Transferir según reglas del juego | `InventoryGUI::RClickAutoTrade(...)`, ya usado por Loot y Trade |

Estas declaraciones son evidencia de una vía viable, no una prueba de apertura
de este Iron Resource. La instrumentación registra inventario, secciones,
cantidades y dueño de ventana. No se debe
suponer una clase derivada por el nombre visible ni llamar a un edificio personaje.

`InventoryAccess` ya comparte la resolución de objetos en sus posiciones actuales
y los códigos de error. `LootReceipt` verifica pérdida en origen y llegada
compatible en destino, incluyendo división y fusión de pilas. Conviene reutilizar
esa comprobación adaptando la captura del origen a edificios. La consulta de
producción y las transferencias deben pasar por el hilo de UI y conservar los
identificadores `hand`, sin guardar punteros prestados entre fotogramas.

## Implementación y comprobación nativa

`ActionOption::resourceInventory` distingue la acción de ventana de una orden
de IA. `ActivateAction` la deriva a `Loot::RequestResource`; no pasa NULL_TASK
a Kenshi ni consulta probabilidades para abrirla. La ruta de `Loot::Request`
para personajes conserva la exigencia de que estén caídos.

La sesión guarda dueños `RootObject` y comprueba cada ventana mediante
`getCallbackObject`, su inventario, visibilidad y pareja recíproca. Las lecturas
entre fotogramas conservan `hand`; las instantáneas y filas se copian. Se
mantienen prioridad de diálogos, restauración compartida de controles y cierre
exclusivo de la pareja solicitada. El log usa `Loot: requested resource`, las
secciones incluso vacías, cantidades antes/después y el resultado nativo.

Se resolvieron las exportaciones de KenshiLib mediante su tabla de punteros y
`RE_Kenshi/RVAs/Steam_1.0.65.br`, y se inspeccionó el ejecutable local de esa
versión. Son referencias de investigación; el plugin llama al SDK:

- `showTradeWindow` (0x790C90) guarda una solicitud diferida y los dos handles.
- `_showTradeWindow` (0x790D00), con TW_LOOTING, llama a `showInventory` para
  ambos RootObject. Solo el primer participante tiene que ser del jugador;
  el segundo puede ser un edificio.
- `showInventory` (0x6E6080) pide el layout virtual del dueño, lo que permite
  utilizar el inventario de producción sin construir otra rejilla.
- `getCallbackObject` (0x70C440) y `getTrader1Trader2` (0x70D100) permiten
  verificar identidad y pareja sin convertir un edificio en personaje.
- `getBackpack` (0x70CEE0) consulta la sección de mochila y devuelve nulo si
  no existe; se comprobó su uso seguro en el inventario del recurso.

Release x64 con v100, /MD /W4 /WX compilada sin errores ni avisos.
472 comprobaciones temporales fuera del repositorio ejecutan Loot, InventoryAccess,
LootReceipt, Modal, GameplayInput, Ring, L10n, KeyValues y Text reales, sustituyendo
la frontera de Kenshi. Incluyen inglés/español, ambas pausas, personajes caídos y
recursos, división/fusión/última unidad, vacío, mochila, recibos ambiguos,
distancia, falta de espacio, robo que cierra ventanas, diálogo diferido,
desaparición, cambio de personaje, coordenadas actualizadas, pareja incorrecta,
pago rechazado, timeout, segundo plano, propiedad compartida de controles,
despertar y reset. Todas pasan. No son una ejecución de las cuatro rutas completas
de teclado dentro de Kenshi ni una prueba auditiva.

Las 15 claves nuevas y sus parámetros coinciden en inglés/español. Instalado
mediante `tools/dev-install.ps1` con Kenshi cerrado; DLL y traducción instalada
coinciden por SHA-256. Nueve archivos protegidos conservan sus hashes: CFG,
preferencias del sonar, archivos de favoritos y los tres archivos externos
permitidos por el contrato de instalación.

La lectura del estado lleno y del progreso permitiría después entender cuándo
conviene recoger. Sus valores y límites deben salir del juego; el cinco de la
wiki no debe convertirse en una capacidad fija del código.

Para completar el recorrido hasta vender queda comprobar el mineral en I,
hablar con un comerciante, venderlo y contrastar cantidad y cats en el log.
La venta está
implementada en Trade, pero conserva pendiente su prueba específica según
[`comercio.md`](comercio.md). También habrá que comprobar vacío, lleno, pilas,
mochila, distancia y cierre con ambas pausas. La apertura y recogida ya resultan
alcanzables con el teclado y están confirmadas por el jugador.
