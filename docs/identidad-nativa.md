# Identidad nativa de categorías y acciones

14 sep 2026. Implementación solicitada por el jugador para eliminar la dependencia
del idioma del juego. El jugador confirma que los recursos y demás elementos
funcionan bien y autoriza el commit.

## Problema observado

El log de las 00:20:26 sitúa Recurso de Cobre a 9 metros y solo ofrece Go to y Use.
Resources queda vacío. `World::IsResource` comparaba el nombre vivo con `resource`.
La explicación histórica de que no existía otro indicador era incorrecta.

## Comportamiento implementado

- Recursos: `Building::getSpecialFunction`, BF_MINE o BF_MINE_NATURAL. Compartido
  por categorías del sonar y explorador; ningún nombre concede identidad minera.
- Inventarios: `Loot::CanOpenBuilding` exige un edificio válido, físico y con
  `getInventory()` existente, también vacío. No exige nombre, categoría del sonar
  ni mineral producido. Incluye almacenes y demás edificios con inventario nativo.
  `RequestBuilding` utiliza la pareja nativa TW_LOOTING y la lectura accesible
  existente; no emite una orden de IA ni interrumpe el trabajo al consultar.
- Use: lee `getDefaultTask()` y vuelve a comprobarlo al confirmar. Si desaparece
  la capacidad o cambia la tarea, rechaza sin enviar la orden antigua. NULL_TASK
  y la acción de caminar no añaden Use; LOOT_TARGET se representa mediante
  Open inventory, para no abrir una ventana sin su navegación accesible.
- Edificios: almacenamiento, mostradores, torretas, camas, sillas, tronos,
  jaulas, entrenamiento, luces y mesas tienen categoría por BuildingFunction.
  Puertas, portones y rampas conservan sus capacidades nativas prioritarias.
- Decoración y excepciones: los valores predeterminados usan IDs FCS de registros
  BUILDING verificados en gamedata.base, rebirth.mod y Newwworld.mod. Se mantienen
  las piezas conocidas en sus categorías, incluidos barriles, cesta, campfire,
  outhouse y casas. Marcadores invisibles conocidos se excluyen por ID.
- Configuración: las asignaciones explícitas del jugador conservan prioridad y
  todavía admiten nombres opcionales, además de IDs. No se necesitan para el
  reconocimiento nativo. Vaciar una lista quita sus asignaciones; no desactiva
  las capacidades nativas. `sonar_resource_names` deja de utilizarse.

Los nombres siguen sirviendo para leer al jugador el nombre real de cada cosa.
Las claves existentes `resource.*` se conservan para compatibilidad de traducciones;
los mensajes ingleses/españoles ahora hablan de edificio u objetivo.

## Auditoría de personas, enemigos y objetos

`ReadSquad` consulta el registro real del jugador, incluidos animales. `CharacterCategory`
prioriza pertenencia a ese registro y después `PlayerInterface::isEnemy`, nunca
nombres de personas o facciones. Neutrales y los radares comparten esa decisión.
Muerte, inconsciencia, caída, transporte y diálogo se consultan al personaje nativo;
las acciones usan TaskType. No se sustituyen esas decisiones correctas por listas.

`CanonicalType` agrupa los tipos internos de personaje. Objetos sueltos conservan
ITEM, WEAPON, CROSSBOW, ARMOUR y CONTAINER para consulta y PICKUP. Cambiar el nombre
de un objeto no lo convierte en edificio, persona ni enemigo. Las secciones de
inventario usan claves internas (`main`, `out`, etc.), no sus captions traducidos.

## Contrato nativo contrastado en Steam 1.0.65

Exportaciones resueltas mediante KenshiLib.dll y RE_Kenshi/RVAs/Steam_1.0.65.br,
con inspección del ejecutable instalado de RE_Kenshi. Se llama al SDK; estos RVA
son evidencia de investigación, no direcciones añadidas al mod.

- `getSpecialFunction`, RVA 0xF6AF0: devuelve specialFunction. Si es BF_MINE (1)
  y `hasFaction` es falso, devuelve BF_MINE_NATURAL (27). Se admiten ambos para
  que una pertenencia a facción no haga perder la identidad minera.
- Cobre: registro 42249-gamedata.base y funcionalidad 42251-gamedata.base.
  Hierro: 42248-gamedata.base y funcionalidad 1869-gamedata.base. Las dos
  funcionalidades tienen el campo entero `function = 1`; los IDs no se usan
  como lista cerrada de minerales.
- `ProductionBuilding::getDefaultTask`, 0x546300: 87 con operadores; 152 sin
  operadores. `StorageBuilding`, 0x2AB390: 26 (LOOT_TARGET). `TurretBuilding`,
  0x4401B0: 146. `ResearchBuilding`, 0x2ADDA0: 87. La base Building devuelve
  29 (caminar). UseableStuff consulta estado y capacidades; no se reemplaza
  su resultado por una constante genérica.
- Las tablas virtuales del ejecutable sitúan getSpecialFunction en 0x2F0 y
  getDefaultTask en 0x418; las ocho implementaciones encontradas corresponden
  a Building, UseableStuff, Storage, Production, Research, Turret, Door y Furnace.
- La apertura de parejas de RootObject y la comprobación de inventarios nativos
  reutilizan el contrato documentado en mineria-recogida.md.

El log de acciones incluye handle, ID FCS, función, tarea predeterminada y presencia
de inventario. Esto permite contrastar los datos del objetivo real en la próxima sesión.

## Verificación y límites

1.068 comprobaciones de categorías y menú de acciones pasan con código real extraído
sin cambiar las funciones y una frontera de juego simulada; L10n y Text reales.
Incluyen inglés/español, nombres traducidos/vacíos/engañosos, funciones mineras y
no mineras, IDs de decoración, exclusiones, puertas abiertas, asignaciones,
registro propio frente a hostilidad, cambio de relación, diálogo/caídos, tipos de
objetos y distintas tareas predeterminadas, incluida ausencia de acción, y revalidación de Use al confirmar.

580 comprobaciones de Loot, InventoryAccess, Modal, GameplayInput, Ring, L10n,
KeyValues y Text reales pasan con frontera nativa simulada: edificios con nombres
traducidos/vacíos, cambio de nombre, inventario ausente, lectura vacía, recogida,
fusión/división/última unidad, mochila, robo/espacio, recibos ambiguos, pausa,
cambio de personaje, desaparición, cierre y lectura remota. La recogida conserva
el límite espacial inclusivo de 15 metros predeterminado y restricciones nativas.
La prueba anterior a la ampliación de alcance esperaba cerrar la lista por distancia;
se actualiza a su contrato vigente: rechazar recogida conservando la lista.

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1` con Kenshi cerrado. DLL y español coinciden con el producto
compilado por SHA-256. 140 archivos protegidos, incluidas partidas y preferencias,
conservan sus hashes; el español se verifica como cambio de payload intencionado.
15 claves bilingües y sus parámetros coinciden. DLL:
`9EFADCAA9F974E3ABC2088B9A342BE5B61B3AE907F1D8D2B9F84218D6EACF1E1`.

Estas comprobaciones no ejecutan
la IA completa de Kenshi, el menú nativo completo ni todos los tipos de edificios.
La confirmación del jugador cubre el funcionamiento de recursos y demás elementos;
no detalla por separado cada edificio, acción o situación de carga. El comportamiento
nativo de trabajo, ocupación, robo y restricciones de cada edificio sigue siendo
autoridad del juego; una petición no se anuncia como operación terminada.

Las órdenes de desbloquear o romper grilletes siguen sin estar incorporadas al
menú accesible de personajes. Esta implementación no amplía ese catálogo de órdenes.
