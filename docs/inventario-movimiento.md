# Mover objetos desde el inventario accesible

## Equipar un Juncoarco, 21 sep 2026

Funcionamiento confirmado por el jugador; commit autorizado.

La captura muestra ambas ranuras de arma vacías después de desequipar el
Wakizashi y el Juncoarco en `main`. El log 08:37:03–08:37:27 contiene cuatro
intentos. Al principio, `back` aún estaba ocupado por el Wakizashi y Pack lo
rechaza correctamente. Después de moverlo a `main`, hip y back están vacíos,
pero ambos intentos anuncian que el objeto no cabe. El menú ofrece las dos
ranuras porque `isLimitedSlotCompatible(Item*)` devuelve verdadero para ambas.

El contrato real de `Inventory::equipItem`, RVA `0x74bb10` en Steam 1.0.65,
no llama a `InventorySection::hasRoomForItem`. Recorre las secciones de equipo,
exige que estén habilitadas y vacías, comprueba `isLimitedSlotCompatible`, compara
`Item::itemWidth/itemHeight` con `InventorySection::width/height` y finalmente
llama `addItem(item, 1)`. Pack añadía una consulta genérica de capacidad que
devuelve falso incluso para la sección de equipo vacía.

El menú y la ejecución usan ahora la huella viva para equipo. Así se omite hip,
de 7×1, para un arma de dos filas y se conserva back, de 10×2. Las secciones
ordinarias y contenedores mantienen `hasRoomForItem`; la inserción, retirada y
devolución al origen siguen pasando por la transferencia existente. El log
desglosa habilitación, compatibilidad, huella, espacio y contenedor anidado, y
cada fila de inventario registra sus dimensiones.

Ocho comprobaciones de frontera validan Juncoarco y Wakizashi contra 10×2 y 7×1,
objeto sobredimensionado, punteros nulos y el falso rechazo de la consulta
genérica. Pasan con v100 `/W4 /WX`; no ejecutan widgets ni inventarios reales.
Evidencia local en `build/equipment-footprint-check/`.

Release x64 v100 `/W4 /WX` compilada sin errores ni avisos; registro en
`build/equipment-footprint-build.log`. Instalada mediante
`tools/dev-install.ps1`. La DLL compilada y la instalada coinciden: SHA-256
`4DE80247FAAD14A434CE125454D6D85251C41F6E9ADCC37899F786285BAD495B`.

El log 08:54:15–08:54:22 confirma la prueba real. Para el Juncoarco 6×2, el
menú ofrece únicamente `Equip in Back`; no expone hip 7×1. Al confirmar, el
destino back registra `enabled=1`, `compatible=1`, `footprint=1`, `room=1` y
`nested container=0`. La reconstrucción encuentra el Juncoarco equipado y Tolk
anuncia el resultado. A las 08:55:29–08:55:33 un Wakizashi 6×1 sí recibe las
dos opciones y se equipa en hip con las mismas cinco comprobaciones válidas.
No aparecen rechazos ni excepciones del mod. El jugador confirma que funciona.

## Soltar desde una mochila, 21 sep 2026

Funcionamiento confirmado por el jugador; commit autorizado.

El log 08:15:30–08:16:55 muestra dos intentos de soltar una pila de cinco Placas
de Hierro desde `backpack_content` de la Mochila de Madera equipada por Caitlin.
La pertenencia del contenedor se revalida correctamente en `backpack_attach`,
pero ambos intentos terminan en `pack.unconfirmed`; al reconstruir la lista, la
pila sigue dentro de la mochila con cantidad cinco y peso diez. No se pierde ni
duplica. Tolk devuelve éxito en todos los anuncios y no hay excepciones.

El orden de las llamadas era incorrecto para un inventario contenedor. Pack
pedía primero a `CharacterHuman::dropItem` la colocación física y después llamaba
`removeItemDontDestroy_returnsItem` sobre la mochila. La primera llamada limpia
`Item::isInInventory`; la segunda comienza rechazando el objeto cuando esa marca
ya está limpia, de modo que nunca retira su fila. Es la secuencia observada en
Steam 1.0.65: `CharacterHuman::dropItem` RVA `0x5c9cb0` e
`Inventory::removeItemDontDestroy_returnsItem` RVA `0x749e10`.

Para una sección de contenedor, Pack retira ahora la pila completa con
`removeItemDontDestroy_returnsItem(item, -1, false)` antes de llamar al personaje
que la coloca físicamente. Conserva las coordenadas de la fila y la restaura con
`_addItem` si Kenshi no confirma `onGround()`, también ante una excepción. La
ruta del inventario corporal conserva `Inventory::dropItem`, ya validada en la
prueba del 6 de septiembre. El log añade el estado final: handle válido, suelo y
presencia en la sección de origen.

La frontera simulada reproduce el rechazo con el orden anterior y comprueba el
nuevo orden, la restauración cuando no se alcanza el suelo y el rechazo de una
fila obsoleta: siete comprobaciones pasan con v100 `/W4 /WX`. No ejecutan el
objeto real ni validan NVDA. Evidencia local en `build/container-drop-check/`.

Release x64 v100 `/W4 /WX` compilada sin errores ni avisos; registro en
`build/container-drop-build.log`. Instalada mediante `tools/dev-install.ps1`.
La DLL compilada y la instalada coinciden: SHA-256
`66FB2304765C60E3338BD4B120CA680F827D3AEAFC6738B4CF94A8F120979E1B`.

El log confirma dos recorridos desde la Mochila de Madera: Material de
Construcción x2 a las 08:26:39 y Placas de Hierro a las 08:29:52. También
confirma cinco objetos desde `main` entre 08:26:52 y 08:31:51. Todos producen
handle válido, `on ground=1`, `in source=0` y anuncio de éxito; no se ejecuta la
restauración defensiva ni aparecen excepciones. El jugador confirma que funciona.
Dos recorridos posteriores, a las 09:09:26 y 09:09:29, vuelven a terminar con
handle válido, `on ground=1` e `in source=0`.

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
