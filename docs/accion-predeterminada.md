# Intro: acción nativa del clic derecho normal

## Alt+Intro: robo nativo; G: movimiento, 21 de septiembre de 2026

Los objetos soltados desde Pack pueden conservar un `properOwner` ajeno. El log
real mostró 15 intentos sobre esos objetos y los 15 produjeron tarea 29,
movimiento, incluso a siete centímetros; ninguna solicitud llegó a tarea 3,
recogida. El ejecutable confirma que `itemSelected` exige `InputHandler::highlight`
para atravesar esa protección y muestra «Hold down the ALT key to steal items».

Alt+Intro y Alt+Intro numérico ejecutan ahora el equivalente nativo de Alt+clic
derecho: `DefaultAction::Release` presta `alt` y `highlight` solo durante el
callback original y los restaura por RAII. No cambia la propiedad ni llama
directamente a `pickupItem`. G ocupa la ruta anterior de Go to. La migración en
memoria mueve solo el valor histórico exacto de `key_sonar_go_to`; las demás
personalizaciones se conservan. Nueva clave `key_sonar_steal`.

El contrato se comparte entre sonar integrado, Alt+A, objetos del explorador y
favoritos. Intro y Mayús+Intro permanecen iguales; Ctrl+Intro sigue abriendo el
menú contextual. Evidencia y análisis nativo:
[recogida-objetos-soltados.md](recogida-objetos-soltados.md). 171 comprobaciones
por idioma de acción y 18 predeterminadas, 21 personalizadas y 18 de migración
de teclado pasan con frontera simulada. Release x64 v100 `/W4 /WX` sin errores
ni avisos e instalada mediante dev-install; DLL compilada/instalada SHA-256
`08D3AD545F3C014400E07F4311FFEC9D70B03A7B9EAB924C3BD3F4A250D614A4`.
El log real 05:21–05:33 confirma G como tarea 29 y Alt+Intro como tarea 3 sobre
el mismo objeto; el recuento del sonar baja solo tras Alt+Intro. También confirma
la recogida con Alt+Intro de un objeto que acababa de soltarse desde el inventario.
Sin excepciones ni fallos de acción o Tolk. Pendiente confirmación auditiva
explícita y las rutas Alt+A, explorador y favoritos.

## Mayús+Intro: trabajos permanentes, 20 de septiembre de 2026

Mayús+Intro entrega al mismo productor nativo que Intro un flanco de clic derecho
con `InputHandler::shift=true`. Kenshi conserva la decisión: una acción compatible
puede añadirse a la lista de Jobs, un movimiento puede encolarse y una acción no
admitida puede rechazarse. El mod no crea ni escribe tareas permanentes directamente.

La prueba real descubrió que el alta permanente no atraviesa siempre
`Character::addOrder`: la mesa de investigación pasó de cero a un Job, pero el
observador anunció erróneamente que no había orden. Mayús+Intro fotografía ahora
los `getPermajobData` de todos los personajes seleccionados antes y después del
callback. Cada identidad nueva se lee mediante los getters nativos de `Tasker` y
se anuncia con acción y sujeto. Las repeticiones iguales de una selección múltiple
se dicen una vez. Si Kenshi no añade un Job ni emite una orden puntual, se conserva
el rechazo anterior.

La combinación sirve en el sonar integrado, Alt+A, los objetos retenidos por el
explorador y los favoritos. Alt+Intro continúa limpiando modificadores para solicitar
solo Go to. Ctrl+Intro conserva la apertura del menú sostenido; dentro de ese menú,
Mayús+Intro confirma la fila con Shift prestado y permite asignar también acciones no
predeterminadas. Intro sin modificadores conserva la orden puntual.

`Release` y `ContextAccess::Modifiers` restauran todos los estados anteriores incluso
ante excepción o carga. Solo Shift solicitado alcanza el callback: Ctrl, Alt,
highlight y el botón sostenido permanecen desactivados. El log registra el Shift del
flanco y el que recibe cada `Character::addOrder`.

La frontera simulada pasa 167 comprobaciones por idioma de acción predeterminada y
129 por idioma del menú contextual. Incluye Intro, Mayús+Intro, Alt+Intro, Intro
numérico, selección, alta permanente sin `addOrder`, nombre nativo, acción de menú,
restauración, excepción y carga. El jugador confirma de oído el anuncio corregido.
Log 21:41:44: Mayús+Intro sobre «Depósito: Cobre», un Job permanente añadido y Tolk
acepta la voz; Mayús+J muestra después «Acarreando: Depósito: Cobre» como segunda fila
de shu-shu, conservando «Manejando una máquina: Recurso de Cobre». No hay errores,
excepciones ni fallos de voz en la sesión revisada. Release x64
v100 `/W4 /WX` compilada y enlazada con cero errores y advertencias e instalada con
`dev-install`. DLL compilada/instalada SHA-256
`E5BEEC17B010D63EB78D49622447B4277010A2A8D36DC2F1D2AC2334FB1D4A02`; español
compilado/instalado `C732DAEC3B1B0764B5C3F9C4EB1B4B60C49A038D341A9CC84E9BA0BEF6D8A2E4`.
La sesión no acredita selección múltiple, una fila concreta de Ctrl+Intro, repetición
sobre un trabajo ya asignado ni rechazo nativo.

15 de septiembre de 2026. El jugador confirma que la acción predeterminada funciona.
El jugador confirma el funcionamiento tras corregir el cierre del lector de nombres y autoriza el commit. La confirmación no detalla cada escenario por separado; las notas siguientes conservan el historial de pruebas y diagnóstico.

## Cierre del 15 de septiembre, 01:40:29

El volcado `crashDump1.0.65_x64.dmp` registra `0xc0000005`, lectura de la
dirección cero en `WalkingThroughTheBlack.dll+0xb0492`, `Text::StripMarkup`,
línea 35. La última solicitud del log es Intro sobre Esclavo Débil, tarea 5
(`FOCUSED_MELEE_ATTACK`) y cuatro seleccionados. El fallo aparece al leer el nombre después
del despacho nativo, antes del anuncio. La sesión también registra nueve
fallos de lectura del nombre al recoger objetos, sin nombre nativo anunciado.

La causa está en el acceso directo a `TaskData::description` añadido en esta
revisión: con el SDK/v100, el compilador lo sitúa en `+0x128`. El ejecutable
Steam 1.0.65 lo almacena en `+0x138`. Lo confirman tanto la descompilación de
la DLL que falló (`TaskText::Read`, `+0xaaf82`, suma `0x128`) como una consulta
`offsetof` compilada con los encabezados y opciones reales. El getter nativo
`Tasker::getDescription` (`0x506120`) suma `0x138` al puntero de TaskData.
La diferencia hace interpretar campos ajenos como un `std::string`; en este
cierre su supuesto puntero era nulo. Un `catch (...)` con `/EHsc` no corrige
un acceso inválido a memoria.
La memoria incluida en el volcado contiene la cadena correcta en `0x761d62b8`:
«Atacando objetivo», 17 bytes y capacidad 31. El lector erróneo recibió
`0x761d62a8`, dieciséis bytes antes. Esto confirma la diferencia sobre el
objeto concreto del cierre, además del código compilado.

Se elimina la lectura directa de campos TaskData para obtener el nombre.
La cola se lee mediante `getTaskData` (guarda nula), `Tasker::key` y
`Tasker::getDescription`. La alternativa del objetivo actual exige tarea y
sujeto coincidentes y usa `AITaskSytem::getCurrentGoalString`, como Watcher.
Los accesores nativos de clave se contrastaron en `0x268540` y `0x268560`.
Se conservan el despacho único, los avisos de solicitud, Intro, Alt+Intro y
Ctrl+Intro. No se cambia el SDK ni se introduce otro desplazamiento manual.

Las pruebas anteriores simulaban el campo de descripción con una disposición
incorrecta y no detectaban este defecto. La frontera revisada separa el campo
erróneo del resultado del getter nativo. La versión anterior falla la lectura
de recogida en ambos idiomas; la corregida pasa 163 comprobaciones por idioma,
incluidas la alternativa nativa del objetivo actual, identidad, nulos,
duplicación de grupo, restauración y cargas. La consulta ABI confirma
`TaskData::key=0x44`, `description=0x128`, `Tasker::subject=0x10` y
`taskData=0x70` en el SDK. La partida real debe validar aún el anuncio y la
ausencia del cierre. Evidencias preservadas en `build/crash-20260915`.

Corrección compilada en Release x64 v100 /W4 /WX, sin errores ni advertencias
(`build/crash-20260915/release-build.log`, 4 min 58 s), e instalada mediante
`tools/dev-install.ps1`. La DLL final llama al getter nativo de descripción y
al de objetivo actual, comprobado también en el binario enlazado. DLL instalada:
`A737D57071FE7CB32BA3D3726CA2635DEF0375D5D4C58856A2BF7CC5B9B0A991`.
Español instalado sin cambios, coincidente con el repositorio. Los 92 archivos
protegidos de la instantánea anterior a esta instalación conservan sus hashes.
Pendiente repetir con NVDA Intro sobre el enemigo y la recogida de objetos;
sin commit hasta confirmación del jugador.

## Revisión: nombre de la acción y Alt+Intro

El log del 15 de septiembre, a las 01:02:27 y 01:08:46, muestra solicitudes
de tarea 25 (`FIRST_AID_ORDER`) sobre Edden y Paul. El anuncio genérico ocultaba
esa información. Ahora, después de delegar `Character::addOrder`, se consulta
la cola nativa del ejecutor y, como segunda fuente, su objetivo actual. Solo
se acepta un nombre si coinciden el tipo de tarea y la identidad completa del
sujeto. `TaskText` copia `TaskData::description`, la descripción traducida que
Kenshi utiliza para mostrar la tarea. No se construyen menús para obtener texto
ni se espera a que cambie la tarea anterior al reanudar la partida.

Se anuncia «{acción} requested: {objetivo}», traducible mediante L10n, sin
afirmar finalización. El nombre del sujeto se copia antes del callback: una
cama ocupada puede redirigir la orden a su ocupante. Una acción idéntica para
el mismo objetivo se anuncia una vez por pulsación aunque tenga varios
ejecutores. Si falta una descripción coincidente, se informa del número de
orden y de la ausencia de nombre; nunca se reutiliza el nombre de otra tarea.

Alt+Intro solicita **Go to**, también con Intro numérico. Sirve al sonar vivo,
Alt+A, favoritos y objetos del explorador. El terreno del explorador sigue
aceptando Intro y ahora también Alt+Intro. El menú contextual abierto conserva
Intro para activar una opción; Alt+Intro no la activa. La asignación nueva es
`key_sonar_go_to = alt+return, alt+numpadenter`; los CFG existentes se conservan
y reciben el valor predeterminado desde Config. Ctrl+Intro conserva el menú
sostenido. Se reutilizan Navigation, el punto de acceso y los interiores nativos.
El préstamo de modificadores evita convertir el movimiento en trabajo permanente
si se mantiene Mayús o se configura un atajo con esa tecla.

Contratos de solo lectura contrastados en Steam 1.0.65: `OrdersReceiver::addOrder`
(`0x5078f0`) crea e inserta la tarea sincrónicamente; `getFirstOrder` (`0x507280`)
usa `orders` en `+0x38`; `Tasker::getDescription` (`0x506120`) devuelve la
descripción de TaskData en `+0x138`. `TaskMatch::operator=(int)` reinicia la
estructura y no sirve para consultar una tarea por ID: no se utiliza.

Pruebas temporales de esta revisión: 156 comprobaciones por idioma del código
real de DefaultAction, TaskText y el puente del sonar; 21 de Keys/Config reales
con teclas normales, numéricas, combinaciones y reasignación; 36 del despacho
real de movimiento con todas las combinaciones de modificadores y excepción.
Regresiones: 127 por idioma del menú contextual y 2.176 de inventarios entre
ambos idiomas. La frontera de Kenshi es simulada; falta escuchar los nombres
nativos y comprobar Alt+Intro en una partida. Las notas siguientes documentan
la implementación y verificación anteriores.

Release x64 v100 /W4 /WX de esta revisión compilada y enlazada sin errores ni
advertencias (`build/default-label-goto-release.log`, 5 min 5 s). Instalada con
`tools/dev-install.ps1` después de que el jugador cerrara Kenshi. DLL y español
coinciden por SHA-256 con sus copias instaladas:

- DLL: `FCFD986C8C8BD3129F689062046EFE48686F0D4FCF81FE9A5A77686DF8D78CEF`.
- Español: `08138C6BB4DCB64D7513670AFCC49EBAC0A2B3C12428795A89B3997A41051D44`.

Los 92 archivos protegidos existentes tras la última sesión conservan sus
hashes; la instantánea se renovó después del guardado/cierre del jugador.
El CFG se conserva. Pendiente con NVDA: nombre hablado al recoger, trabajar,
curar e interactuar con puertas/muebles; Alt+Intro sobre esos mismos objetivos
y en favoritos/Alt+A/explorador; Ctrl+Intro sigue mostrando sus opciones.
Sin commit hasta la confirmación auditiva del jugador.

El sonar enviaba siempre `MOVE_CUS_ORDERED` al pulsar Intro. Por eso era posible
llegar a un objeto del suelo pero no recogerlo si su menú sostenido estaba vacío.
`Sonar::Order` pasa ahora por `DefaultAction::Request`. La misma ruta sirve al
sonar en el mundo, Alt+A, objetos del explorador y favoritos. Ctrl+Intro conserva
el menú contextual visible. El cursor de terreno del explorador sigue caminando.

## Qué decide el juego

No existe una lista fija de acciones por nombre de edificio u objeto. El clic
depende también de la selección, pertenencia, ocupación, heridas, sigilo y
restricciones de Kenshi. La implementación llama al productor nativo una sola
vez y no reconstruye esa decisión a partir del menú sostenido.

| Objetivo | Ruta y comportamiento del clic normal |
|---|---|
| Yacimiento de hierro/cobre y recursos de tipo edificio | `buildingSelected`: uso/extracción según la función y el estado nativos. Recoger la producción del inventario es una interacción distinta. |
| Bed, stool, sillas y otros muebles | Cama/cama de esqueletos: `USE_BED_ORDER`; sillas y taburetes: uso nativo del mueble. `buildingSelected` conserva ocupación y requisitos; puede redirigir la interacción al personaje que lo ocupa. No se fuerza dormir o sentarse sobre un mueble ocupado. |
| Objetos del suelo, combustibles, herramientas, armas, armaduras, ballestas | `itemSelected` y `pickupItem`: recogida por un miembro elegido por Kenshi. Los distintos tipos físicos se reconocen mediante `typeIsAnItem`, sin listas de nombres. Un combustible colocado como máquina/edificio sigue la ruta de edificios. |
| Objetos protegidos por propiedad | Se conserva el rechazo/aviso nativo y, cuando corresponde, la aproximación sin recoger. Intro no fuerza el modificador de robo. |
| Edificios en construcción o dañados | Las ramas nativas de construcción/reparación preceden al uso ordinario. |
| Casa-L y otras casas o estructuras sin interacción propia | Se pregunta al edificio; si devuelve «no gestionado», se solicita movimiento nativo hacia su punto de acceso. No se inventa un botón de uso ni se fuerza una puerta cerrada. |
| Puertas | `OPEN_DOOR` o `CLOSE_DOOR` según estado. `buildingSelected` consulta antes cierres/propiedad y conserva sus restricciones y mensajes; una puerta protegida puede producir solo aproximación. |
| Personaje propio | `characterSelected`: contempla muerte, primeros auxilios/reparación y estados de caída/carga. Un personaje sano puede no producir orden. |
| Aliado ajeno o neutral | La misma función contempla diálogo y estado físico; estar en una categoría del sonar no equivale a disponer siempre de Talk o Follow. Sin diálogo ni otra acción nativa, no se sustituye por Go to. |
| Enemigo | La misma función decide ataque, interacción con caídos y excepciones de diálogo/sigilo. No se impone Attack a todos los estados del objetivo. |

La [guía inicial de la wiki](https://kenshi.fandom.com/wiki/Getting_Started)
distingue trabajar en un yacimiento de abrir su inventario para extraer el
material, y explica las interacciones adicionales del clic sostenido. La matriz
de despacho y las restricciones anteriores se contrastaron además con el
ejecutable instalado Steam 1.0.65; la wiki no sirve como contrato de ABI.

## Contratos nativos inspeccionados

Análisis de solo lectura de `RE_Kenshi/Kenshi_x64.exe`, símbolos de KenshiLib y
tabla Steam 1.0.65. El plugin usa las funciones importadas del SDK, sin fijar RVAs
en el código:

- `PlayerInterface::mouseScan`, RVA `0x7ff6b0`: selecciona las rutas de personaje,
  ítem y edificio. Personajes/ítems cuentan como gestionados incluso sin orden;
  edificios devuelven un booleano. Llama a `buildingSelected` con la posición del
  edificio y `interiorsVisible=false` en esta ruta.
- `characterSelected`, `0x7fa870`; `itemSelected`, `0x7fb8a0`;
  `buildingSelected`, `0x7fbb40`: la orden puntual usa `mRightUp` del
  **PlayerInterface** (`+0x2f3`), no un clic de MyGUI ni solo el estado de InputHandler.
- `pickupItem`, `0x7fa800`: despacha tarea 3 por
  `addTaskNearestSelectedCharacter`, conservando la exclusión nativa de animales.
- `getDefaultTask` virtual: Building base (`0x57b1b0`) devuelve movimiento;
  DoorStuff (`0x2adbc0`), abrir/cerrar; ProductionBuilding (`0x546300`),
  `OPERATE_MACHINERY`/`OPERATE_AUTOMATIC_MACHINERY`; StorageBuilding (`0x2ab390`)
  y FurnaceBuilding (`0x2adec0`), saqueo; TurretBuilding (`0x4401b0`),
  `USE_TURRET`. UseableStuff (`0x2991f0`) distingue camas/camas de esqueletos
  (`USE_BED_ORDER`, 258), entrenamiento, jaulas, hornos de cadáveres,
  mesas y uso general, además de propiedad/cierres. Se deja ese despacho
  virtual dentro del productor original: no se llama siempre a la versión base.
- `playerMove`, `0x7f9cb0`: el movimiento sin Mayús pasa por
  `addOrderSelectedCharacters`. La aproximación sin interacción usa
  `getPositionForWaypoint` y la resolución de interiores compartida de Navigation;
  no se fabrica un impacto de ratón sobre un edificio fuera de la cámara.
- `Character::addOrder`, `0x5d1640`: punto común de observación, incluyendo las
  ramas que llaman directamente desde `characterSelected`. El hook conserva
  todos los argumentos y llama al original una vez. Registra una **solicitud**;
  el original todavía puede rechazarla mediante `checkPlayerOrderForProblems`.

El préstamo sincrónico pone `mRightUp=true`, los otros tres flancos de
PlayerInterface a false, conserva exclusivamente el Shift solicitado y limpia
Ctrl/Alt/highlight/mRight de InputHandler.
Restaura los valores incluso con excepción; una carga anidada restaura antes de
invalidar el mundo. No envía eventos al sistema ni mantiene botones pulsados.
El contexto del observador es local al hilo, por lo que las órdenes de IA de
otros hilos no se atribuyen a Intro. Los callbacks pueden reconstruir el sonar:
nombre y handle se copian antes de entrar. No se utiliza `hand::operator==`.

Navigation abandona el seguimiento previo cuando se solicita otra orden y solo
vigila llegada para el movimiento explícito nativo sin sujeto. Llegar cerca de
una mina o cama no se anuncia como haber terminado su acción. Si Kenshi no emite
orden, se informa de ello sin enviar otra por sustitución.

## Inventarios y voz

Las solicitudes nativas de saqueo dejan un observador sin pausa, teclado ni
widgets prestados. Loot solo adopta la pareja cuando Kenshi ya ha abierto ambos
inventarios visibles, con propietarios/pareja coincidentes y sin intercambio
monetario. No reenvía la orden ni solicita otra apertura. Conserva al ejecutor
nativo aunque no sea el personaje principal; un cambio del principal invalida
la observación. Una pareja nativa de saqueo ya verificada puede corresponder a
un personaje despierto. La apertura accesible manual mantiene su restricción a
caídos. Se conservan los callbacks de transferencia, distancia, robo, espacio y
recibos existentes.

Los avisos nuevos se traducen con `default.requested`, `default.no_order` y
`default.unavailable`. Se encolan para conservar los avisos nativos emitidos por
la misma pulsación. «Solicitada» no afirma que se haya recogido un objeto,
iniciado una conversación o completado un trabajo. El log registra objetivo,
tipo físico, destinatario, tarea, sujeto y modificadores de cada solicitud.
Los tres avisos de distancia de Loot/resource indican ahora acercarse mediante
el cursor de terreno del explorador. Se verificaron las seis claves inglesas y
españolas afectadas y sus parámetros.

## Verificación

Pruebas temporales en `build/default-check`, `build/context-check` y
`build/loot-pickup-check`, sin añadir infraestructura de pruebas al producto.
134 comprobaciones por idioma del código real de DefaultAction y el puente
de Intro del sonar; 127 por idioma del menú sostenido; 2.176 de inventarios
incluyendo ambos idiomas. Frontera nativa simulada: comprueban encaminamiento,
modificadores, restauración, reentrada, carga anidada, no duplicación,
selección múltiple y adopción de la pareja real sin reabrirla. No ejecutan
los productores ni tareas dentro de Kenshi.

Release x64 v100 /W4 /WX compilada y enlazada con cero errores y advertencias
(`build/default-action-release-build.log`, 4 min 54 s). Instalada mediante
`tools/dev-install.ps1`; las copias instaladas coinciden por SHA-256:

- DLL: `438F8428B090643D8737C085FA09172B42E9E877D54792AC75638A0A44D36431`.
- Español: `32E86617E5693513CC067E778462FFCEB7A9E32E4A9B06996C3BAA0D8857D15D`.

Los 104 archivos protegidos conservan sus hashes, incluidas partidas y
preferencias. El instalador conservó el CFG del jugador. No se ha ejecutado
esta versión en una partida durante esta revisión.
Pendiente con NVDA: Intro sobre objeto del suelo (incluidos armas/herramientas),
yacimiento, cama y taburete libres/ocupados, Casa-L y puertas en distintos
estados; personajes propios heridos/sanos, neutrales con/sin diálogo y enemigos
despiertos/caídos. Comprobar recogida/extracción reales, inventario de saqueo,
selección múltiple, pausas y conservación del menú Ctrl+Intro. Sin commit hasta
la confirmación auditiva indicada en AGENTS.md.
