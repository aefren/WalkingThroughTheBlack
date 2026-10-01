# Estados nativos aprovechables del SDK de Kenshi

Investigación del 1 de octubre de 2026. Este documento reúne consultas del SDK
que pueden servir para accesibilidad futura. Una firma y su nombre prueban que la
entrada está declarada; no prueban por sí solos su semántica exacta, frecuencia de
actualización ni seguridad en todos los estados del juego. Antes de anunciar un
resultado nuevo hay que contrastarlo con el ejecutable Steam 1.0.65 y con un log
dentro de Kenshi.

## Protección de navegación ante puertas cerradas con llave

La orden compartida de `Navigation` aplica dos barreras a personajes, objetos y
puntos interiores. Antes del despacho enumera la selección viva. Si al menos un
destinatario no está ya dentro del edificio y todas sus puertas son resolubles,
no están rotas, están en `DOORSTATE_CLOSED`, tienen cerradura y `isLocked()` es
verdadero, no llama a `newPlayerTaskSelectedCharacters` y anuncia el personaje,
el destino y el edificio. Cualquier entrada abierta, abriéndose, cerrándose,
rota, sin cerradura, desbloqueada o no resoluble impide afirmar que todas están
bloqueadas y conserva la orden nativa.

La segunda barrera guarda el handle de cada destinatario de una orden accesible
`MOVE_CUS_ORDERED`. Un hook sobre el alias no virtual
`CharBody::_NV_setCurrentAction(Tasker*)` comprueba la tarea antes de que la
implementación llame a `Tasker::startAction`. Rechaza `PICK_LOCK`,
`PICK_LOCK_CURSOR`, `BASH_DOOR`, `BASH_DOOR_PLAYER_ORDER`, `BASH_DOOR_HERE` y
`CUT_LOCK` solo cuando el sujeto o subobjetivo resuelve un `DoorStuff`. En el
siguiente HUD se reproduce por personaje la secuencia nativa de parada observada
en Steam 1.0.65: `CharMovement::halt`, `OrdersReceiver::clearOrders` y
`CharBody::endAction`, seguida del anuncio. La identidad se copia; no se conserva
ningún `Tasker*`, `Character*` ni `DoorStuff*` entre fotogramas.

`Character::addOrder` retira primero la protección ante cualquier orden distinta
de `MOVE_CUS_ORDERED`, por lo que una acción explícita de ganzuar o derribar sigue
disponible. También se retira cuando ya no existe la orden o meta de movimiento,
al sustituir la navegación accesible, cancelar, cargar partida o volver al título.
El jugador confirma el 1 de octubre que la protección funciona y autoriza el
commit. La confirmación es general y no indica qué barrera actuó ni desglosa una
puerta inicialmente cerrada, otra que se cierre durante el trayecto, selección
múltiple o forzado explícito. El orden nativo de callbacks tampoco queda aislado
por esa confirmación y el hash de la DLL instalada no se comprobó en esta sesión.

## Focus y objetos del cursor: ubicación y acceso

Los corchetes y Ctrl+Re/Av Pág comparten ahora el lector nativo que ya usa el
sonar. Después de revalidar el `hand` de la fila, solo si resuelve un `Character`
añaden exterior, azotea, muralla o interior con nombre del edificio. En interiores
y azoteas también añaden `isPublic()` y el resumen de las puertas resolubles.
Marcadores de edificios u otros objetos, objetos corrientes del cursor y escaleras
no reciben ese bloque.

La consulta se ejecuta al seleccionar o repetir la fila, no cuando se crea el
Focus ni durante el barrido inicial del cursor. De este modo un personaje que
cambió de edificio, planta o acceso se anuncia con el estado actual. No se guarda
ningún puntero nativo y un fallo de ubicación conserva el anuncio base. La casilla
`sonar_location_before` decide también en estas rutas si el bloque va antes o
después del nombre, posición, facción y actividad. Focus, posición circular,
item1 y órdenes no cambian.

El jugador confirma el 1 de octubre que ambas navegaciones funcionan bien y
autoriza el commit. La confirmación general no desglosa exterior, interior,
azotea, muralla, acceso, puertas, repetición, orden de frase ni objetivos no
personajes por separado.

## Z dos veces: ubicación del personaje seleccionado

Una pulsación de Z conserva el informe del cursor del explorador: asentamiento,
bioma y región. Dos pulsaciones dentro del intervalo compartido
`sonar_double_tap_ms` interrumpen ese primer informe con una lectura viva del
personaje seleccionado: nombre, exterior, interior con edificio, azotea o muralla,
y asentamiento.

La ubicación física reutiliza exactamente el lector de Re/Av Pág y su prioridad
azotea, muralla, interior y exterior. En esta consulta breve no añade acceso
público ni puertas. Ningún puntero o handle se conserva después de la pulsación.

El asentamiento no usa los 300 metros propuestos ni el
`explorer_town_borders_percent` del cursor. Se consulta
`TownList::getNearestWithinItsRadius` en la posición actual del personaje y se
confirma con `TownBase::withinBordersRange(posición, 1.0)`. Por tanto se usa el
100 % del radio propio del asentamiento. El log observado para Pila había devuelto
radio 2.500 unidades, 250 metros; el cursor se encontraba a 148 metros, pero Z
simple lo excluyó porque su ajuste de exploración estaba en 25 %. Z doble debe
incluir ese mismo punto dentro del radio nativo completo.

Cada consulta registra personaje y handle, coordenadas, disponibilidad de la
lista de asentamientos, nombre, radio, distancia y `inside_native_radius`. Otro
toque no modificador cancela el primer Z; los modificadores solos no lo hacen.
La pérdida del mundo y la reconstrucción del HUD también limpian el detector. La
frontera simulada comprueba el detector, pero el radio y los estados nativos quedan
pendientes de validación dentro de Kenshi.

## Re/Av Pág: ubicación y acceso

Después de que Re/Av Pág revalide la fila viva, el mod resuelve el personaje solo
durante esa pulsación y añade su ubicación al anuncio. La prioridad es azotea,
muralla, interior y exterior. Muralla usa `isOnAWall()` y el edificio bajo los pies;
azotea usa `isOnARoof()` y el edificio resuelto; interior usa `isIndoors()`. Un
handle nulo acredita exterior en las muestras observadas. Un handle no nulo que
no resuelva edificio se presenta como interior desconocido, no como exterior.

La línea registra el handle devuelto por `isIndoors()`, si es nulo, válido y
resoluble; `isOnARoof()`, `isOnAWall()`, `isIndoorsRagdoll()` y
`isStandingOnBuilding()`; hora total y hora del día. Si el interior resuelve un
edificio, añade handle, nombre, asentamiento, dueño, designación,
`isPublic()`, `publicDaytime`, `isAShop()`, `hasInterior()`,
`hasAnOpenDoor()`, `hasDoorLock()`, daño y cantidad de puertas. Cada puerta
resoluble genera además `Sonar indoors door:` con estado, apertura, cerradura,
bloqueo y daño. Los handles no se conservan en la lista del sonar y un fallo de
la sonda no impide el anuncio solicitado.

Los logs de Pila contrastan mediodía y 00:24. Trono de Comisaría y bares siguen
públicos y abiertos; Tienda General cambia a `isPublic=false`, `isAShop=false` y
puerta cerrada con llave; barracones y almacén son privados aun con puerta abierta;
una vivienda es privada y está cerrada con llave. Por ello el anuncio usa
`isPublic()` como acceso actual y evalúa cada `DoorStuff` por separado. Conserva
`publicDaytime`, `isAShop()` y la designación en el log, sin convertirlos en una
segunda interpretación del acceso.

La casilla `sonar_location_before` de Ctrl+, Sonar decide si el bloque se coloca
antes o después de la fila existente. Está desmarcada por defecto, se persiste en
el CFG y se aplica al guardar. Si una puerta no se resuelve, no generaliza el
estado del conjunto. Un fallo de consulta conserva el anuncio normal.

## Interior, exterior y edificios

Sí existe una consulta nativa para interiores. `Character::isIndoors()` devuelve
`const hand&`, no `bool`. El resultado puede identificar el edificio, por lo que
es más útil que un simple interior/exterior: tras comprobar el handle y resolverlo
en el mismo fotograma podría anunciarse «Dentro de X». La declaración está en
`kenshi/Character.h`, RVA documentada 0x5CD8A0. `RootObject` ofrece la versión
virtual general y mantiene un miembro `isInsideBuilding`, pero conviene usar el
accesor y no leer el miembro directamente.

Consultas relacionadas:

| Consulta | Dato aparente | Estado en el mod |
| --- | --- | --- |
| `isIndoors()` | Handle del edificio interior | Anuncio y log en Re/Av Pág |
| `isStandingOnBuilding()` | Handle de la construcción bajo el personaje | Muralla/azotea y log en Re/Av Pág |
| `isOnARoof()` | Personaje sobre azotea | Anuncio y log en Re/Av Pág |
| `isOnAWall()` | Personaje sobre muralla | Anuncio y log en Re/Av Pág |
| `isIndoorsRagdoll()` | Ragdoll situado en interior | Sonda de log en Re/Av Pág |
| `UtilityT::isIndoors_forWaypoint()` | Edificio que contiene un punto | Ya usada por Navegación para destinos |

No apareció una función pública llamada `isOutdoors()`. La hipótesis natural es
tratar un handle interior nulo como exterior, pero debe comprobarse en suelo,
azotea, muralla, puerta y cambio de planta antes de convertirlo en anuncio.
Tampoco apareció un `isSwimming()` público en los encabezados revisados.

Para el ataque nocturno son especialmente relevantes `Building::isPublic()` y
el miembro `publicDaytime`. El edificio también expone `isAShop()`, `hasInterior()`,
`hasAnOpenDoor()` y `hasDoorLock()`. La proximidad de esos nombres no demuestra
que `publicDaytime` sea la regla que provocó el allanamiento ni que `isPublic()`
ya incorpore la hora. La investigación correcta es registrar, al entrar y al
cambiar el panel de crimen: hora, handle de `isIndoors()`, identidad del edificio,
`isPublic()`, `publicDaytime`, tienda y estado de puertas; después inspeccionar la
implementación nativa de `isPublic()` y del productor de Allanamiento.

## Personajes

### Combate, movimiento y control

| Consulta | Posible utilidad accesible | Uso actual |
| --- | --- | --- |
| `isInCombatMode(melee, ranged)` | Combate general o por modalidad | Alt+3, radares, Watcher, sigilo y descripción |
| `isInRangedCombatMode()` | Separar combatientes a distancia | No usada directamente |
| `isLiterallyUnderMeleeAttackRightNowForSure()` | Ataque cuerpo a cuerpo inmediato | No usada |
| `isFleeing()` | Personajes huyendo | No usada |
| `isStealthMode()` / `isStealthModeOrCrawling()` | Postura de sigilo o arrastre | El mod usa otras capturas de sigilo; estos accesores no |
| `isBeingCarried()` | Unidad cargada por otra | Usada en acciones propias |
| `isKidnapped()` | Secuestro | No usada |
| `isChainedMode()` | Encadenamiento | No usada |
| `isPrisonerFreeToGo()` | Prisionero liberable | No usada |
| `canTakePlayerOrdersAtThisTime()` | Disponibilidad real de órdenes | No usada |

`isInCombatMode(true, true)` ya demostró ser una buena fuente para Alt+3. Para
crear filtros más estrechos conviene comparar sus combinaciones `(true, false)` y
`(false, true)` con `isInRangedCombatMode()`; el nombre de los parámetros no basta
para asumir que las categorías sean mutuamente excluyentes.

### Identidad social y relación

`isATrader()` y `isLawEnforcement()` permitirían identificar comerciantes y
agentes de la ley sin depender del nombre visible. También están `isUnique()`,
`canSpeakNormally()`, `isPlayerCharacter()`, `isEnemy(who, disguises)` e
`isAlly(who, disguises)`. El sonar ya usa la plantilla real y la enemistad nativa,
pero no emplea directamente comerciante o agente de la ley. Son candidatos
claros para categorías futuras; primero hay que comprobar animales, esclavos,
disfraces y personajes temporales.

### Salud y necesidades

`MedicalSystem` ofrece estados de alto valor: `isProbablyDying()`, `isCrippled()`,
`isInBloodlossTrauma()`, `isReallyHungry()`, `isHungerKO()`, `isFed()`,
`isFullyRested()`, `canGetUpWakeUp()`, `hasFreshlySeveredALimb()`,
`hasAnArmToFightWith()`, `isRightArmOk()`, `isLeftArmOk()` y `hasRobotics()`.
El mod ya aprovecha muerte, inconsciencia, moribundo, trauma de sangre, hambre y
algunos estados de extremidades. El resto podría explicar por qué una unidad no
se levanta, no puede combatir o ha terminado de descansar.

`isLiterallyUnconciousNotPretending()` merece una prueba específica: su nombre
sugiere que distingue inconsciencia real de fingir, pero la firma no permite
deducir cuándo Kenshi usa la simulación ni si debe sustituir a `isUnconcious()`.

## Edificios, máquinas y asentamientos

Los edificios exponen `isPublic()`, `isAShop()`, `isForSale()`, `hasInterior()`,
`isPowerOn()`, `isDamaged()`, `isDestroyed()`, `isBroken()`, `isSign()`,
`isDoor()`, `isFurniture()`, `getIsOutsideFurniture()`, `hasAnOpenDoor()`,
`hasDoorLock()` y `allowAnimals()`. Parte de la clasificación del sonar ya usa
tienda, cartel, puerta y propiedades físicas; los estados de acceso, venta,
energía y daño no forman todavía filtros ni avisos generales.

`UseableStuff` y `ProductionBuilding` añaden `isAnyInputsEmpty()`,
`isProductionFull()`, `isProductionEmpty()`, `dontNeedWorkRightNow()` y
`needPowerRightNow()`. Permiten explicar «faltan materiales», «salida llena»,
«sin trabajo» o «necesita energía» con decisiones nativas. Deben consultarse en
el objeto revalidado y después de la actualización nativa de la máquina.

Los asentamientos ofrecen `isDiscovered()`, `isRecentlyDiscovered()`,
`isExplored()`, `isOccupied()`, `hasGates()`, `hasSparePower()` e
`isBatteryMode()`. La lista de asentamientos ya se apoya en el descubrimiento
del mapa; ocupación, puertas y energía aún no se presentan como estados propios.

## Inventario y legalidad

`Inventory::hasStolenItems()` y `Item::isStolen(includeUnknown)` pueden advertir
que se transporta propiedad robada. `TownBase::isIllegal(item)` permite preguntar
si un objeto concreto es ilegal en un asentamiento. También existen
`hasWeaponEquipped()`, `hasAmmoFor(crossbow)`, comprobaciones de espacio y
compatibilidad de equipo. Estas consultas dependen del inventario, objeto, pueblo
o arma adecuados; no deben convertirse en un único estado global sin conservar
ese contexto.

## Criterio para futuras implementaciones

1. Preferir métodos públicos sobre miembros como `publicDaytime` o
   `isInsideBuilding`; los miembros sirven como pista para investigar.
2. Revalidar `hand` y propietario en cada consulta. No conservar punteros de
   `Character`, `Building`, `Town` o `Item` entre fotogramas.
3. Ejecutar la lectura después del productor nativo correspondiente y en el hilo
   de UI cuando vaya a producir voz o modificar MyGUI.
4. Registrar primero el valor nativo y las identidades implicadas. Una transición
   estable resulta mejor anuncio que repetir un `true` cada fotograma.
5. Contrastar nombres de SDK con el ejecutable y una situación real. Las RVA del
   encabezado son históricas y no deben trasladarse al binario instalado sin
   resolver la versión.
6. Distinguir «declarado», «observado en log», «probado con frontera simulada» y
   «confirmado por el jugador» en documentación y commits.

Prioridad sugerida para una siguiente sesión: interior/exterior con nombre del
edificio; relación entre `isPublic()`, `publicDaytime`, hora y Allanamiento;
comerciantes/agentes de la ley; después máquinas sin insumos, sin energía o con
salida llena. Esta lista es una ruta de investigación, no una implementación ni
una confirmación de la semántica nativa.
