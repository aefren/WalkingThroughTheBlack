# Accesibilidad de Research

20 sep 2026: corregida la lectura del aviso oculto de mesa ausente, pendiente NVDA.
El lector exige visibilidad propia y heredada; conserva título, secciones y cola
nativos, sin frase de sustitución. El aviso real sigue siendo accesible.
220 comprobaciones entre inglés y español con frontera simulada pasan; la condición anterior
falla tres por idioma. El jugador confirma alta y avance de Muros Improvisados;
log 02:34:12–02:34:21: 11,8 % a 12,7 %. Esto valida el flujo anterior de
investigación, no la nueva corrección de voz. Contrato, evidencia y estado de
compilación en [Aviso de mesa ausente](investigacion-aviso-mesa.md). Sin instalación ni commit.

## Integración con M (14 sep 2026, pendiente NVDA)

T abre ahora Research mediante MapAccess y conserva el cierre de la ventana con
T/Retroceso. Desde el selector de M, Intro entra en el mismo ResearchAccess con
propiedad prestada; Retroceso/T devuelve al selector visible sin liberar su pausa.
La pestaña visible por sí sola sigue sin iniciar una sesión accesible. Detalles:
[Menú M, Facción e IA](map-faccion-ia.md). Este cambio amplía la corrección M/T
documentada en el historial inferior; pendiente de prueba en juego y sin commit.

## M y T: apertura solo por la tecla configurada (14 sep 2026)

Pendiente de comprobación con NVDA. El jugador comunica que M y T abren
investigaciones. La configuración nativa instalada mantiene `toggle_map=M` y
`toggle_research=T`; el mod usa `key_research=t` por defecto, sin sobrescritura
en el CFG instalado. No se modifican esas asignaciones.

`ResearchAccess::Tick` podía abrir una sesión al detectar la pestaña como visible,
sin una petición de teclado. Se elimina esa apertura automática: solo el despacho
de `Keys::Research` en HUD llama a `Open`. La resolución de la pantalla exige además
que `getCurrentTab()` corresponda a `ResearchTab`; la visibilidad heredada sola no
acredita la pestaña seleccionada de la ventana compartida con el mapa.

M conserva su ruta nativa. Abrir una ventana nativa con el ratón tampoco activa
automáticamente el lector de investigaciones; T inicia la sesión accesible.
Pendiente probar M antes y después de abrir/cerrar investigaciones con T, y
comprobar T/Retroceso para el cierre. La revisión de código no sustituye esa prueba.

Release x64 v100 /W4 /WX compilada con cero errores y avisos e instalada mediante
`tools/dev-install.ps1`. DLL y español coinciden por SHA-256; 79 archivos protegidos
(controles, configuración y partidas incluidos) conservan sus hashes. Revisión de
rutas de apertura y `git diff --check` correctos; sin prueba de UI real ni commit.

11 sep 2026. **Funcionamiento confirmado por el jugador; commit autorizado tras revisar el log**.

## Confirmación del jugador y revisión del log

Sesión revisada de 13:14:59 a 13:17:48. NVDA disponible; sin excepciones, errores
registrados ni devoluciones falsas de Tolk. Apertura a 13:15:50 y selección nativa
de las ocho categorías. Electrics muestra tres planos, Farming seis, Industry
seis, Smithing cinco y Training dos, con identidades/nombres correspondientes.
D lee Simple Training Dummies a 13:16:52: nivel, ETA, banco requerido, coste,
desbloqueo y descripción. La captura confirma Farming, seis planos y la
descripción de Cotton Farming con sus costes y requisitos.

Cierre a 13:17:37, controles restaurados y pulsos de favoritos reanudados;
reapertura a 13:17:42. Dos solicitudes de Cotton Farming no se confirman y
conservan la cola vacía; es coherente con la ausencia de instalaciones visible,
sin atribuir al log una causa más específica. No acredita altas exitosas,
retiradas, progreso o reordenación con una cola activa, ni todas las variantes
de cierre, carga y pausa. El jugador confirma el funcionamiento y autoriza commit.
Las secciones siguientes conservan las pruebas y estados históricos.

## Corrección de categorías, 11 sep 2026

El jugador confirma funcionamiento parcial: las flechas anuncian y resaltan
categorías, pero Blueprints conserva Core. La captura muestra Smithing resaltado
y los cinco planos de Core. El log de 13:02–13:05 reproduce Farming, Industry,
Smithing y Training seguidos de Gear Storage, Item Storage y los demás planos
iniciales. La selección visual no acreditaba el cambio de contenido.

`SelectCategory` emitía `eventListChangePosition`, que en esta pantalla no
actualizaba `ManagementScreen::techCategory`. Ahora selecciona la fila y llama
directamente a `researchTypeSelect`, la función nativa que guarda esa categoría
y reconstruye sus planos. El ejecutable verificado escribe el campo en 0xD8 y
llama al refresco; el mod utiliza la declaración del SDK, no una dirección fija.
Se verifica el valor nativo antes de continuar, se reinicia el foco de Blueprints
y se registra la categoría aplicada. También se repara una fila ya resaltada
cuando la categoría nativa es distinta. Repetir una selección aplicada no refresca
innecesariamente.

La frontera simulada anterior asociaba el evento genérico al cambio de categoría
y solo comprobaba la llamada/selección, sin comprobar los planos resultantes.
La frontera corregida separa resaltado y aplicación nativa. 192 comprobaciones
del código real pasan, en inglés/español; el código anterior falla 12. Incluyen
descender a Crafting y leer sus planos, ascender a Core y recuperar los suyos,
reparar resaltado desincronizado y repetir sin reconstrucción. Pendiente repetir
la navegación de categorías en Kenshi con NVDA; no constituye validación nativa.

Release x64 v100 /W4 /WX compilada sin errores/avisos e instalada mediante
`tools/dev-install.ps1`; DLL/español coinciden y 170 archivos protegidos conservados.
SHA-256 de la DLL corregida:
`810BF928AB8410D8BF38475FC07A0C77E0C31C74CEC0024E88F793C76FF86C40`.
El hash de español no cambia. Los hashes inferiores corresponden a la primera instalación.

## Uso implementado

T abre la ventana nativa en su pestaña Research, verifica su visibilidad y abre la
navegación hablada. También incorpora Research si ya estaba visible. La guía lee
el título nativo (nivel y velocidad), el aviso de banco cuando existe, la sección
y su cantidad. No calcula una velocidad de investigación propia.

| Tecla predeterminada | Acción |
|---|---|
| T o Retroceso | Cerrar la ventana y la lista hablada |
| Izquierda/derecha o Re/Av Pág | Alternar Types, Blueprints y Queue |
| Arriba/abajo; Tab/Mayús+Tab | Recorrer la sección, incluida su guía |
| Inicio/Fin | Guía/última fila |
| Intro en Types | Seleccionar la categoría y pasar a Blueprints |
| Intro en Blueprints | Solicitar añadir la tecnología mediante Kenshi |
| D | Descripción y requisitos de la selección, recién actualizados |
| Suprimir en Queue | Retirar la investigación seleccionada |
| Ctrl+arriba/abajo en Queue | Intercambiar con la anterior/siguiente, si Kenshi lo permite |
| F1 o numérico 5 | Repetir y actualizar la lectura |
| Mayús+T | Conservar la consulta existente de tiempo y clima |

Moverse por Types selecciona también la categoría nativa. Los planos se ordenan
por su coordenada vertical, no por las claves del mapa de DatapanelGUI; se omiten
filas ocultas. La cola usa los datos nativos de todas las entradas, no solo las
celdas actualmente dibujadas. Lee nombre, tiempo nativo y porcentaje de la barra
obtenido de `TechItemViewData::getProgress`, con un decimal. Valores no finitos o
fuera de 0..1 se omiten. D lee ambos paneles de descripción en orden vertical.

`ResearchAccess` conserva texto e identificadores, no punteros de fila. La
identidad de cola se obtiene mediante `researchQueueTooltip`: el callback nativo
resuelve `currentResearch`, cuyo `stringID` permite distinguir nombres iguales.
Cada instantánea puede cambiar ese hover; antes de hablar se restaura la selección
y se ejecuta `refreshResearchListDescription`. No se reconstruye `ResearchItem`
ni se accede a un deque por offsets.

Altas y bajas usan `addButtonPress` y `researchRemoved`. La baja presta una copia
de `TechItemViewData` durante todo el callback, porque este reconstruye la lista.
Reordenar pasa por `eventStartDrag`, `eventRequestDrop` y `eventDropResult` del
ItemBox, que BaseItemBox transmite a los delegates nativos de ReorderableList.
No se emite `eventReordered` aisladamente. Tras cada operación se vuelve a leer
la cola y se confirma presencia, ausencia u orden, respectivamente. Si cambió
antes de actuar, se actualiza el foco por identidad y se pide revisarla antes
de reintentar. Las retiradas dependientes que haga Kenshi se respetan.

Modal conserva la pausa anterior; GameplayInput comparte la propiedad con las
confirmaciones. Hay barreras al abrir, actuar y cerrar, capturador de teclas MyGUI,
prioridad del menú en el HUD y reserva del atajo nativo en memoria. No se escribe
`controls.cfg`. `key_research`, `key_research_remove`, `key_research_up` y
`key_research_down` son configurables; sus valores predeterminados funcionan con
el CFG antiguo conservado. La X, cambio de pestaña o destrucción de raíz terminan
la sesión. Carga anidada suspende la detección; título y HUD reconstruido limpian
la sesión. El registro incluye apertura, filas con identidad/posición, descripción,
resultado comprobado, errores y cierre.

## Verificación de esta implementación

Release x64 v100 /MD /W4 /WX compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1`. Los hashes de DLL y español coinciden con los compilados;
los 200 archivos protegidos (CFG, preferencias, favoritos, partidas y los tres
externos) conservan sus hashes. No se ha hecho commit.

```text
WalkingThroughTheBlack.dll
E709B610E046AAB6AA3721E926FF8CCC968978539F7DCA72E52567025FD7E9BC
lang/es.lang
C65231CD2ECFB9C0F83850EF0A4679D778140F77E861B5AD49026C2CEC126150
```

174 comprobaciones temporales pasan sobre el código real de ResearchAccess,
Keys, Modal, GameplayInput y Ring, con frontera de Kenshi/MyGUI, configuración
predeterminada y voz simuladas. Los escenarios se repiten con los textos de
Research en inglés y español: apertura nativa fallida o previa, tipos incorrectos,
T mantenida, Mayús+T, orden visual distinto del mapa, filas ocultas, descripción
sin hover residual, progreso inválido, categoría, rechazo/alta/duplicado,
nombres iguales, baja, movimiento permitido/rechazado, extremos, cola cambiada,
cola de 25 entradas, ambas pausas, cierre nativo/Retroceso/T, destrucción,
carga anidada, pérdida de foco y propiedad compartida con otra pantalla.

Son simulaciones de las fronteras, **no una ejecución de Kenshi ni una prueba
auditiva o del arrastre nativo real**. El siguiente bloque conserva la investigación
previa y los casos de integración pendientes. No se ha construido una mesa ni se
han gastado materiales durante el desarrollo.

## Investigación previa

La petición es investigar la accesibilidad de tecnología y conservar la ventana
visual: **T debe abrir Research en el juego y su navegación hablada en una sola
operación**. No basta con construir una lista de tecnologías fuera de la ventana.

Se revisaron la captura del jugador, el layout instalado, las cabeceras y biblioteca
de importación del proyecto, las exportaciones de KenshiLib instalada y fragmentos
del ejecutable que usa RE_Kenshi. No se ejecutaron acciones en la partida.

## Lo que muestra la captura

Research es una pestaña de la ventana de gestión compartida con Map, Faction,
Crafting, Squads, Dialogue y AI. Tiene tres columnas y una descripción inferior:

- Types: Core, Crafting, Defence, Electrics, Farming, Industry, Smithing y Training.
- Blueprints: en Core aparecen Gear Storage, Item Storage, Public Sales, Small House
  y Tech Level 2, con «2 hrs» en las cinco filas.
- Queue: muestra un aviso de que no hay instalaciones de investigación; indica
  construir una mesa y asignar a alguien a trabajar allí.
- Description: vacía en esta captura; no hay una tecnología bajo el puntero.

El título dice nivel 0 y tasa 0.00x. Ese contexto debe anunciarse al abrir. Los «2 hrs»
de las filas no prueban que una investigación vaya a terminar en dos horas en esta
partida: la propia pantalla declara tasa cero. Se deben conservar las palabras del
juego y distinguir el tiempo mostrado del trabajo realmente en curso.

Los nombres, categorías y cantidades anteriores son observaciones de esta captura,
no listas que deban quedar fijas en el código. El rojo de las filas tampoco basta
para atribuir una causa concreta de bloqueo a cada tecnología.

## Apertura y cierre nativos

La clase es `ManagementScreen`, ya incluida por `Game.h`. El layout real es
`data/gui/layout/Kenshi_OverviewWindow.layout`. Las funciones `getSingleton`,
`setVisible`, `getVisible`, `getCurrentTab`, `getTab` y `getWidget` existen en las
cabeceras y en la DLL instalada.

Research ocupa el índice 2, contado desde cero, tanto en ese XML como en el código
nativo de `refreshResearchList`. Conviene resolver y validar `ResearchTab` y su
índice con MyGUI, además de verificar sus controles hijos. No identificar la
pestaña por el texto traducible «RESEARCH» ni por su posición en la captura.

Hay una diferencia relevante entre dos rutas:

- `MainBarGUI::toggleTechWindow` **solo escribe 2 en una solicitud pendiente**
  del MainBar, en esta versión. Su retorno no acredita una ventana abierta.
- `ManagementScreen::setVisible(true, researchTab)` muestra la ventana, selecciona
  la pestaña y ejecuta el callback de pestaña. Es la ruta propuesta para T.

Secuencia propuesta: comprobar contexto de partida y ausencia de otro propietario
modal; adquirir la sesión compartida; solicitar la apertura; verificar ventana
visible, pestaña correcta y árbol válido; capturar sus textos; anunciar. Si la
actualización de contenido necesita otro fotograma, mantener una apertura pendiente
con límite configurable y cancelación por cierre/carga. Un fallo devuelve controles
y pausa, y anuncia que Research no está disponible; no afirma que se haya abierto.

T o Retroceso cierran también la ventana nativa. La X, Escape nativo, un cambio de
pestaña o la destrucción de la ventana terminan la sesión hablada. Retroceso conserva
su significado habitual de volver; no se usa para borrar investigaciones. Una
ventana Research ya visible se incorpora sin alternarla accidentalmente a cerrada.

`Modal` y `GameplayInput` conservan la pausa anterior y la propiedad compartida de
los controles. La investigación no avanza durante la pausa del menú; si el jugador
ya había pausado, cerrar no reanuda el mundo. Hay que esperar a soltar la tecla de
cierre antes de devolver los controles. Pérdida de primer plano suspende entrada y
audio; carga, título y reconstrucción del HUD invalidan referencias prestadas.

## Teclado propuesto

| Tecla | Acción |
|---|---|
| T | Abrir Research visual y hablado; cerrar si su sesión está abierta |
| Izquierda/derecha | Types, Blueprints y Queue, con posiciones recordadas por sección |
| Arriba/abajo | Recorrer filas de la sección |
| Inicio/Fin | Primera/última fila |
| Intro en Types | Aplicar la categoría nativa y pasar a Blueprints |
| Intro en Blueprints | Solicitar añadir la tecnología mediante la acción nativa |
| D | Descripción, requisitos, coste y desbloqueos del elemento enfocado |
| Supr en Queue | Retirar la investigación mediante la acción nativa |
| Ctrl+arriba/abajo en Queue | Subir/bajar un puesto si la validación nativa lo permite |
| F1 o numérico 5 | Repetir la fila; en la guía, repetir título, aviso y resumen |
| Retroceso | Cerrar ambas interfaces y recuperar controles y pausa |

Re/Av Pág pueden conservar el alias de cambio de sección usado por otras pantallas.
No deben recorrer las otras pestañas de gestión como si ya fueran accesibles.
Las acciones y teclas nuevas van a `Keys`/`Config`; los textos añadidos, a `L10n`
en inglés y `es.lang`. Las categorías vacías y la cola vacía siguen siendo secciones
alcanzables, con un anuncio explícito.

T no está actualmente en `blocked_gameplay_keys`. Kenshi procesa OIS además del
camino del mod: añadir un manejador de T sin reservar su acción nativa puede abrir
y cerrar la ventana, o dejar la solicitud pendiente del MainBar. La reserva debe
ser en memoria y cubrir también un CFG anterior y la tecla reasignada por el jugador.
No basta con ampliar el valor predeterminado del CFG, pues el instalador lo conserva.
`IsWorldKey` solo reserva las asociaciones de su propio mapa; una acción añadida al
mapa de consultas del HUD necesita contemplar esto expresamente.

Mayús+T debe conservar la consulta existente de tiempo/clima. Comprobar modificadores
al cerrar también: la caída de Mayús a una asociación sin modificador en `Keys` no
debe hacer que Mayús+T cierre Research. Tampoco deben filtrarse flechas, Intro o Supr
al explorador, cámara o selección nativa mientras el menú sea propietario.

## Fuentes de lectura y acciones

| Elemento | Fuente nativa y tratamiento |
|---|---|
| Título, nivel y tasa | Caption de la ventana, actualizado por Kenshi |
| Categorías | `ResearchTypeList`, un `MyGUI::ListBox`; nombres e índice nativos |
| Tecnologías | `BlueprintsAvailablePanel`, respaldado por `availableList` y filas `DataPanelLine_Research` |
| Identidad de una tecnología | El botón de la fila lleva el user string `id`; Kenshi lo resuelve como `RESEARCH` |
| Tiempo mostrado | Caption de valor de esa misma fila; conservar su formato |
| Falta de instalaciones | Caption y visibilidad de `ResearchBenchMessage`, aunque el widget sea `EditBox` |
| Descripción | `ResearchDescriptionPanel1` y `ResearchDescriptionPanel2`, respaldados por `info` e `info2` |
| Cola | `ResearchQueueList`, un `MyGUI::ItemBox`; datos nativos `ManagementScreen::TechItemViewData` por índice |
| Lectura de cola | Captions de la celda materializada; para datos fuera de la vista, evaluar `getName`, `getValue` y `getProgress` |

La selección de categoría debe actualizar el índice visual y emitir
`eventListChangePosition` una vez, como ya hace `SaveLoad`. El callback
`researchTypeSelect` cambia la categoría y reconstruye las tecnologías.

La lista de tecnologías se enumera por identidad y se ordena por coordenada vertical
dentro del panel. `getLineByNum` recorre claves de un mapa y **no garantiza el orden
visual**, fallo ya comprobado en inventario. Los descendientes de un panel oculto
no se confunden con filas activas; las filas desplazadas fuera de la zona de recorte
deben seguir siendo alcanzables mediante el desplazamiento nativo.

Para describir, dirigir el hover al **botón de la tecnología**, que contiene `id`,
no a un TextBox elegido por proximidad. `mouseOverCallback` resuelve el GameData,
lo asigna a `currentResearch` y marca una petición de descripción. Por tanto,
`Panels::Hover` seguido inmediatamente de una lectura puede devolver la descripción
anterior: esperar la actualización nativa o invocar su refresco comprobado, y
comprobar que el foco no haya cambiado antes de hablar.

`refreshResearchListDescription` genera texto de descripción, nivel requerido,
ETA, coste/pagado, requisitos y desbloqueos de edificios, armas, armaduras,
objetos, ballestas, mochilas y prótesis robóticas. Se leen los dos paneles respetando
columnas y orden vertical, sin reconstruir precios ni dependencias desde el FCS.

`addButtonPress` recibe el botón y una acción de ratón con coordenadas. El código
nativo lee `id`, rechaza elementos que ya estén en cola, consulta `canPayCosts` y
`checkRequirements`, y solo entonces llama a `startResearch`. Puede producir un
mensaje de rechazo. No sustituir este recorrido por una llamada directa a
`startResearch` ni dar por aceptada una operación porque el callback haya retornado:
es `void`. Verificar el cambio de la cola y leer cualquier mensaje nativo.

El constructor de las filas conecta delegates con la firma de botón y de movimiento.
Antes de implementar Intro, verificar el evento exacto de pulsación/liberación que
usa esa versión; el `_riseMouseButtonClick` genérico de `Widgets` no prueba por sí
solo que Research reciba la acción. No disparar varios eventos «por si acaso».

La disponibilidad no equivale a `getEnabled()`: `refreshResearchList` colorea el
texto según consultas nativas y mantiene callbacks en las filas. Conservar las
tecnologías bloqueadas para poder explicar sus requisitos. El color y un coste
visible no permiten inferir por sí solos que el jugador puede pagar.

## La cola y el límite del SDK actual

El SDK local declara `Research` y `ResearchItem` de forma adelantada, pero no aporta
sus definiciones. La DLL instalada sí exporta, entre otras, `canPayCosts`,
`checkRequirements_andQueue`, `isInQueue`, `hasPaidFor` y `getResearchDeskLevel`.
La búsqueda de cuatro de estas consultas en la biblioteca de importación local
no encontró sus símbolos: **que estén en la DLL no basta para compilar una llamada
normal con este SDK**.

La primera ruta debe ser la UI y los callbacks que ya están declarados. Si hace
falta una consulta adicional para verbalizar el estado, resolver exclusivamente la
exportación necesaria con una firma comprobada y fallo seguro cuando no exista.
No inventar el tamaño de `ResearchItem`, recorrer su deque mediante offsets ni
ampliar el SDK a partir del nombre de una función. La pureza y el contrato de cada
consulta nueva deben verificarse antes de usarla como lectura.

La cola es una `ReorderableList`, con celdas reutilizadas. `TechItemViewData` ofrece
texto, progreso y un callback de retirada; `researchRemoved` aplica la retirada
nativa y refresca. Hay que identificar el callback completo de retirada y resolver
de nuevo la fila inmediatamente antes de usarlo. No conservar `ResearchItem*`,
`TechItemViewData*` ni widgets de celdas entre actualizaciones, y no identificar
investigaciones solo por el nombre: dos registros pueden tener la misma etiqueta.

La reordenación tiene `eventValidate`, `eventReordered` y callbacks de arrastre.
`researchValidateOrder(a,b,result)` examina las dependencias ante el intercambio de
dos posiciones. **Validar o emitir `eventReordered` no realiza necesariamente el
movimiento**. Hay que verificar y ejecutar la secuencia nativa completa de arrastre
o el delegate que la implementa; las plantillas `ReorderableList` no tienen
exportaciones encontradas en esta DLL. Confirmar después el orden real. No escribir
el deque directamente ni permitir colocar una dependencia detrás de quien la necesita.

Otro detalle observado: `refreshResearchList` no es una consulta pura. Recorre la
cola y puede retirar elementos al reevaluar requisitos, además de reconstruir los
controles. No llamarlo cada fotograma desde el lector ni conservar un enumerador
o botón después de un callback que lo invoque. Respetar el flujo nativo y volver a
resolver todo tras cambios de categoría, altas, bajas o movimiento.

## Orden de implementación y verificación

1. Añadir `ResearchAccess` integrado en el HUD y sus resets: apertura nativa con T,
   detección de Research ya visible, título/aviso, cierre sincronizado y propiedad
   modal. Resolver la entrada antes de los manejadores del mundo. Invalidar widgets
   con `IUnlinkWidget` o resolverlos de nuevo desde una raíz vigente.
2. Categorías y tecnologías: selección visual, listas desplazables, foco por `id`,
   lectura breve, descripción diferida correcta y lectura de requisitos. Registrar
   tipo, nombre, caption, posición, sección, identidad, visibilidad y estado observado.
3. Añadir y retirar mediante callbacks nativos, con barrera de tecla, manejo de
   rechazo y comprobación del resultado. Leer toda la cola, incluso fuera de pantalla.
4. Reordenación por teclado con validación de dependencias y resultado comprobado.
   Esta ruta y la identidad estable de las filas de cola necesitan una prueba
   específica de integración; la cabecera por sí sola no las demuestra.

La captura actual permite preparar pruebas de apertura, lectura sin mesa,
categorías, descripción, rechazo y cierre. Para verificar altas que progresen,
costes y reordenación se necesita una partida con mesa propia, materiales y acceso
al trabajo de investigación. La construcción accesible de una mesa no se presume
resuelta por este menú ni se da por probada usando el ratón.

Verificación técnica: comprobar eventos y ABI de las partes utilizadas; ejecutar
pruebas temporales sobre el código real con límites del juego simulados para errores,
teclas y cambios de árbol; compilar Release x64 v100 /W4 /WX. Instalar únicamente
por `tools/dev-install.ps1`, preservando CFG, partidas, favoritos y archivos externos.

Verificación con NVDA y ventana visible: T pulsada/mantenida, ventana previa,
Mayús+T, categorías vacías y extensas, dos tecnologías con el mismo nombre,
descripción tras mover rápido el foco, coste insuficiente, requisitos pendientes,
tecnología ya en cola, altas/bajas, dependencias al reordenar, cola larga,
ambas pausas, T/Retroceso/X/Escape, cambio de pestaña, Alt+Tab, carga y HUD rehecho.
Confirmar que voz y controles corresponden a la misma ventana y que vuelven la
exploración y los favoritos al salir. La investigación estática no acredita esto.

## Evidencia reproducible

Cabeceras: `deps/KenshiLib_Examples_deps/KenshiLib/Include/kenshi/gui/ManagementScreen.h`,
`MainBarGUI.h`, `DataPanelLine.h`, `DatapanelGUI.h` y las de MyGUI `ListBox`, `ItemBox`
y `BaseItemBox`. Checkout de dependencias: `b566d74bf3d74629cc2fb632a97595b8202993f1`.
Patrones del mod: `Hud`, `Keys`, `Pack`, `Panels`, `Modal`, `GameplayInput`, `SaveLoad`.
Referencia local anterior: `reference/ui-map/screens.md`, contrastada con el XML
instalado; su orden de lectura no sustituye el orden real de las pestañas.

Los siguientes son **RVA del ejecutable examinado**, obtenidos mediante los thunks
de exportación y la tabla instalada `RE_Kenshi/RVAs/Steam_1.0.65.br`. Sirven para
repetir el análisis; no deben fijarse como direcciones de llamada en el mod:

| Función | RVA |
|---|---|
| `MainBarGUI::toggleTechWindow` | `0x720390` |
| `ManagementScreen::setVisible` | `0x49b780` |
| `ManagementScreen::refreshResearchList` | `0x499a30` |
| `ManagementScreen::refreshResearchListDescription` | `0x495370` |
| `ManagementScreen::researchTypeSelect` | `0x49ab50` |
| `ManagementScreen::mouseOverCallback` | `0x48cdb0` |
| `ManagementScreen::addButtonPress` | `0x496c30` |
| `ManagementScreen::researchRemoved` | `0x499fc0` |
| `ManagementScreen::researchValidateOrder` | `0x49e890` |

SHA-256 de los archivos leídos, bajo la carpeta Steam de Kenshi:

```text
RE_Kenshi/Kenshi_x64.exe
504B362CDE850D56AFB1CEA6F5B7B0EE014D9DD7B47E188599D91C804502CD3E
KenshiLib.dll
5B6240622D06801DC39896E385EFB834B8E1FE2FCDF86067D071AE7A04F6C83B
data/gui/layout/Kenshi_OverviewWindow.layout
8C971C3A61703F69A152E75DDB44E48096AE2C04BD3BC506CC7C4D5FC1A705C7
```

Consulta pública complementaria: la [documentación del autor de KenshiLib](https://github.com/BFrizzleFoShizzle/KenshiLib)
exige conservar el hilo de UI para MyGUI y usar su sistema de hooks. La
[cabecera pública de MainBarGUI](https://github.com/BFrizzleFoShizzle/KenshiLib/blob/RE_Kenshi_mods/Include/kenshi/gui/MainBarGUI.h)
también declara `toggleTechWindow`. Su efecto diferido se comprobó en el ejecutable
local, no se dedujo del nombre. Los detalles de Research de esta nota proceden de
las fuentes locales indicadas, no de una guía de juego ni de OCR.
