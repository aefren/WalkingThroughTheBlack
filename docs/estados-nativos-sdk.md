# Estados nativos aprovechables del SDK de Kenshi

Investigación del 1 de octubre de 2026. Este documento reúne consultas del SDK
que pueden servir para accesibilidad futura. Una firma y su nombre prueban que la
entrada está declarada; no prueban por sí solos su semántica exacta, frecuencia de
actualización ni seguridad en todos los estados del juego. Antes de anunciar un
resultado nuevo hay que contrastarlo con el ejecutable Steam 1.0.65 y con un log
dentro de Kenshi.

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
| `isIndoors()` | Handle del edificio interior | No usada para personajes |
| `isStandingOnBuilding()` | Handle de la construcción bajo el personaje | No usada |
| `isOnARoof()` | Personaje sobre azotea | No usada |
| `isOnAWall()` | Personaje sobre muralla | No usada |
| `isIndoorsRagdoll()` | Ragdoll situado en interior | No usada |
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
