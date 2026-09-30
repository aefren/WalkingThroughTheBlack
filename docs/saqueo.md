# Saqueo accesible

Actualización del 30 sep 2026: los resultados de saqueo siguen anunciándose y
registrándose bajo `Loot:`, pero ya no entran en Alt+D. Alt+D queda reservado al
diálogo nativo; las referencias inferiores al diario accesible son históricas.
Detalles: [Historial de diálogo accesible](historial-dialogo.md).

Actualización del 9 sep 2026: el jugador solicita ampliar el límite compartido de recogida de recursos y personajes caídos a **15 metros espaciales inclusive**. El predeterminado y el CFG distribuido usan ahora `loot_pickup_metres = 15`; se conservan altura, comparación sin redondear y restricciones nativas. Los valores personalizados siguen prevaleciendo. Las referencias a 5 metros y sus pruebas más abajo son históricas. Pendiente de validación del nuevo alcance en Kenshi con NVDA.

Implementado el 8 de septiembre de 2026. Apertura y recogida probadas por el jugador con NVDA; commit autorizado.

Por petición del jugador, el saqueo limita provisionalmente la recogida a
5 metros espaciales inclusive, sin redondear. La consulta sigue disponible a
distancia y un rechazo conserva la lista abierta. Se mantienen las restricciones
nativas adicionales. `loot_pickup_metres = 5`; el jugador confirma que la
compilación conjunta funciona bien y autoriza el commit el 9 sep 2026.
La [revisión de distancia del 9 sep](distancia-inventarios.md) documenta la
recogida distante de un recurso, la corrección y sus comprobaciones.

## Problema y comportamiento

La orden nativa `LOOT_TARGET` no recogía automáticamente los objetos. Abría una
interacción que el lector de comercio ignoraba por no ser una transacción con
dinero. Por eso elegir Loot podía quedarse sin una lista hablada y sin ningún
objeto añadido al inventario.

Ahora Loot, desde las órdenes del sonar o del objeto seleccionado en el cursor,
solicita una sesión nativa `TW_LOOTING` para el personaje seleccionado y el objetivo
exacto. Se anuncia la solicitud y, después de comprobar las dos ventanas nativas,
se abre una lista modal con los objetos del objetivo. Incluye equipo y contenido
de la mochila equipada. Elegir Loot abre esta lista; Intro sobre un objeto intenta
recoger una unidad.

- Arriba/abajo recorren los objetos; Inicio vuelve a la guía y Fin va al último.
- Izquierda/derecha o Re/Av Pág alternan el objetivo y el inventario propio.
- Intro recoge una unidad del objetivo. El inventario propio sirve para consultar.
- D lee la descripción nativa; F1 o numérico 5 repiten la posición actual.
- Retroceso cierra el saqueo y restaura el estado previo de pausa y controles.

En una sesión de inventario de edificio, Intro sobre el lado del edificio recoge
una unidad como antes; sobre el inventario principal del personaje deposita una
unidad en el edificio. Esto permite, por ejemplo, guardar libros en una mesa de
investigación. La transferencia usa las comprobaciones nativas de Kenshi y se
confirma comparando ambos inventarios antes y después. El inventario propio sigue
siendo de solo lectura al saquear personajes caídos. Por ahora no se depositan
objetos equipados ni contenido de mochilas. La transferencia inversa está
implementada, pero aún requiere confirmación dentro del juego.

Si falta distancia se anuncia que hay que usar Go to y volver a elegir Loot.
Cambiar de personaje, perder el objetivo, que deje de estar caído o que el juego
cierre las ventanas termina la sesión. No se cambia a otro objetivo ni se reintenta
una transferencia automáticamente. Las ventanas nativas de confirmación conservan
prioridad. Los resultados se guardan en el diario accesible (Alt+D al cerrar).

## Implementación

`Loot` mantiene las fases Requested, Opening y Browsing, y los identificadores
`hand` del jugador y del objetivo. Espera a que el sonar ceda el modal para llamar
a `ForgottenGUI::showTradeWindow`. El límite de apertura es `loot_wait_ms`, 3000 ms
por defecto (250–15000), contando solo tiempo en que se puede consultar el juego.

No se accede directamente a `InventoryGUI::traders`: el SDK lo declara, pero la
biblioteca no exporta ese símbolo. Se valida la pareja con consultas recíprocas
a `getTrader1Trader2`, identidad de inventarios/personajes, visibilidad y ausencia
de pago en ambas direcciones. La mochila solo es operable si está registrada como
ventana hija de esa pareja. Se abre con `showBackpack` y se resuelve de nuevo.
Estas funciones y `TW_LOOTING` se contrastaron con las cabeceras, exportaciones y
desensamblado local de Kenshi; todavía requieren validación dentro de la partida.

`InventoryAccess` comparte con Trade la resolución del objeto en sus coordenadas
actuales y la traducción de códigos nativos. No se cambia el filtro de comercio
con dinero. Cada transferencia utiliza `RClickAutoTrade(section, x, y,
destination, true, true)` una sola vez, con comprobaciones nativas de robo,
compatibilidad y espacio. Al recoger, el origen es el objetivo y el destino el
personaje; al depositar en un edificio, se invierten. Los depósitos solo aceptan
filas de la sección `main` del personaje. Se procesa el resultado antes de volver
a consultar las ventanas, porque la detección de robo puede cerrarlas.

El anuncio de transferencia exige comprobar los inventarios antes y después:
una unidad menos del objeto elegido en el origen y una unidad más compatible en
el destino. Se comparan identificadores FCS, fabricante, material, color, nivel,
calidad y cargas; el nombre visible no demuestra identidad. Admite dividir pilas
y fusionarlas con una pila existente. Si no hay una correspondencia inequívoca,
se anuncia que no se pudo confirmar y se actualizan las listas sin repetir la orden.
Se lee la sección real de llegada. Si aparece un diálogo nativo, la comprobación
se aplaza hasta volver al juego.

El log `Loot:` registra solicitud, resolución de pareja, objetos, código nativo,
cantidades antes/después, confirmación y liberación de controles. El cierre solo
solicita cerrar la pareja que abrió esta sesión; no cierra una pareja sustituta.

## Verificación

Compilación Release x64 con v100, /MD /W4 /WX: correcta, sin avisos ni errores.
18 claves de saqueo y sus parámetros comprobados en inglés y español.

132 comprobaciones temporales sobre Loot, InventoryAccess, LootReceipt, Modal,
Ring y L10n reales con la frontera de Kenshi simulada. Incluyen equipo con inventario
principal vacío, división y fusión de pilas, falta de espacio, robo que cierra la GUI,
respuesta OK sin cambios, desaparición sin llegada, objetos de calidad distinta,
identidades caducadas, cambio de personaje, despertar, distancia, pareja incorrecta,
comercio con pago, mochila, fallo al abrirla, diálogos diferidos, cancelación, timeout,
segundo plano, restauración de pausa y traducción española. No verifican el ABI
en ejecución, el teclado de Kenshi ni la salida de NVDA.

Guía de prueba en partida (el recorrido básico ya está probado; quedan los casos indicados abajo):

1. Acercarse al bandido inconsciente, abrir sus órdenes y elegir Loot. Debe anunciar
   la apertura y enumerar también sus armas/ropa aunque la cuadrícula principal esté vacía.
2. Recorrer los objetos y pulsar D. Pulsar Intro sobre uno: debe oírse el resultado
   y su ubicación real. Cambiar al inventario propio para comprobarlo.
3. Cerrar con Retroceso, revisar el objeto con I y el resultado con Alt+D.
4. Comprobar también distancia insuficiente, inventario lleno, pilas y mochila,
   detección de robo, cancelación y apertura tanto en pausa como en marcha.

### Prueba del jugador, 8 sep 2026, 15:58–16:01

El jugador confirma el funcionamiento y la recogida, y autoriza el commit si el log
lo corrobora. A las 16:01:02, RClickAutoTrade devuelve 0 y se confirma la transferencia
de Wooden Sandals: el origen pasa de dos filas a una y el destino de tres a cuatro.
El identificador 15121-1308349568-0-0-3 desaparece del bandido y llega a Skins en
Boots, equipado. Tras cerrar la sesión, I enumera las sandalias y D lee su descripción,
incluida la procedencia «Stolen from: Hungry bandit leader». La apertura anterior
había enumerado también Halfpants (ragged). No hay excepciones ni fallos de Tolk
registrados; el cierre libera la sesión accesible.

Quedan por probar específicamente Alt+D, descripción dentro del saqueo, pilas,
mochila, inventario lleno, detección de robo, distancia insuficiente y restauración
de pausa tanto en pausa como en marcha. Esta prueba no los da por verificados.
