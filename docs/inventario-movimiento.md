# Mover objetos desde el inventario accesible

6 sep 2026. Traslado al inventario, soltar al suelo y equipar verificados por el
jugador. Bolsas, pilas y recogida siguen pendientes de comprobación específica.

## Recorrido del jugador

I abre la lista existente. Intro sobre un objeto abre sus acciones; arriba y abajo
recorren destinos y «Tirar al suelo, toda la pila», Intro ejecuta y retroceso vuelve
al objeto. En una ranura de equipo el traslado se llama «Desequipar a…».
El destino principal y el contenido de las bolsas que lleva el personaje aparecen
por nombre. Los contenidos son secciones adicionales de la misma lista, accesibles
con izquierda y derecha; desde ellas se pueden devolver objetos al inventario.
El mundo permanece pausado. No se añade ninguna tecla: se usa la acción configurable
`Activate` que ya comparten los menús.

Recoger utiliza el recorrido que ya existía: sonar, categoría de objetos,
Mayús+Intro, Recoger. `Sonar::BuildActions` omitía `CONTAINER` aunque el barrido sí
lo incluía; ahora ofrece también `PICKUP` para las mochilas. Es una orden al juego,
no una transferencia instantánea a distancia; necesita que transcurra el tiempo.

## Investigación y contrato de las llamadas

Fuentes principales: cabeceras de KenshiLib instaladas en `deps/`, exportaciones
de `KenshiLib.dll`, tabla binaria `RE_Kenshi/RVAs/Steam_1.0.65.br` y desensamblado
del ejecutable `RE_Kenshi/Kenshi_x64.exe`. Las direcciones de los comentarios de
las cabeceras no coinciden con esta copia: se resolvió cada exportación a su
entrada de la tabla de punteros del DLL y de ahí al RVA de la tabla `.br`.
Ese archivo contiene enteros de 32 bits, no datos Brotli. El ejecutable principal
de Steam y el de RE_Kenshi tampoco son intercambiables para este análisis.

Hallazgos comprobados en el código nativo:

- `Inventory::removeItemDontDestroy_returnsItem(item, -1, false)` retira la pila
  completa sin copiarla ni destruirla y ejecuta los callbacks de desequipado.
  RVA resuelto: `0x749E10`.
- `InventorySection::addItem(item, 1)` intenta colocar la pila. El argumento
  **no es el tamaño de esa pila**: calcula `item->quantity + argumento - 1`.
  Pasarle la cantidad existente duplicaría objetos. RVA: `0x74BD70`.
- La inserción puede fusionar pilas, destruir el objeto de entrada al consumirlo
  entero, crear otras pilas y devolver `false` después de aceptar una parte.
  En ese caso deja la cantidad restante en el objeto de entrada.
- `InventorySection::_addItem(item, x, y)` registra el objeto, sus coordenadas,
  dueño y callbacks. RVA: `0x748BE0`. Solo se usa para devolver un resto a la
  huella original recién liberada, nunca para saltarse la capacidad del destino.
- `Inventory::dropItem` llama al dueño para colocarlo físicamente y después
  retira toda la pila. RVA: `0x745250`. `ContainerItem::dropItem` (`0x75CCD0`)
  delega en su equipador si existe; para contenidos de una bolsa se pide la
  colocación al personaje validado y se retira del inventario de la bolsa.
- `InventoryGUI::lockedItemCheck` no es una consulta pura: puede abrir el flujo
  de ganzúa. No se llama como filtro. Este primer menú deja los grilletes
  equipados al flujo de desbloqueo del juego, incluso si ya están abiertos.

Como referencia externa se localizaron
[ejemplos de KenshiLib](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples)
y [Organize the Inventory](https://github.com/Emkej/Organize-the-Inventory).
El contrato de movimiento anterior procede del SDK y del binario local; no se
dedujo de lo que prometen otros mods ni se copió su implementación.

## Límites y conservación

Antes de retirar se comprueban selección, pertenencia del objeto, pertenencia
de la bolsa, sección habilitada, compatibilidad y capacidad mediante el juego.
Los identificadores entre pulsaciones son `hand` y nombres, no punteros.
El menú ofrece el inventario principal, bolsas y ranuras de equipo compatibles.
Para equipar se consulta `isLimitedSlotCompatible(Item*)`, que también consulta
las restricciones del dueño mediante el callback nativo (RVA `0x74B0F0`).
Se exige ranura habilitada y vacía, igual que el recorrido inspeccionado de
`Inventory::equipItem`; no se sustituye automáticamente lo que ya lleva puesto.
Se reutiliza la transferencia con devolución al origen y se comprueba que el
objeto figure en el destino antes de anunciar que se ha equipado. Se admite
un objeto por operación de equipar, no pilas de equipo.
No se permite introducir bolsas en otras bolsas. Se lee un nivel de contenidos.

Si la inserción devuelve un resto, vuelve a su huella original. El anuncio distingue
rechazo completo de traslado parcial. Una fusión completa no vuelve a consultar el
puntero consumido. Soltar solo se confirma si el objeto resuelto vuelve como
`onGround()` y ha desaparecido de la sección. Cada operación reconstruye la lista,
recalcula pesos y conserva una posición próxima a la fila de origen. El log escribe
acción, nombre, cantidad, sección de origen y las filas resultantes.

## Verificación auditiva

La primera prueba de las 19:58–20:00 falló antes de ejecutar las operaciones.
El log mostraba diez destinos para el Iron Club, incluidas botas y cabeza,
y «The item or character has changed» al intentar tirar o trasladar.
El personaje tenía dos objetos equipados y ninguna mochila: `backpack_attach`
era una ranura vacía. Las secciones del cuerpo conservaban una copia del mismo
`hand`, pero su comparación virtual con el dueño devolvía falso. Eso anulaba el
filtro de destinos y hacía tratar el inventario del personaje como una bolsa.

Se sustituye esa comparación en todo `Pack` por identidad de los objetos
resueltos dentro de la llamada; no se conservan punteros entre pulsaciones.
El menú de esa partida debe ofrecer solo inventario principal y tirar.
El log enumera ahora las acciones y distingue fallo de selección, pertenencia
del objeto y pertenencia de las bolsas. El jugador confirmó después que puede
mover al inventario y soltar al suelo. Se añade «Equipar en…» a petición suya.

El jugador confirmó el éxito de la prueba siguiente. El log del 6 sep registra:

- 20:17:08: Iron Club pasa de `hip` a `back` y se lee equipado.
- 20:17:33: Iron Club pasa de `back` a `main` y deja de leerse equipado.
- 20:17:48: Rag Loincloth pasa de `legs` a `main`; quedan ambos en el inventario.
- 20:18:02: Rag Loincloth pasa de `main` a `legs` y se lee equipado.
- 20:18:11: Iron Club pasa de `main` a `hip` y se lee equipado; `main` queda vacío.

En estas transferencias se conservan los dos objetos, una unidad de cada uno y
4,4 de peso total. La presencia en los destinos figura como `item present=1`.
Esto confirma también el traslado entre las dos ranuras de arma. No prueba por
sí solo cambios de modificadores, bolsas, pilas o el rechazo de una ranura ocupada.

## Comprobaciones adicionales pendientes

1. Comprobar los modificadores de V al equipar/desequipar. Intentar desequipar
   con inventario lleno y equipar en una ranura ocupada, sin perder objetos.
2. Con una mochila, entrar en su contenido, mover un objeto dentro y devolverlo.
   Probar mochila equipada y llevada en el inventario principal.
3. Trasladar una pila a otra compatible y verificar la cantidad total antes y
   después. Probar un destino con espacio insuficiente y conservar los restos.
4. Tirar desde el inventario y desde la mochila. Buscar el objeto en el sonar,
   ordenar Recoger, reanudar y comprobar que vuelve. Repetir con una mochila.
5. Retroceso desde las acciones vuelve al objeto; otro retroceso cierra. I cierra
   directamente. D sigue describiendo el objeto. Comprobar la pausa previa.

La confirmación del jugador cubre las operaciones indicadas arriba; estas
comprobaciones adicionales no se dan por verificadas por extensión.
