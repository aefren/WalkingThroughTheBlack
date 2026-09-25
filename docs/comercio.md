# Comercio accesible

6 sep 2026. Apertura estable y compras confirmadas por el jugador y el log.
Descripción primero con D, saldos solo con Mayús+T y navegación sin repetir
comprar/vender confirmados de oído por el jugador.

## Evidencia de partida

El log de las 20:35 registra sonar → Barman → acercarse → Hablar → respuesta
«1. Let's trade.» a las 20:35:58. La captura del jugador muestra el inventario
de SKINS a la izquierda, BARMAN a la derecha, 8.843 cats del comerciante y
1.000 del jugador. El acceso al comercio ya se alcanza mediante el diálogo;
faltaba leer las dos listas y dar las órdenes de compra y venta.

## Recorrido implementado

La lista aparece al detectar una sesión comercial de pago visible. Se pausa el
mundo mediante `Modal`, con devolución de su estado anterior al salir. Empieza
siempre en comprar. Los saldos se consultan únicamente con Mayús+T.

- Arriba/abajo recorren los objetos. Inicio vuelve a la guía; Fin al último.
- Izquierda/derecha o las páginas cambian entre comprar y vender.
- Cada fila dice nombre, cantidad, equipo/mochila cuando corresponda y las
  líneas de precio que construye Kenshi, incluida la información de recompra.
- D abre el tooltip como una lista: descripción primero y después cada fila
  nativa por separado. Arriba/abajo recorren sus partes y Retroceso vuelve al
  mismo objeto del comercio.
  Comprar/vender se indica en la guía, sin repetirse en cada objeto.
- Intro ejecuta una sola unidad. No hay compra masiva ni repetición al mantener
  la tecla. También funcionan los otros enlaces configurados de `Activate`.
- Mayús+T consulta ambos saldos.
- Retroceso activa el cierre nativo del comerciante y devuelve el control.

Las ventas incluyen las ranuras del personaje y los contenidos de su mochila
equipada cuando Kenshi permite obtener su ventana comercial. Se abre esa mochila
mediante `showBackpack(true)` al entrar. Otros contenedores transportados no se
recorren de forma recursiva: sus contenidos se pueden sacar con I antes de comerciar.

## Contrato investigado

Fuentes: cabeceras locales de KenshiLib, exportaciones de KenshiLib.dll, tabla
`RE_Kenshi/RVAs/Steam_1.0.65.br` y desensamblado de `RE_Kenshi/Kenshi_x64.exe`.
Los RVA se resolvieron desde las exportaciones; no se usaron los comentarios
de las cabeceras como direcciones del ejecutable instalado.

- `InventoryGUI::isTradingForMoney_static()` (`0x710240`) identifica al dueño
  no jugador de una sesión de pago. Se exige además ventana visible y relación
  de pago entre los dos GUI concretos. Una ventana de saqueo no abre comercio.
- `getTrader1Trader2` (`0x70D100`), llamado sobre el inventario del jugador,
  devuelve el otro inventario y su posible ventana hija. Sus nombres no
  significan «jugador, comerciante»; el receptor de la llamada importa.
- Se usa el `getInventory()` virtual de la ventana comercial. Un
  `ShopTraderInventory` puede reunir existencias de varios contenedores:
  leer solamente `Character::getInventory()` del barman no lee la tienda.
- `RClickAutoTrade(section, x, y, sendingTo, true, true)` (`0x713150`) busca
  el objeto por casilla, comprueba restricciones, separa **una unidad** de la
  pila y cobra después de colocarla. Resta del receptor y suma al emisor mediante
  `Inventory::takeMoney`. Si no cabe o no puede pagarse, devuelve el objeto.
  Los dos booleanos mantienen los controles de robo y la respuesta nativa.
- El precio de esta llamada usa el estado de recompra además del indicador
  de propietario jugador. Por eso la lectura usa `getTooltipTradeValue`
  (`0x79DC00`) y `getBuyBackGUIInfo`; no multiplica un precio base propio.
- `windowButtonPressed(NULL, "close")` (`0x70D410`) no usa el argumento de
  widget para cerrar: entrega el identificador de la ventana al gestor nativo.
  No se conserva ni se utiliza el puntero después de pedir el cierre.

La lista solo guarda texto, sección y `hand`. Antes de ejecutar vuelve a resolver
personaje, comerciante, GUI, sección y casilla; confirma la identidad del objeto.
No se conservan GUI ni `Item*` entre fotogramas y no se comparan `hand` mediante
su igualdad virtual, que falló en las pruebas del inventario.

## Diagnóstico, verificación y casos pendientes

La primera prueba (20:58:51–20:59:01) mostró 26 instantáneas y 25 cierres,
sin transacciones y con los saldos constantes en 1.000/8.843. La identidad de
la sesión usaba el `hand` del objeto de tienda y lo comparaba con el objeto
resuelto del mundo. `InventoryTraderGUI::getCallbackObject` devuelve el
`ShopTrader` auxiliar; `getCallbackCharacter` devuelve su personaje real
(RVA resuelto `0x70C970`, frente a `0x70C990` para el objeto auxiliar).
Se corrige guardando el `hand` del personaje de este último accesor. El stock
y el pago siguen usando la ventana de tienda. Ahora el log incluye ambas
identidades y el motivo del cierre; una identidad que no se pueda resolver al
abrir se rechaza una sola vez, hasta que cierre la sesión nativa. Esta corrección
fue confirmada en la siguiente prueba con NVDA.

La sesión de las 21:10–21:13 permanece abierta y registra dos compras correctas:
Greenfruit, 3 → 2 unidades, jugador 1.000 → 977 y comerciante 8.843 → 8.866;
Dried Meat, 1 → 0, jugador 977 → 912 y comerciante 8.866 → 8.931. El jugador
confirma que funciona bien. Venta, rechazo y mochila aún no tienen una prueba
específica en ese log.

Tras oírla, el jugador solicita retirar los saldos automáticos y «buy one / sell
one» de las filas. También pide descripción primero con D: `Descriptions` busca
el párrafo del FCS entre las líneas nativas del tooltip, lo antepone una sola vez
y conserva el resto en orden. No mueve a ciegas la última línea ni todo el panel
de estadísticas. La lectura compartida aplica a comercio, inventario y suelo.
El jugador confirmó estos ajustes con «Ahora sí funciona bien». La compilación
Release x64 terminó sin errores y se verificó por SHA-256 que la DLL y la
traducción instaladas coinciden con los archivos de desarrollo.

El log escribe cada sección, objeto, cantidad, casilla y precio. Cada transacción
registra `Trade: native result`, cantidad de origen antes/después y ambos saldos.
Solo se anuncia compra/venta confirmada si el juego devuelve OK, desaparece una
unidad del origen y el cambio de dinero tiene el sentido correcto y conserva
la suma de ambos saldos. Si eso no cuadra, se anuncia que no se pudo confirmar.
No se vuelve a intentar automáticamente una operación dudosa.

Los errores nativos se traducen: distancia, espacio, dinero propio o de la tienda,
equipo incompatible, cerraduras, robo, contrabando, uniformes y contenedores llenos.
Los cuadros nativos de confirmación conservan la prioridad del cursor de menús.
Si completan una operación posteriormente, se detecta el cambio de saldos y se
relee la lista cuando devuelven el teclado.

Recorrido de comprobación (apertura, compras y lectura ya confirmadas;
los demás casos conservan su comprobación específica pendiente):

1. Hablar con Barman y elegir comerciar. Escuchar nombre; Mayús+T da los saldos.
2. Recorrer mercancía y leer con D un alimento barato. Comprar una unidad.
3. Cambiar a vender, localizar el alimento y venderlo. Comparar saldos y
   cantidad; el precio de recompra puede diferir del valor ordinario de venta.
4. Intentar una compra que supere el dinero disponible: debe anunciar rechazo
   sin cambiar saldos ni stock. Probar después falta de espacio y mochila.
5. Mantener Intro: una operación por pulsación. Cambiar de aplicación: ninguna
   tecla debe comerciar con Kenshi en segundo plano.
6. Retroceso debe cerrar el comercio, devolver los atajos del HUD y restaurar
   la pausa. Reabrir la conversación y comerciar de nuevo.

Compilar no confirma el comportamiento del GUI ni de sus transacciones; esos
resultados se marcarán verificados solo después de la prueba del jugador.
