# Detección de escaleras — investigación del 7 sep 2026

Resultado: hay una vía por identidad de piezas del edificio que merece probarse
antes que intentar reconocer escalones con rayos. No se ha implementado ni instalado
un detector. Lo comprobado aquí es la existencia de datos, cabeceras y archivos;
faltan las mediciones en el edificio concreto del jugador.

## Evidencia local

Las rutas de SDK siguientes son relativas a
`deps/KenshiLib_Examples_deps/KenshiLib/Include/`. Los archivos del juego se han leído
sin modificarlos, desde `C:\Program Files (x86)\Steam\steamapps\common\Kenshi`.

| Fuente | Dato comprobado | Alcance |
|---|---|---|
| `kenshi/Building/Building.h:191` | `isAWallRamp()` | Consulta explícita para rampas de muralla; no equivale a una consulta universal de escaleras. |
| `kenshi/Building/Building.h:419` | `Building::physical` | Colección física del edificio, si está cargada. |
| `kenshi/PhysicsCollection.h:190` | `PhysicsCollection::staticEnts` | Piezas gráficas con identidad propia dentro de la colección. |
| `kenshi/PhysicsCollection.h:34` | `PhysicalEntity::ent`, `parent`, `floorNumber`, `partData`, `instanced` | Entidad Ogre, jerarquía, piso asignado y datos de la pieza. |
| `kenshi/GameData.h:92` | `stringID` | Identidad técnica, independiente del nombre traducido del edificio. |
| `kenshi/GameData.h:168` | `filesdata` | Rutas de archivos asociadas a los datos. |
| `ogre/OgreMovableObject.h:396` y `:410` | `getLocalAabb()` y `getWorldAabb()` | Volumen local y mundial de la pieza; disponibilidad declarada, no enlace ni exactitud comprobados dentro del plugin. |
| `kenshi/NavMesh.h:94` y siguientes | Consultas de caras, límites, conexiones y rutas | Geometría navegable, sin una clasificación explícita de escalera en lo revisado. |

En `data/buildings/StormBuildings/` hay modelos separados como:

- `Storm_House_01_InteriorStairs.mesh`.
- `Storm_House_02_InteriorStairs.mesh`.
- `Storm_House_03_Interior[Stairs].mesh`.
- `Storm_House_04_InteriorStairs.mesh`.
- `Storm_House_09_Interior_Staircase01.mesh`.

Hay más familias: `data/buildings/techtowers/bravo-stairs.mesh` y
`data/newland/Assets/Buildings/AshDome_SpiralStairs_00.mesh`, por ejemplo.
Una búsqueda por fragmentos da candidatos, no una clasificación fiable:
`Upstairs` también contiene `stairs` y puede nombrar una cubierta entera.

La lectura de cadenas de `data/gamedata.base` encuentra los modelos de Storm House
01 y 02 bajo la clave `phs or mesh`. Esto confirma referencias desde los datos del
juego, pero no sustituye a parsear registros ni permite asignar un ID a una pieza por
la proximidad de cadenas. No se han deducido IDs de esa forma.

El archivo `data/buildings/StormBuildings/Storm_House_02_InteriorStairs_COL.xml`
contiene un actor llamado `Storm_House_02_InteriorStairs_COL` y una forma llamada
`Storm_House_02_Exterior_COL_INT-Staircase`. La forma es `NxBoxShapeDesc`, con
transformaciones `globalPose` y `localPose`: este ejemplo representa la colisión con
una caja, no con un conjunto de peldaños. Por ello contar saltos de altura en una
traza no es una estrategia general para identificar escaleras.

No se ha establecido qué modelo usa el Bar de las capturas. El nombre hablado
«Bar» no identifica por sí mismo su arquitectura.

## Ruta propuesta

1. Localizar el edificio del cursor y los edificios candidatos cercanos.
2. Leer sus piezas cargadas mediante `physical->staticEnts`. Enumerar el edificio
   antes de descartarlo por `Building::getFloor()`: el propietario puede estar en
   planta baja y contener piezas de otras plantas.
3. Identificar las piezas por `partData->stringID` y rutas de modelo verificadas.
   Mantener una lista explícita configurable. No usar el nombre traducido «Bar» ni
   aceptar cualquier ruta que contenga `stairs`.
4. Obtener el volumen de la pieza en el mundo. Verificar transformaciones,
   escalas y origen flotante. El pivote de una pieza puede coincidir con el del
   edificio; ni ese pivote ni el centro del volumen son necesariamente un acceso.
5. Para Fin, contar la escalera una vez en el sector correspondiente. Para «Cerca»,
   describir su proximidad al volumen o al acceso verificado. No llamarla foco solo
   porque su caja envolvente contenga al cursor: una caja incluye espacio vacío.
6. Para «sube/baja», medir los dos accesos y sus pisos. `floorNumber` es un dato
   de la pieza, no una prueba de que conecte exactamente ese piso con el siguiente.
   La escalera debe poder anunciarse desde ambos extremos cuando corresponda.

Ejemplos de frases, condicionadas a lo que se haya comprobado:

- «Escalera, a la derecha». Identidad y posición.
- «Escalera arriba, dos metros». Acceso inferior verificado.
- «Escalera abajo, un metro». Acceso superior verificado.
- Fin: «Primer plano: izquierda, una escalera y dos personas».

Intro seguirá ordenando ir al punto del cursor. Detectar la escalera no autoriza a
sustituir ese destino ni a mover al jugador automáticamente.

## Qué medir antes de anunciarlo

Primero, un diagnóstico sin voz adicional al abrir el explorador en el bar:

- Identidad del edificio, sus pisos y estado de carga de `physical`.
- Por pieza: ID, nombre, rutas de archivo, `floorNumber`, `instanced`, visibilidad,
  tipo Ogre, volumen local/mundial y relación con el origen flotante.
- Correspondencia entre las piezas candidatas y las dos escaleras de las capturas.
- Si la pieza desaparece al cambiar de piso o conserva su identidad con otra
  visibilidad; repetir desde arriba y desde abajo, con el edificio rotado.
- Si el volumen contiene exclusivamente la escalera o también otra geometría.

Volcar una tanda, no una escritura por pieza: la demora de Fin ya probó el coste de
ese patrón. Recorrer en el hilo de UI y no conservar punteros prestados entre
fotogramas. Guardar copias y el `hand` del edificio; comprobar la pieza de nuevo tras
carga, destrucción o cambio de interior. No escribir en los contenedores del juego.

Los interiores no cargados pueden exigir leer referencias de piezas desde los
datos del edificio. No deben cargarse ni hacerse visibles artificialmente para que
el detector funcione. La cobertura inicial puede limitarse al interior disponible.

## Alternativas y límites

- **Rampas de muralla:** partir de `isAWallRamp()`; verificar en juego su respuesta.
  Anunciar «rampa» salvo que la identidad del modelo confirme una escalera. El log
  actual ya contiene `Defensive Wall Ramp IV` entre los descartados por piso.
- **Rayo físico:** `physHit` devuelve también `shape`, pero `NxShape` está solamente
  declarado en las cabeceras revisadas. Los nombres del XML podrían permitir un
  reconocimiento más preciso si sobreviven en memoria, pero no se ha verificado ni
  existe aquí una vía ya comprobada para leerlos. No inventar offsets de PhysX.
- **Navegación:** sirve como comprobación posterior de conexiones y accesos, no como
  identidad de escalera. Una pendiente navegable también puede ser una rampa. La
  experiencia previa con `pathExists` impide usar un «no» sin medir como veto.
- **Detección geométrica:** reserva para modelos desconocidos. La caja de colisión
  del ejemplo demuestra que no se puede exigir una forma de peldaños. Un ascenso
  geométrico no debe anunciarse como escalera sin otra evidencia.
- **Enlace Ogre:** las firmas del SDK no prueban que la biblioteca de importación
  resuelva todos los métodos. Comprobarlo con el toolset v100 antes de elegir la
  obtención de volúmenes; no darlo por resuelto solo porque existe la cabecera.

La investigación se apoya en la copia local del SDK y los recursos instalados.
La consulta web no aportó documentación adicional utilizable.
