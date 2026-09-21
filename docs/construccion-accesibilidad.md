# Construcción: accesibilidad e investigación

## Muros en el sonar (22 sep 2026, funcionamiento confirmado)

Tras la prueba de colocación, el jugador señala que Inicio/Fin no encuentran
los muros. El log 03:10:25–03:10:38 identifica por rayos del explorador Muro
Corto Improvisado a 8–11 metros. A las 03:11:01–03:11:14 el sonar solo ofrece
dos edificios (mesa y choza), una estructura de navegación (puerta de la choza)
y las demás categorías conocidas, sin piezas de muro. Por tanto la ausencia
del sonar no significa que las piezas hayan desaparecido del mundo.

`SonarCategories::BuildingCategory` reconoce puertas, portones y rampas, pero
omite `isAWall`. Un muro sin asignación explícita cae en el filtro genérico
`World::IsInteractableBuilding`; `sonar_buildings_interactable_only` es verdadero
por defecto y no está personalizado en la configuración instalada. El método
nativo `WallBuilding::getUseableStuff` devuelve NULL (Steam 1.0.65 RVA 0x591c70:
xor eax,eax; ret). `isAWall` devuelve this (0x591cd0). El filtro genérico puede
rechazar así una pared física como «nothing to do with it». Inicio/Fin consultan
sin auditoría individual, por lo que este log no contiene el descarte de cada
pieza ni permite excluir además problemas de enumeración.

La corrección reconoce paredes por `isAWall` en Estructuras de navegación y en
la elegibilidad compartida del mundo. La capacidad queda en `BuildingTraits.h`,
sin nombres traducidos ni identificadores particulares. Las exclusiones explícitas,
carteles y objetos no físicos se evalúan antes en el filtro compartido; los demás
edificios decorativos siguen fuera. Puertas, portones y rampas conservan su ruta.

Pasan nueve comprobaciones compiladas de capacidades con edificio simulado y dos
del orden de precedencia de exclusiones. La prueba no ejecuta la enumeración de
objetos de Kenshi. Release x64 v100 `/W4 /WX` compilada sin errores/avisos e
instalada mediante `tools/dev-install.ps1`. DLL y español coinciden por SHA-256;
272 archivos protegidos conservan sus hashes. DLL:
`2F721BF784D027BAEF92309B1BD90CED81717192BCCCA1EEC7800BF007560CB5`.
El jugador confirma el funcionamiento y autoriza el commit. Log 03:39:07–03:39:17:
Inicio/Fin encuentra cuatro estructuras de navegación; las tres primeras son los
tres Muro Corto Improvisado construidos, individualizados por handle, a 9, 10 y
10 metros. Selección, pulso espacial y voz devuelven éxito. El mismo criterio
encuentra después seis estructuras en Estación de Paso, incluidos dos Muro
Defensivo III Corto. No aparecen excepciones ni fallos de voz/audio asociados.
La sesión no prueba exclusiones personalizadas ni todos los tipos de pared.

## Prueba de muro y Ctrl+Intro (22 sep 2026, funcionamiento confirmado)

El jugador comunica que parece funcionar. Sesión 02:54–03:00 con la DLL corregida:
02:54:52 fija inicio; 02:55:27 acepta tres piezas y los planos pasan de 0 a 3.
A las 02:55:36 se registra solicitud de terminar, entrega al propietario y cadena
sí → no, conservando 3 → 3 planos. Se anuncia el fin del trazado y se navega al
catálogo. A las 02:56:01 se solicita Confirmar, se libera la sesión y se restaura
el teclado; a las 02:56:10 Manko san pasa de Sin objetivo a Construcción.
El juego continúa con actividad normal hasta después de las 03:00, sin nueva
excepción ni fallos de Tolk/audio registrados. El volcado sigue siendo el archivo
vacío de 02:35:07. Esta sesión confirma que Ctrl+Intro ya termina sin el cierre
anterior y conserva las piezas aceptadas.

Detalle pendiente: al continuar tras aceptar el tramo, las alturas leídas suben
de 908,84 a 937,34 y 966,42; desde 02:55:32,953 el rayo deja de acertar terreno.
A las 02:55:34,946 vence la consulta y anuncia posición no disponible. No se
deduce de este log por sí solo la causa de esas alturas, ni se confunde el aviso
con pérdida de planos: la terminación posterior confirma que los tres siguen ahí.
También hay tres pasos rechazados por coordenadas fuera del encuadre.
La prueba posterior del sonar individualiza las tres piezas ya construidas. El
jugador confirma el funcionamiento y autoriza el commit. No se acredita Deshacer
ni una unión nueva a otro muro en esta sesión.

## Cierre al terminar el muro con Ctrl+Intro (22 sep 2026, pendiente NVDA)

El jugador comunica cierre al terminar. Log 02:33:22: el primer Intro fija el
inicio y cambia cadena no → sí. Las flechas leen hasta tres piezas y alternan
validación/sonido; hasta 02:35:01 todos los recuentos siguen en cero planos.
No aparece una segunda solicitud de colocación ni aceptación de piezas.
El archivo de volcado de 02:35:07 está vacío; el ZIP disponible es del 15 sep,
por lo que no hay una pila de este cierre que permita atribuirle una dirección.

Se encuentra una recursión determinista en la ruta nueva: `isBuildMode` →
`SuppressNativeClicks` → `Window` → `isBuildMode`. Con terminar pendiente y
armado vuelve a entrar antes de consumir la solicitud. La prueba anterior
simulaba `Window` devolviendo directamente la ventana, ocultando este fallo.
Ahora el control ya invocado desde `isBuildMode` comprueba la ventana visible
sin volver a consultar ese mismo método. Las demás rutas conservan la
comprobación completa de modo de construcción.

El ejecutable llama a `isBuildMode` dos veces durante `PlayerInterface::update`
(RVA 0x800de3 y 0x8011d1) antes de entregar los clics al propietario (0x801238).
También se conserva la solicitud de terminar entre ambas consultas: consumirla
solo en la primera hacía que la segunda borrara el clic. La siguiente actualización
ya no repite la acción. El log añade solicitud y entrega al procesamiento nativo.

La frontera revisada usa las funciones reales de ventana, hook y flujo, y simula
ambas consultas nativas. Un límite de recursión evita desbordar la pila del propio
test. Con el código anterior falla seis de 29 comprobaciones; con la corrección
pasan las 29, incluidas conservación de planos, lista vacía, ausencia de repetición,
foco, carga, ventana oculta y las regresiones de lectura/colocación.
Evidencia local: `build/wall-finish-crash/`. Pendiente repetir Ctrl+Intro con NVDA;
los resultados simulados no confirman aún la corrección en partida. Sin commit.

Release x64 v100 `/W4 /WX` compilada sin errores/avisos e instalada mediante
`tools/dev-install.ps1`. DLL y español verificados por SHA-256; 279 archivos
protegidos sin cambios. DLL corregida:
`DDC3D7F916939B7303E0CD817E42E0D88C7D8E8F44C20906B24503238FB3EB8A`.

## Muros encadenados (22 sep 2026, implementación pendiente NVDA)

El log 01:35 confirma que las flechas producen rayos dentro de la vista y aciertos
de terreno; faltaba admitir la vista previa de muro y esperar al resultado de su
actualización derivada. El primer clic nativo fija el inicio: no crea todavía un
plano. El siguiente puede añadir varias piezas y destruir o sustituir la vista
previa. Por ello se consulta de nuevo el propietario después de la actualización,
sin utilizar el puntero anterior para anunciar el resultado.

Intro fija el inicio; las flechas mueven el extremo; otro Intro solicita añadir el
tramo mediante las comprobaciones nativas. La voz distingue inicio fijado, piezas
añadidas y rechazo. La lectura incluye fase, número de piezas, distancia horizontal
entre extremos y resultado de la validación nativa agregada, con el sonido habitual.
Los colores de la captura no se usan como fuente del resultado.

Ctrl+Intro termina el trazado mediante la ruta nativa de clic derecho: descarta
el tramo todavía sin aceptar y conserva los planos anteriores. Devuelve al catálogo;
Confirmar aplica esos planos. `key_build_finish=ctrl+return,ctrl+numpadenter` es
configurable. Retroceso conserva Deshacer nativo, que puede retirar una sola pieza
del conjunto; no promete deshacer todo el tramo. Se puede volver a elegir el muro
para comenzar otro trazado.

`BuildWallState.h` lee el propietario, la cadena y sus piezas únicamente para el
ejecutable Steam 1.0.65 contrastado (PE 0x65d604d7, tamaño 0x232c000). Comprueba
lecturas, límites, coordenadas finitas y vtable. No escribe esos campos ni instala
hooks nuevos. La consulta del resultado llama a la validación virtual nativa del
muro. RVA contrastados: fábrica 0x4e0bd0, actualización 0x427d60, validación
0x4281d0, aceptación 0x428c40 y actualización del propietario 0x4e1d50.
Propietario: cantidad de planos +8 y actual +0x18; muro: cadena +0x158;
cadena: cantidad +0x10, piezas +0x18, extremos +0x28/+0x44. Vtable 0x16d1e68.
Los resultados pendientes se descartan al invalidar la sesión; entrada prestada
restaurada incluso ante excepción. No se reintenta automáticamente un rechazo.

Pasan 22 comprobaciones del flujo extraído del código real con frontera nativa
simulada, 11 del lector de memoria y 10 de teclas predeterminadas/personalizadas.
Nueve claves bilingües con parámetros coincidentes. Release x64 v100 `/W4 /WX`
compilada sin errores/avisos e instalada mediante `tools/dev-install.ps1`.
DLL y español coinciden por SHA-256; 279 archivos protegidos conservan sus hashes.
DLL: `430EB2A082E10DCF9A0E9555D5BB96F286883C22F37E1B2BA0EC10449AA4AF6B`.

Pendiente prueba en Kenshi con NVDA: inicio, desplazamiento del extremo, aceptación
de tramo corto, continuación, rechazo, Deshacer, terminar y Confirmar. También
uniones a muros existentes y terreno irregular. La simulación no acredita esos
resultados en partida. Sin commit hasta confirmación del jugador.

## Aviso de encuadre del cursor (22 sep 2026, pendiente NVDA)

El aviso de las flechas trataba cualquier fallo de `ProjectWorld` como posición
fuera de la cámara. Ahora construcción recibe la clasificación de `ProjectPoint`:
punto finito detrás de cámara o fuera de los límites, frente a cámara ausente,
datos no finitos o proyección degenerada. W igual a cero es indeterminado, no
evidencia de que el punto esté detrás. La posición aceptada y las colisiones no
se modifican; un paso rechazado conserva el cursor anterior.

Dos mensajes bilingües distinguen ambos casos y especifican que se trata del
punto solicitado para el cursor, no de la visibilidad del modelo completo.
El log conserva coordenadas, clasificación y motivo de proyección; el rayo
registra el fallo una vez por petición, evitando repetirlo cada fotograma.

El log 01:19:48–01:19:59 muestra movimiento y validación del depósito. A las
01:25:10–01:25:11, el muro obtiene rayos dentro del encuadre y aciertos de terreno,
pero no una lectura admitida: sigue excluido por PREVIEW_NORMAL. Las capturas
no permiten reconstruir las matrices de los rechazos de 01:02 y 01:12. Esta
corrección no demuestra ni corrige un desplazamiento matemático erróneo de esos
intentos y no habilita la colocación encadenada de muros.

18 comprobaciones con la función real de proyección y frontera simulada pasan:
centro, bordes, fuera de encuadre, cámara/jugador ausentes, detrás de cámara,
W cero, NaN y origen flotante. No sustituyen una prueba con el juego y NVDA.
Sin commit hasta confirmación auditiva.

Release x64 v100 `/W4 /WX` compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1`. DLL y español verificados por SHA-256; 279 archivos
protegidos conservan sus hashes. DLL:
`5D1A28852BBA0B846220C88BFE9D91488AA4A060240C12A658110B2ED3E30762`.

12 sep 2026. **El jugador confirma que construyó un Torch Post y autoriza el commit.**
B abre el modo nativo y la navegación hablada, conservando la ventana y su distribución.
El log 23:59–00:05 confirma selección de categoría y edificio, bloqueo por personaje,
movimiento a 1 y 2 metros, plano provisional a 23:59:50 y Confirmar a 00:00:14.
Después se devuelven los controles, la tarea pasa a Building, el sonar encuentra
Torch Post a 2 metros y se completan dos quicksaves. Sin excepciones ni fallos de voz
registrados. La vista previa difiere del cursor solicitado y ambos se anuncian:
queda sin validar su precisión en otros terrenos, además de otros edificios,
pisos, F1 y todas las rutas de cancelación. Las paredes encadenadas siguen sin soporte.

Las notas siguientes conservan el historial de implementación y pruebas previas.

Reasignación solicitada: Av Pág avanza de panel y Re Pág retrocede; Alt+Re/Av Pág cambia piso. Mayús+Tab queda sin asignación de construcción. Las 152 comprobaciones temporales con frontera simulada pasan con estas teclas; la prueba con NVDA sigue pendiente.

**Cierre en construcción, 11 sep 2026, 15:50:27.** El volcado registra
EXCEPTION_INT_DIVIDE_BY_ZERO (0xc0000094), Kenshi Steam 1.0.65 +0x4e18dc:
changeCurrentIndex divide por el número de variantes de currentBuildingGroup,
que era cero (r8=0). El log anterior solo registra categorías, sin edificio
seleccionado. Variant permitía llamar buildingTypePrev/Next solo por visibilidad
y habilitación del botón, sin exigir grupo ni selección. La tecla exacta no
quedó registrada; la ruta vulnerable se confirma en código y ejecutable.
Se exige currentBuildingInfo y grupo no vacío antes de ambos callbacks y se
registra el rechazo. 160 comprobaciones temporales con frontera simulada pasan;
la versión anterior falla seis comprobaciones del caso nuevo. No reproducen
la ejecución completa en Kenshi. Pendiente repetir la prueba con NVDA; sin commit.
**Segundo cierre, 11 sep 2026, 15:58:16.** El volcado registra lectura de 0x28
(c0000005) en WalkingThroughTheBlack.dll+0x64601, RestoreBindings, al evaluar
empty() sobre la referencia 0x18 devuelta por getBoundCommand para una tecla
sin asignación. Es un fallo distinto del cambio de variantes. Se sustituye esa
consulta por find en map/editMap nativos, sin insertar entradas y respetando
los huecos ocupados por otros cambios. La simulación anterior devolvía un string
vacío para una tecla ausente: contrato incorrecto. Al corregirla, el código
anterior falla la restauración; la corrección pasa 172 comprobaciones, incluidas
restauración y conservación de asignaciones en ambos modos. Pendiente NVDA.
**Ayuda de construcción (11 sep 2026, pendiente NVDA).** El log 16:07:59 muestra
que los comandos nativos Left-Click/Right-Click interrumpen la guía inicial y se
duplican en el panel de comandos. Al abrir y con F1/numérico 5 se lee ahora la
misma guía de teclas configuradas del mod, también durante colocación. Se sustituye
la fila de comandos hablada, conservando la distribución visual. Se guarda el
texto estático original al registrar la ventana y se omite cuando aparece como
mensaje; los avisos nativos distintos siguen leyéndose y deduplicándose. No se
modifican los widgets visuales. 183 comprobaciones con frontera simulada pasan;
35 claves bilingües y sus parámetros coinciden. Prueba auditiva pendiente, sin commit.
**Torch Post: cursor y motivos de rechazo (11 sep 2026, pendiente NVDA).**
Log 23:10–23:14: la vista previa conserva -51543.137,694.876,-2447.747 con
flechas sucesivas y repite 0 metros. La consulta nativa mouseTrace (Steam 1.0.65
RVA 0x9b6710) lee 0x213241c/0x2132420: son key (0x2132320) +0xfc/0x100,
mPos, y llama getCameraToViewportRay, cuyo contrato Ogre es [0,1]. La versión
anterior escribía píxeles en mPosAbs (+0x104), campo que esa consulta no lee.
La interpretación anterior y su simulación eran incorrectas; esta nota las sustituye.
La proyección compartida con construcción devuelve ahora [0,1]; la consulta presta
mPos, restaura por RAII y deja intacto mPosAbs. No cambia los controles del explorador.
Las flechas conservan el cursor horizontal solicitado incluso si el modelo no se
mueve; se distingue su posición de la vista previa cuando difieren. Rechazo y D
incluyen estados nativos de colisión, personajes, piso, interior/exterior, pendiente,
suelo, nodos y espacio vertical, y el mensaje disponible del propietario. Modelo
sin entidades se anuncia sin validar; motivo ausente se reconoce explícitamente.
Se registran coordenadas normalizadas, intersección física, posición de vista previa,
cursor y entidades. 249 comprobaciones con frontera simulada pasan; la frontera
corregida reproduce dos fallos de movimiento en la versión anterior. 46 claves
bilingües coinciden. No confirma aún la colocación de Torch Post en Kenshi ni el
motivo concreto del rechazo de esa captura. Pendiente prueba auditiva; sin commit.
## Uso implementado

| Teclas predeterminadas | Efecto |
|---|---|
| B | Abre construcción; vuelve a pulsarla para cancelar los planos pendientes y cerrar |
| Av Pág / Re Pág | Categorías → edificios → variantes → detalles/materiales → acciones → piso/comandos |
| Arriba / abajo | Selecciona la fila nativa y actualiza el contenido dependiente |
| Izquierda / derecha, en el menú | Variante anterior / siguiente; espera el refresco nativo |
| D / F1 (o numérico 5) | Descripción con materiales / ayuda de atajos del mod |
| Intro, en edificios o variantes | Entra en colocación, sin colocar todavía |
| Flechas, en colocación | Mueve el cursor un metro respecto a la cámara |
| Inicio, en colocación | Vuelve a la posición del personaje seleccionado |
| Coma / punto | Gira 15 grados |
| Menos / igual | Baja / sube la altura mediante el método nativo, paso 0,1 |
| Corchete izquierdo / derecho, o numérico menos / más | Inclina un grado |
| Alt+Re Pág / Alt+Av Pág | Sube / baja el piso nativo |
| Intro, en colocación | Solicita un plano; en muros fija el inicio o añade el tramo, sujeto a las comprobaciones de Kenshi |
| Ctrl+Intro, trazando un muro | Termina el trazado, descarta el tramo no aceptado y conserva los planos anteriores |
| Re Pág / Av Pág, en colocación | Vuelve al catálogo manteniendo la sesión |
| Retroceso | Solicita deshacer al juego |
| Intro sobre Confirmar, en acciones | Solicita confirmar los planos mediante el botón nativo |
| B, Escape o Cancelar todo, en acciones | Cancela los planos pendientes y cierra el modo nativo |

Space no activa filas ni confirma desde la navegación accesible. Todas estas
teclas y los pasos están en Config; las claves comentadas del CFG distribuido
documentan los valores predeterminados sin sobrescribir el CFG instalado.
La guía de apertura obtiene sus teclas de la configuración.

Las categorías y los grupos vienen de las listas nativas, sin nombres fijos.
Seleccionar un edificio inicia la vista previa original; cambiar de categoría
aplica categorySelected, además de resaltar la fila. Los detalles leen captions
de DatapanelGUI ordenados por posición visual y DescriptionText.
Las secciones son fijas y no dependen de cuántos objetos contengan.

## Colocación: implementación y límites

BuildAccess sigue la ventana mediante constructor/destructor e IUnlinkWidget,
y actualiza su teclado desde BuildModeWindow::update y el HUD. Su elegibilidad
no depende de que MainBar sea visible. El HUD reconstruido conserva el registro
de una ventana de construcción vigente; cargas y vuelta al título lo descartan.
Modal/GameplayInput conservan la pausa y propiedad compartida de controles.
El foco MyGUI absorbe las pulsaciones y se espera a soltar la tecla al salir.
Las asignaciones nativas de construcción se prestan durante la sesión y se
restauran al cerrarla, sin escribir controls.cfg ni pisar una reasignación ajena.

La proyección reutiliza Explorer::ProjectWorld, incluido el origen flotante.
Durante PlayerInterface::update, el hook de UtilityT::mouseTrace dirige las dos
consultas de construcción al cursor accesible, conservando las máscaras nativas
y sus bits de pisos. El ejecutable instalado ignora el argumento mouse y lee
mPos en coordenadas normalizadas [0,1]: se presta durante cada consulta y se restaura por RAII,
también si la consulta lanza una excepción. No fabrica physHit ni cambia colisiones.
Después del callback de PreviewBuilding se copia la posición real resultante,
giro, piso y motivos de rechazo. Se conserva el cursor horizontal solicitado para que una vista previa detenida no anule cada paso; si difieren, se leen ambas posiciones.

PlayerInterface calcula sus propios botones soltados a partir de su historial
del ratón; limpiar solo InputHandler::mLUp/mRUp no basta. El hook isBuildMode
inmediatamente anterior al manejador del propietario suprime esos clics durante
la sesión. Una solicitud de Intro activa una sola referencia leftUp antes de
buildingPlacementUpdate y conserva cualquier veto del callback. El propietario
continúa por las comprobaciones nativas
de ciudad, interior, recursos, suelo, colisiones y nodos. No se invoca directamente
placeFinalPreviewBuilding ni se escribe la lista opaca de PlayerBuildMode.
El hook de colocación final observa que el plano dejó de ser la vista previa
actual después de que el método nativo lo añadiera a su lista provisional.

«Plano provisional colocado» no significa edificio construido. Confirmar se
anuncia como solicitud al botón nativo: todavía no hay seguimiento accesible de
toda la creación asíncrona posterior. Los mensajes nativos se leen por separado.
Las comprobaciones breves de la vista previa tampoco certifican que pase todas
las restricciones; Kenshi vuelve a comprobarlas al solicitar la colocación.

Cada lectura de la vista previa comienza por el resultado de esas comprobaciones,
antes de la posición, planta, rotación y altura. La lectura reproduce además
`building1.wav` si todas pasan o `building2.wav` si existe alguna razón de
bloqueo. Los sonidos tienen un propietario de audio independiente, por lo que no
interrumpen favoritos, radares ni el pulso de selección del sonar.

Mayús+D consulta bajo demanda los edificios útiles alrededor de la posición real
de la vista previa. Comparte la clasificación del sonar: incluye edificios,
muebles utilizables, depósitos, recursos construidos, comercio, puertas y armas
fijas, y omite señales, decoración y marcadores excluidos. Los ordena por
distancia y anuncia nombre, hora relativa a la cámara, distancia horizontal y
diferencia de piso. El radio y el límite se configuran con
`build_nearby_radius_metres` (20) y `build_nearby_max` (8). Las distancias se
miden entre los centros que expone Kenshi; no representan el espacio libre entre
los bordes de dos modelos.

Prueba real del 22 sep 2026, confirmada por el jugador: el log 00:02:08–00:03:03
registra nueve consultas de Mayús+D con siete edificios (chozas, mesa de
investigación, depósitos y maniquíes), ordenados por distancia y con horas y
distancias que cambian al mover la vista previa. Todas las salidas de voz
devuelven éxito. Los sonidos 14/15 cargan y sus controles nativos coinciden;
el resultado precede a la posición. No aparecen excepciones ni fallos de voz
o audio en la sesión. Confirmación y commit autorizados por el jugador.
Esta prueba no cubre por separado otro piso, lista vacía, truncado ni teclas
personalizadas. La muralla defensiva a las 01:02:58 devuelve posición no
disponible, conforme a la limitación de paredes encadenadas indicada abajo.

**Limitación histórica, sustituida por la implementación pendiente NVDA descrita
al inicio.** Solo PREVIEW_NORMAL habilitaba la solicitud; no se suplanta el despacho
virtual de otras subclases. Si no llega una vista previa reconocida, el plazo
configurable vence, descarta la petición y anuncia que no hay posición disponible.
El catálogo y los detalles siguen siendo navegables. Interiores, ajuste a otros
edificios, terrenos irregulares y todos los tipos normales necesitan prueba real.
La posición debe estar dentro de la vista de la cámara; no se mueve la cámara
automáticamente al alcanzar ese límite.

Pérdida de primer plano, una pantalla prioritaria, carga, destrucción, cambio de
variante o salida descartan colocaciones y ajustes pendientes. No hay reintento
automático después de un rechazo ni cola de pulsaciones de colocación.
Un fallo del módulo libera su sesión sin confirmar ni cancelar planes por su cuenta
y queda registrado, evitando volver a abrirlo automáticamente en cada fotograma.

## Comprobaciones de desarrollo

149 comprobaciones temporales fuera del repositorio pasan y ejecutan BuildAccess, Keys, Modal,
GameplayInput y Ring reales con MyGUI/Kenshi simulados. Cubren apertura nativa,
categorías en ambas direcciones, contenido vacío, detalles en orden visual,
variantes diferidas, conflictos de teclas, pausa previa, colocación única con
Intro mantenido, rechazo sin repetición, pérdida de foco, tiempo agotado, subclase
no admitida, carga, unlink, confirmación deshabilitada y barrera de cierre.
Incluyen reconstrucción de HUD, falta de hooks, restauración ante una excepción
nativa y un hilo real de trabajo que no debe heredar el ámbito del rayo de UI.
La frontera simulada de mouseTrace ignora su argumento y lee mPosAbs, como el
ejecutable real. La versión intermedia sin préstamo del puntero reprodujo dos
fallos de posición y movimiento entre 135 comprobaciones. La versión final pasa
149, incluidas las adicionales sobre veto nativo sin repetición automática.
Las 192 comprobaciones anteriores de Research pasan con el mapa Keys actualizado.
Coinciden las 24 claves nuevas y sus parámetros en inglés/español.
No simulan toda la física ni sustituyen una sesión de Kenshi/NVDA.

Release x64 v100 /W4 /WX compilada y enlazada sin errores ni avisos. Los 45
objetos corresponden a los fuentes vigentes y la DLL es posterior a todos ellos.
Instalada mediante tools/dev-install.ps1. DLL y español instalados coinciden
por SHA-256; 144 archivos protegidos (incluidas partidas, favoritos, CFG y los
tres archivos externos) conservan sus hashes. No se lanzó Kenshi para probarla.

La investigación siguiente conserva el razonamiento previo a la implementación;
sus propuestas pendientes se deben interpretar con el estado y límites anteriores.

## Estructura visible

La captura muestra un panel inferior izquierdo y controles separados a la derecha.
No se deben mezclar todas sus filas en una lista única ni mover los widgets.

| Zona | Controles del layout instalado | Lectura propuesta |
|---|---|---|
| Categorías, izquierda | CategoriesList, lbCategories | Categoría seleccionada; arriba/abajo deben aplicarla al juego |
| Edificios, segunda columna | BuildingsList, lbBuildings | Grupos de edificios de esa categoría, con selección nativa |
| Variante, sobre los detalles | BuildingName, BuldingTypePrevButton, BuldingTypeNextButton | Nombre actual y variantes anterior/siguiente |
| Imagen y estadísticas | BuildingImage, StatsPanel | Nombre y estadísticas/costes nativos; no anunciar «picture» como descripción |
| Descripción, abajo | DescriptionText | Texto completo del edificio seleccionado |
| Acciones, derecha | ConfirmButton, UndoButton, BuildButton | Confirmar, deshacer y salir/cancelar por sus callbacks nativos |
| Piso, a la izquierda de acciones | FloorText, FloorArrowUp, FloorArrowDown | Piso actual y cambio de piso nativo |
| Ayuda y avisos | CommandsTextBox, MessagePanel | Comandos y mensajes de colocación, incluidos los creados dinámicamente |

El XML conserva la errata **BuldingType** en los dos nombres de botón. No corregir
esos identificadores al buscar widgets. La raíz es un Widget de pantalla completa
con paneles hijos: su geometría global no debe hacer perder la división interna.
DescriptionText es EditBox estático, aunque la cabecera declara un TextBox para
su miembro: resolver el widget real y su caption, sin convertirlo a editor.

BUILDINGS, CAMPING, FARMING, LIGHTS, MINING y TECH son las seis categorías de
esta captura; no fijarlas en código. Edificios y detalles vacíos no demuestran
que no haya edificios desbloqueados: todavía falta seleccionar una categoría.

## B y sesión nativa

La clase de la pantalla es `BuildModeWindow`. Su constructor recibe un
`PlayerBuildMode*` y `levelEditorMode`. La cabecera, las exportaciones y la
biblioteca de importación incluyen los callbacks que se necesitan para su UI.

**Hallazgo comprobado:** `BuildModeWindow::setVisible` solo muestra/oculta su
raíz MyGUI. No inicia ni termina por sí solo la sesión de construcción.
`MainBarGUI::buildButton`, en cambio, obtiene el gestor nativo y llama a la ruta
que crea BuildModeWindow en modo de jugador. Esa ruta construye una ventana nueva;
no llamarla una segunda vez sobre una sesión ya activa.

Secuencia propuesta:

1. Detectar contexto de partida, primer plano y ausencia de edición/otro menú.
2. Si `PlayerInterface::isBuildMode()` ya es verdadero, incorporar la ventana
   vigente. Si es falso, invocar una sola vez `MainBarGUI::buildButton`.
3. Registrar la instancia desde su constructor mediante KenshiLib y comprobar
   `levelEditorMode == false`, raíz vigente, controles requeridos y modo nativo.
   El callback puede construir la ventana sincrónicamente: no usar enumeradores
   de pantallas atravesados por esa llamada.
4. Verificar visibilidad efectiva y contenido antes de hablar. Si queda pendiente
   por actualización del juego, esperar con un plazo configurable y diagnóstico.
5. Reservar B en la entrada del mod y evitar que el mismo pulso llegue también
   a `toggle_build`. Adquirir el foco MyGUI y esperar a soltar la tecla.

No hay una declaración completa ni exportaciones encontradas para PlayerBuildMode
o PlacementObject en este SDK. No inventar esas clases para obtener la ventana.
El constructor/destructor de BuildModeWindow y el registro de IUnlinkWidget
permiten seguir su vida sin leer el singleton opaco por direcciones fijas.

`PlayerInterface::activateObjectPlacementMode` **no es la apertura de este menú**:
la implementación examinada maneja `placementObject` y ramifica por tipos de objeto.
No sustituir la ruta del botón por ella basándose en el nombre de la función.

## Selección que actualiza el contenido

Categorías: cambiar `ListBox::setIndexSelected` y ejecutar
`BuildModeWindow::categorySelected`. La función nativa toma la entrada de
`playerCategories`, guarda `currentBuildingCategory` y reconstruye BuildingsList.
Comprobar ambas selecciones y los edificios resultantes. La prueba debe modelar
la diferencia entre resaltar y aplicar; fue la causa del fallo anterior de Research.

Edificios: `buildingSelected` usa el dato de la fila para actualizar
`currentBuildingGroup`, filtra sus variantes por investigación, elige un índice
y establece `currentBuildingInfo`. No asumir que cada fila representa un edificio
único ni que los nombres son identidades únicas. Usar `GameData::stringID` para
la variante, y reconstruir los datos de grupo/categoría en cada cambio nativo.

**Seleccionar un edificio también inicia/reemplaza la vista previa nativa.**
El final de `buildingSelected` ejecuta la misma selección de vista previa que
`build()`. Por tanto, navegar edificios no es una consulta sin efectos, aunque
todavía no confirme la construcción. Explicarlo una vez al entrar y evitar que
la tecla de navegación o Intro se conviertan en clic de colocación.

Las variantes deben usar `buildingTypePrev`/`buildingTypeNext` y comprobar el
nombre/identidad resultantes; hay un índice de cambio pendiente, por lo que
el anuncio debe esperar al refresco nativo cuando proceda. D leerá DescriptionText
y las filas renderizadas de `statsDataPanel`, ordenadas por coordenadas visuales.
No reconstruir costes ni requisitos desde una lista propia si están en la UI.

## Colocación espacial: parte imprescindible

Hacer accesible solo el catálogo no permite construir una mesa de investigación.
La secuencia completa es elegir → percibir la vista previa → mover/orientar →
validar posición → colocar provisionalmente → confirmar. El objetivo inicial
debe incluir un caso de construcción alcanzable con los controles existentes;
una mesa interior también necesita acceso previo a un interior utilizable.

`PreviewBuilding` sí tiene cabecera y funciones exportadas. Expone posición,
orientación, piso, rotación, inclinación, altura y consultas de colisión, suelo,
interior, nodos y validez. Entre ellas: `buildingPlacementUpdate`,
`placementVerification`, `getPosition`, `getOrientation`, `getFloor`, `yawBy`,
`tilt`, `roll`, `moveHeightOffset` y `isCurrent`. Hay subclases, incluidas paredes.

Esto ofrece una ruta viable, pero **no prueba una colocación segura por sí solo**:

- Reutilizar la matemática de dirección/proyección del explorador, extrayendo
  una interfaz compartida pequeña. Su posición y PointMouse son privados hoy;
  no basta con llamar Explorer::HandleKey, que también enruta órdenes del mundo.
- Mantener el cursor espacial de construcción y la vista previa del juego
  sincronizados. Leer la posición realmente aceptada tras suelo, ajuste y piso,
  no anunciar solamente la coordenada solicitada.
- Investigar el punto de entrada nativo que obtiene `physHit` y llama a la
  actualización de colocación. Orientar el rayo a ese cursor antes de la consulta;
  no fabricar un acierto de suelo ni limitarse a mover la malla visual.
- Observar las instancias de PreviewBuilding durante callbacks nativos y
  comprobar `isCurrent`; no conservar punteros sin ciclo de vida y asociación
  a la sesión. Respetar el despacho virtual de las paredes y otros subtipos.
- Leer mensajes nativos y resultado después de la actualización. Si no hay motivo
  textual, anunciar únicamente las condiciones comprobadas; desconocido no
  equivale a válido. No reducir toda la validación al color de la vista previa.
- Intro en modo espacial solicitará **una colocación provisional** por la ruta
  nativa equivalente al clic. Antes de implementarla falta verificar la secuencia
  del propietario, sus cambios de vista previa y la confirmación del resultado.
  No llamar `placeFinalPreviewBuilding` como atajo ni alterar la lista opaca.
- El callback Confirmar procesa la lista de vistas previas del gestor y puede
  crear construcciones. Comprobar las identidades/callbacks nativos del resultado;
  «plano colocado», «construcción confirmada» y «edificio terminado» son estados
  diferentes. No anunciar el último por el retorno de un callback `void`.

La rotación/altura/inclinación deben utilizar métodos o eventos nativos ya
verificados y límites originales. Pasos configurables y una lectura breve al
mover: posición relativa, orientación, piso y validez; descripción detallada a
petición. Conservar la vista previa visible y los paneles de información.

## Teclado propuesto y conflictos comprobados

Propuesta para preservar la estructura visual y los atajos espaciales existentes:

| Contexto | Teclas | Efecto |
|---|---|---|
| Partida | B | Abrir/incorporar construcción nativa y hablada |
| Menú | Av Pág/Re Pág | Recorrer secciones visuales, sin moverlas |
| Categorías/edificios | Arriba/abajo | Seleccionar y aplicar la fila nativa |
| Variantes | Izquierda/derecha | Variante anterior/siguiente |
| Menú | D; F1 | Descripción; repetir estado/fila |
| Edificio seleccionado | Intro | Entrar en navegación de la vista previa; esperar a soltar Intro |
| Colocación | Flechas | Mover la vista previa desde el cursor espacial |
| Colocación | Intro | Colocar provisionalmente una vez |
| Colocación | Re/Av Pág | Volver a recorrer controles, manteniendo la sesión |
| Construcción | Alt+Re/Av Pág | Piso anterior/siguiente según los botones nativos |
| Construcción | Coma/punto, −/=, `[`/`]` | Rotación, altura e inclinación con las asignaciones nativas |
| Construcción | Retroceso | Deshacer mediante la acción nativa, sin cerrar |
| Acciones | Intro sobre Confirmar o Cancelar | Ejecutar el callback correspondiente y verificar resultado |

Los símbolos de los atajos se obtendrán de la configuración.
En `controls.cfg` instalado: `toggle_build=B`, `build_apply=Space`,
`build_undo=Backspace`, rotación coma/punto, altura menos/igual, inclinación
corchetes o NUM−/NUM+, `floor_up=PgUp` y `floor_down=PgDn`.

No heredar Space como activación genérica: ya significa aplicar en construcción.
Por petición del jugador, Re/Av Pág cambian sección y Alt+Re/Av Pág cambian piso; las asignaciones nativas se suspenden durante la sesión para evitar doble acción. Retroceso no puede
simultáneamente cerrar el menú accesible y deshacer en el juego. B/Escape deben
pasar por la salida nativa y comunicar que se cancelan los planos pendientes;
no ocultar solo los paneles. `close()` del menú recorre y retira las vistas previas
pendientes antes de terminar la sesión. La cancelación no confirma construcción.
Los atajos del mod se harán configurables y no se sobrescribirá controls.cfg.

## Integración y orden del trabajo

Crear un módulo BuildAccess con estados explícitos de catálogo, colocación,
confirmación/cancelación y cierre. Su selección de menú se mantendrá separada
del cursor espacial. Lecturas y MyGUI se ejecutarán en el hilo de UI mediante
KenshiLib, siguiendo el patrón oficial de KillButton.

No copiar sin cambios la elegibilidad de Research: `Hud::CanQuery` exige que
el MainBar sea visible, mientras que construcción dispone de su propia UI.
Registrar/tickear desde `BuildModeWindow::update` y comprobar su raíz, foco,
partida y ausencia de otra pantalla prioritaria. Compartir la propiedad de
controles sin impedir la actualización nativa de la vista previa. Comprobar
el efecto de `controlEnabled` y la pausa en esa ruta antes de reutilizar Modal.

Eliminar entrada doble OIS/MyGUI y bloquear órdenes, cámara y favoritos del mundo
durante este contexto. No suponer que escribir flags de entrada es suficiente:
hay que demostrar qué los consume y cuándo. Pérdida de foco/carga/destrucción
descarta acciones pendientes y suelta referencias; jamás confirma automáticamente.
Restaurar pausa y controles solo al salir realmente del modo nativo.

Orden propuesto:

1. B, registro de ventana, lectura de secciones y salida nativa sincronizada.
2. Categoría → edificios → variantes → costes/descripción, con contenido verificado.
3. Vista previa alcanzable, desplazamiento, orientación, piso y mensajes de validez.
4. Colocación provisional, deshacer, confirmar y cancelar; verificar creación real.
5. Interiores, paredes encadenadas y ajustes especiales, solo después de que se
   puedan alcanzar y comprobar con el flujo anterior.

La primera prueba debe cubrir B pulsada/mantenida y ventana ya abierta, categorías
distintas/vacías, grupos con variantes, nombres iguales, texto de costes, piso,
rechazos de suelo/colisión/interior, colocación válida, deshacer y cancelación,
confirmación, ambas pausas, cierre nativo, Alt+Tab y carga. Las pruebas simuladas
deben representar los efectos reales de callbacks y cambios de objetos, no solo
que se haya emitido un evento. Mantener v100 /MD /W4 /WX; instalar únicamente con
el script del proyecto y preservar CFG, partidas y favoritos por hashes.

## Fuentes y evidencia

Fuentes locales: BuildModeWindow.h, MainBarGUI.h, PlayerInterface.h, InputHandler.h,
Building/Building.h; Kenshi_BuildWindow.layout y controls.cfg instalados; símbolos
de KenshiLib.dll y KenshiLib.lib. Contraste con el explorador, HUD, Modal,
GameplayInput y el fallo/solución de selección de Research del propio proyecto.

Las declaraciones de la UI y PreviewBuilding se contrastaron con exportaciones;
las rutas principales de menú también con la biblioteca de importación y el
ejecutable RE_Kenshi/Kenshi_x64.exe, tabla Steam_1.0.65.br. PlayerBuildMode y
PlacementObject están incompletos en el SDK y sin exportaciones encontradas.

RVA del ejecutable **solo para repetir el análisis, no para programar llamadas**:

| Método | RVA |
|---|---|
| MainBarGUI::buildButton | 0x720450 |
| Ruta interna de apertura que invoca | 0x4e5b50 |
| PlayerInterface::isBuildMode | 0x4d43c0 |
| BuildModeWindow::setVisible | 0x4eb370 |
| categorySelected / buildingSelected | 0x4d5560 / 0x4e3780 |
| updateBuildingUI / update | 0x4e15b0 / 0x4e1ac0 |
| build / confirm / undo / close | 0x4e1820 / 0x4dab10 / 0x4e1860 / 0x4d3a10 |
| PreviewBuilding::buildingPlacementUpdate | 0x4d4990 |
| PreviewBuilding::placementVerification | 0x4dc7b0 |

SHA-256 del layout instalado:
E2074F21A44140AFBE976434C250EFF64478EBA2D5C2B5046FA42ED9A07127D6.
Ejecutable y KenshiLib: mismos archivos identificados en research-accesibilidad.md;
el análisis no los ha modificado. No se ha abierto el juego, colocado planos,
gastado materiales ni instalado una nueva DLL durante esta investigación.

Referencias primarias complementarias:
[ejemplos oficiales de KenshiLib y requisito de compilador](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples/)
y [KillButton: acceso a UI desde su propio hilo](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples/tree/master/KillButton).
Los detalles de construcción proceden del SDK y ejecutable locales indicados;
estas referencias públicas sustentan el método de integración, no una prueba
de accesibilidad de construcción ya implementada.
