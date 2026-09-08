# Identificación de puertas — investigación del 7 sep 2026

Resultado: hay soporte semántico directo en KenshiLib. La puerta es un objeto
`DoorStuff`, derivado de `Building`, con consultas de estado y posiciones de acceso.
La vía es más directa que reconocer las piezas de una escalera. Esta investigación
no modifica ni instala el plugin; las consultas nuevas aún requieren medición en partida.

## Evidencia comprobada

Las rutas del SDK son relativas a
`deps/KenshiLib_Examples_deps/KenshiLib/Include/`.

| Fuente | Dato disponible | Uso propuesto |
|---|---|---|
| `kenshi/Building/Building.h:315` | `isDoor()` | Identificar una puerta sin depender de su nombre ni del idioma. |
| `kenshi/Building/Building.h:311` | `doorStuff()` | Obtener la interfaz de la puerta; comprobar resultado nulo. |
| `kenshi/Building/Building.h:310` | `doors`, colección de `Building*` | Investigar las puertas de cada edificio cargado, además de los resultados directos del barrido. |
| `kenshi/Building/Building.h:318` | `getDoor()` | Acceso adicional a una puerta; no asumir que enumera todas las entradas del edificio. |
| `kenshi/Building/DoorStuff.h:123` | `doorParentBuilding()` | Relacionar puerta y edificio sin confundir sus identidades. |
| `kenshi/Building/DoorStuff.h:102` | `getDoorState()` | Estados declarados: cerrada, abierta, abriéndose y cerrándose. |
| `kenshi/Building/DoorStuff.h:97` | `isLocked()` | Consultar el cierre con llave. Tener cerradura no equivale a estar cerrada con llave. |
| `kenshi/Building/DoorStuff.h:91` | `isBroken()` | Distinguir una puerta rota de una puerta simplemente abierta. |
| `kenshi/Building/DoorStuff.h:109` | `getDoorPosition()` | Posición específica de la puerta, candidata para localizar el acceso. |
| `kenshi/Building/DoorStuff.h:110` y `:112` | `getDoorPosOutside()` y `getDoorPosInside()` | Puntos de ambos lados del acceso. Hay que medir sus coordenadas y relación con el umbral. |
| `kenshi/Building/DoorStuff.h:45` | `isGate()` | La propia puerta también declara la relación con un portón. |
| `kenshi/Building/GatewayBuilding.h` | Clase `GatewayBuilding` | El portón y sus hojas requieren comprobar jerarquía y evitar duplicados. |

Además de leer las cabeceras, se ha inspeccionado `KenshiLib.lib` con
`dumpbin /linkermember:1`. Contiene símbolos importables para `isDoor`, `doorStuff`,
`doorParentBuilding`, `getDoorState`, `isLocked`, `isBroken`, `getDoorPosition`,
`getDoorPosInside` y `getDoorPosOutside`. Esto confirma que no son solo declaraciones
sin símbolo de enlace; no demuestra todavía su comportamiento durante una partida.

No se necesita buscar la palabra «door» en nombres de modelos, leer campos crudos
de `DoorLock` ni deducir la apertura de una imagen. `UseableStuff` también declara
`hasDoorLock()`: una cerradura, por sí sola, no identifica una puerta.

## Qué hace ya el mod

- `World.cpp`, `IsInteractableBuilding`: acepta `isDoor()` después de los filtros
  de carteles, existencia física y exclusiones configuradas.
- `Sonar.cpp`, construcción de órdenes: ofrece abrir y cerrar si `isDoor()`;
  ofrece las órdenes de cerradura si `hasDoorLock()`. No consulta el estado actual
  para retirar acciones contradictorias. Es una mejora posible posterior; conocer
  el estado no acredita permisos, propiedad ni capacidad para ejecutar una orden.
- `Explorer.cpp`, `DescribeFocus`: devuelve exclusivamente `getName()`. No añade
  tipo de puerta ni estado.
- `Explorer.cpp`, `Collect` y `CountViewObjects`: trata las puertas como edificios
  del barrido; Fin las cuenta dentro de «objetos». No recorre `Building::doors`.
- `Navigation.cpp`, `OrderToTarget`: ya usa `getPositionForWaypoint(origin)` para
  acercarse a objetivos. No hay que sustituir ese contrato por el centro gráfico.

Buscar «door» o «gate» en el log actual devuelve, entre otras líneas, descartes por
piso de `Defensive Gate IV`. Eso no demuestra que se haya identificado su hoja ni
el acceso del bar. El nombre del edificio no sirve para validar el detector.

## Integración recomendada

1. Crear una lectura común en `World` para sonar y explorador: identidad de puerta,
   edificio propietario, piso, posición y estado. Resolver mediante las consultas
   tipadas del juego, sin conversiones forzadas basadas en el nombre.
2. Recoger puertas directas y las de edificios cargados cercanos. Recorrer las hijas
   antes de descartar al propietario por su piso o por la proyección de su centro:
   el centro del edificio puede quedar fuera aunque una entrada esté dentro.
   Aplicar radio, piso y sector a cada acceso; deduplicar por identidad de puerta.
   No agrupar todas las puertas de un edificio como una sola entrada.
3. En el foco físico, decir el tipo y el estado comprobado. Una puerta abierta puede
   apartar su hoja del hueco y el rayo puede atravesar el acceso sin tocarla: por eso
   hace falta también localizar el umbral para describir puertas cercanas. Una
   detección por proximidad se anuncia como cercana, nunca como impacto del cursor.
4. En Fin, contar «puertas» aparte de «objetos», dentro de los mismos seis sectores.
   La puerta pasa a su categoría; no se cuenta otra vez como objeto. Para portones
   con varias hojas, medir primero qué entidades representan un único paso.
5. Mantener Intro como orden al punto del terreno en el explorador. Describir una
   puerta no autoriza a abrirla ni cambia el destino de esa tecla.

Ejemplos de voz, traducibles y sin repetir detalles:

- Foco: «Puerta abierta»; «Puerta cerrada»; «Puerta cerrada con llave»; «Puerta rota».
- Cercanía: «Puerta abierta, izquierda, 2 metros».
- Fin: «Fondo izquierda: 1 puerta, 2 personas, 3 objetos».

Los estados de transición pueden decir «abriéndose» y «cerrándose» al consultar el
foco; no requieren anuncios automáticos. Si falla la lectura, conservar «puerta»
sin inventar el estado. No llamar «salida» a cualquier puerta: puede conducir a
otra estancia. Tampoco afirmar «paso libre» porque esté abierta; puede haber otros
obstáculos o restricciones.

## Medición necesaria antes de implementarlo como descripción fiable

Un diagnóstico breve, sin voz adicional y agrupado en el log, debe registrar:

- `hand`, nombre e ID del FCS de cada candidato, `isDoor()`, presencia de
  `doorStuff()` y `getDoor()`, propietario, puertas hijas y relación con portón.
- Piso de la puerta y del propietario; visibilidad, estado, cerradura y rotura.
- Posición del objeto, de la puerta y de ambos accesos; comparación con el rayo y
  el cursor. Comprobar coordenadas absolutas frente al origen flotante de Ogre.
- La misma entrada cerrada y abierta, desde dentro y desde fuera; repetir con
  otro piso seleccionado y con un portón, verificando que no se duplica.

Las posiciones específicas son mejores candidatas que la hoja móvil, pero su
estabilidad no está medida. No usar `getActorClosedPosition()` como posición mundial
sin comprobarlo: su nombre no resuelve el sistema de coordenadas.

El estado visual tampoco debe deducirse solo de `isVisible`: es frustum, no
oclusión. Conservar la separación entre foco físico, cercanía y resumen de pantalla.
La colección `doors` se lee sin modificarla y no se retienen punteros entre
fotogramas; las instantáneas conservan identificadores y copias de datos. El estado
se vuelve a consultar al describir, porque una puerta puede cambiar sin mover el cursor.
