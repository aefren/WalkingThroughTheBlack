# Ventana de M: accesibilidad de Facción e IA

## Confirmación del jugador y revisión del log (14 sep 2026)

El jugador confirma que funciona bien y autoriza el commit si el log no contiene
errores. Revisadas las 528 líneas de la sesión 14:17:11–14:23:46: sin excepciones,
errores, fallos de voz ni rechazos registrados; 111 salidas Tolk devuelven true.
M abre Mapa y permite recorrer las siete pestañas. Facción muestra dos relaciones
(-10 y 0), el nombre propio y el encabezado de próximos eventos. A las 14:22:41
se envía el nombre `fumekes` con `apply 1`; no se documenta su persistencia tras cargar.
IA enumera las nueve casillas y Follow Formation en orden visual. Squads se abre
a las 14:23:25 y regresa al selector a las 14:23:26. Hay cuatro cierres de sesión;
los cierres nativos finales devuelven los controles y reanudan los radares.

La prueba no registra cambios de casillas/formación, contratos activos, entrada
en el contenido de Research, accesos directos T/Mayús+S ni guardar/cargar después
de editar. Se conservan esos límites; la confirmación general no los prueba por
separado. Copia local revisada: `build/management-check/player-validation.log`.

## Implementación del 14 de septiembre de 2026 (historial)

Implementada y confirmada por el jugador; alcance de la prueba arriba. El
historial de investigación que sigue conserva las fuentes y los contratos nativos.

Release x64 v100 compilada/enlazada con /W4 /WX, sin errores ni avisos, e instalada
mediante `tools/dev-install.ps1`. La DLL importa MSVCP100/MSVCR100 y KenshiLib.
DLL y traducción instalada coinciden por SHA-256; los 116 archivos protegidos
registrados antes de instalar conservan sus hashes, incluidas partidas y CFG.
El instalador conservó la configuración existente y la habilitación en mods.cfg.
No se ha abierto Kenshi durante esta implementación ni se ha hecho commit.

- DLL: `88CCEEAE0A35ABBDDC572F4B9DF512C86804CF5CF7A182629FE35C80BA133598`.
- Español: `1B7F8B86E8926C3D9C36301A8CC14024585C1A64DB7186B0D3B8EEABEA12A492`.
- Evidencia local: `build/management-build-final.log`, `build/management-install.log`
  y `build/management-check/protected-before.xml`.

### Uso

- **M** abre la ventana original en Mapa y el selector hablado de pestañas juntos.
  Izquierda/derecha o Re/Av Pág cambian la pestaña visible; Intro entra en su contenido.
  M cierra la ventana y la navegación hablada. Retroceso cierra desde el selector.
- **Facción:** izquierda/derecha alternan Relaciones, Nombre de tu facción y
  Contratos activos/próximos eventos. Arriba/abajo recorren las filas en orden visual.
  Intro sobre el nombre abre el editor nativo con el texto seleccionado: Intro
  confirma y Escape cancela. Durante la edición M escribe la letra y Retroceso
  borra texto. Los nombres repetidos los rechaza el propietario nativo.
- **IA:** arriba/abajo recorren las nueve casillas y Follow Formation. Intro
  alterna una casilla; D lee la descripción nativa. En formación, Intro abre
  las opciones, arriba/abajo elige e Intro aplica; Retroceso cancela la elección.
  Son ajustes generales de la facción, guardados por Kenshi con la partida.
- **Research y Squads:** Intro abre la navegación ya existente. Retroceso, desde
  su nivel principal, vuelve al selector manteniendo visible la ventana. Sus
  submenús conservan sus cancelaciones previas. **T y Mayús+S** siguen abriendo
  directamente esas pestañas; al cerrarlas se cierra también la ventana.
- Retroceso desde Facción o IA vuelve al selector. F1/numérico 5 repite la fila
  o la guía; Inicio vuelve a la guía y Fin va a la última fila. Se respetan las
  asignaciones del mod; el acceso nuevo se configura con `key_map` (M por defecto).

Mapa geográfico, Fabricación y Diálogo se pueden seleccionar visualmente, pero
su contenido todavía no está adaptado. La voz lo indica. Las relaciones leen las
filas que el juego materializa; no descubren facciones ocultas. Contratos/eventos
leen la información global del jugador. Si aparece Manage Contract se invoca su
callback nativo y solo se anuncia la solicitud: el callback comprobado en esta
versión no implementa una renovación funcional.

### Contrato implementado

`MapAccess` es el único propietario de la sesión Modal. Resuelve las pestañas por
identidad de widget; IA se identifica por AIOptions y AIToolTip dentro del mismo
TabItem. Abre/cambia mediante `ManagementScreen::setVisible(true, índice)` y exige
visibilidad heredada e índice seleccionado correctos antes de anunciar la apertura.
No cambia captions, layouts ni `controls.cfg`. Reserva la tecla de apertura solo
en la tabla de controles viva, como Research/Squads, evitando el toggle paralelo.

Los módulos ResearchAccess y SquadAccess admiten propiedad prestada: al salir no
cierran la ventana ni liberan la pausa del coordinador. Observar una pestaña visible
no abre por sí solo su sesión accesible. Los accesos directos pasan por el mismo
coordinador y conservan su cierre. Hay barreras para teclas mantenidas, pérdida de
foco, confirmaciones nativas, destrucción de widgets, cambio externo de pestaña,
reconstrucción de HUD y cargas anidadas.

Las filas se copian como texto/identidades, se ordenan por posición visual y se
reconsultan antes de activar. Las casillas usan `notifyToggleCheck`; la formación
usa los valores nativos de cada opción y `selectionChange`, con lectura posterior
del valor aplicado. Cambios de identidad, etiquetas, opciones o valor desde la
lectura anterior cancelan la acción. El desplazamiento visual utiliza el ScrollView
nativo; no se retienen punteros a filas entre fotogramas.

La edición del nombre presta temporalmente los cuatro eventos nativos de cambio,
aceptación, entrada y salida de foco. Mueve el foco mientras siguen prestados,
los restaura y llama una sola vez a `notifyEditTextChange` al confirmar. Así se
evitan escrituras por cada letra y que `loseFocus` reactive los controles del mundo.
Se verifican raíz, pestaña, editor, facción propia y nombre anterior. Al cancelar
se restaura el nombre actual sin confirmar una operación.

### Comprobaciones y límite de evidencia

Las pruebas temporales de `build/management-check` ejecutan el MapAccess real con
una interfaz nativa simulada, Keys/Modal/GameplayInput/Config/L10n/Ring reales y
Research/Squads sustituidos en esa frontera. Los módulos reales se comprueban por
separado en `build/research-check` y `build/squad-check`, incluidas apertura
prestada, retorno y conservación de la sesión principal. Esto no verifica el ABI
en ejecución, los widgets del juego ni la salida de NVDA. La referencia nativa es
el ejecutable Steam 1.0.65 documentado abajo.

Resultados: 92 comprobaciones del coordinador por idioma, 122 de SquadAccess por
idioma y 200 de ResearchAccess en total entre inglés y español, todas correctas.
Las 28 claves nuevas tienen traducción y parámetros coincidentes. Los escenarios
comprueban apertura nativa, pestañas, pausa, edición con eventos prestados, valores
de formación distintos de sus índices, cambios externos de identidad/valor,
controles deshabilitados, rechazo nativo y limpieza de sesión. Los 200 casos de
Research se ejecutaron dos veces por el lanzador; no se cuentan como 400 distintos.

Prueba pendiente en juego: abrir M y comprobar la ventana; recorrer hasta Facción,
leer relaciones y contratos, editar/cancelar el nombre; pasar a IA, leer D,
alternar/restaurar una casilla y cambiar/cancelar formación; entrar y salir de
Research/Squads desde M; repetir T y Mayús+S; cerrar con M y Retroceso y comprobar
los controles y la pausa. Guardar/cargar después de un cambio debe comprobar la
persistencia nativa. Sin commit hasta validación del jugador.

## Investigación previa (solo lectura)

14 de septiembre de 2026. Investigación de solo lectura del juego instalado y del
código del mod. **No hay implementación nueva, compilación, instalación ni prueba
con NVDA en esta investigación.** Los cambios pendientes de Research y V que ya
existían en el repositorio se conservan.

## Resultado y recomendación

Facción e IA tienen controles nativos aprovechables para lectura y operación por
teclado. Recomiendo una entrada común con M y conservar T y Mayús+S como accesos
directos a Research y Squads. Los dos módulos ya abren pestañas de la misma ventana
de Kenshi: integrarlos requiere coordinar sesión, foco y teclado; no duplicar sus
funciones.

El primer paso debe hacer alcanzables las pestañas desde M. Después se pueden
adaptar IA y Facción desde esa entrada. No hace falta terminar la navegación por
el mapa geográfico para llegar a ellas, pero la voz debe distinguir entre poder
elegir una pestaña y tener su contenido adaptado.

La captura adjunta muestra el mundo pausado y el botón MAPA del HUD; **no muestra
la ventana de M abierta**. Los contenidos descritos aquí proceden del layout,
las cabeceras y el ejecutable instalado, no de supuestas observaciones de esa
captura. No se han consultado los valores de IA ni los contratos de la partida
actual.

## La ventana compartida

`ManagementScreen` utiliza `Kenshi_OverviewWindow.layout`. El orden instalado es:

| Índice observado | Pestaña | Identidad nativa |
|---|---|---|
| 0 | Mapa | `MapTab` |
| 1 | Facción | `FactionTab` |
| 2 | Investigación | `ResearchTab` |
| 3 | Fabricación | `CraftTab` |
| 4 | Escuadrones | `SquadsTab` |
| 5 | Diálogo | `MessagesTab` |
| 6 | IA | TabItem sin nombre, contiene `AIOptions` y `AIToolTip` |

**No existe un widget llamado `AITab` en este layout.** Para localizar IA se debe
resolver `AIOptions`, subir hasta su TabItem y comprobar que pertenece a
`TabsMain`, con `AIToolTip` dentro de la misma pestaña. Los índices anteriores son
evidencia de esta instalación, no identificadores que deban fijarse en el mod.
Los captions traducidos sirven para hablar, no para identificar controles.

`controls.cfg` conserva `toggle_map=M` y `toggle_research=T`.
`MainBarGUI::toggleMapWindow` escribe 0 en una solicitud pendiente del MainBar
(`+0xd0`); su retorno no confirma que la ventana esté abierta.
`ManagementScreen::setVisible(true, índice)` muestra el contenedor, selecciona la
pestaña y llama a `tabCallback`. Este callback actualiza el contenido específico:
Facción llama a `FactionsScreen::refresh`, IA a `refreshAI`, Research a sus
refrescos de lista/tasa y Squads a `refreshSquads`.

Por tanto, seleccionar solo el índice visual no sustituye esa ruta. La futura
apertura debe comprobar ventana visible, TabItem seleccionado y controles
pertenecientes a la raíz vigente antes de anunciar éxito. El callback de cambio
de pestaña no debe ejecutarse dos veces por una misma pulsación.

## Facción

### Relaciones

La mitad izquierda es `RelationsPanel`, un ScrollView con filas construidas por
`FactionsScreen`. Cada `FactionRelationsLine` tiene una facción, un valor nativo y
los textos `FactionName` y `FactionValue`; las barras representan visualmente la
relación. Se puede leer nombre y número con signo desde los captions, sin
interpretar colores ni calcular una relación alternativa.

`FactionsScreen::update` consulta las relaciones de la facción del jugador y
aplica `PlayerInterface::isFactionKnown`. También excluye `notARealFaction` y el
registro `GENERATION_TEMPLATE_FACTION`. La accesibilidad debe recorrer las filas
que materializa el juego, sin completar la lista con facciones desconocidas del
FCS. El comparador nativo ordena por nombre sin distinguir mayúsculas; conviene
leer las posiciones visuales finales y recordar la identidad, no la posición en
el `std::map<Faction*, ...>`.

Hay actualización periódica con temporizador de 2 segundos. `refresh` actualiza
el nombre propio, reinicia `selectedFaction` y pone ese temporizador a cero; no
construye por sí solo toda la lista de relaciones. La primera lectura necesita
esperar a su actualización nativa. Una lista todavía no preparada no equivale a
«no hay facciones conocidas». Pausa y primer fotograma requieren comprobación en
el juego.

Seleccionar una fila llama a `factionLineSelected`: obtiene la facción del dato
del widget, la guarda y refresca información. No es una orden diplomática.
`updateInfo` no utiliza `selectedFaction` para construir una ficha particular;
genera los contratos y eventos del jugador. No anunciar una supuesta descripción
de la facción enfocada que el juego no está ofreciendo.

### Nombre de la facción propia

`FactionNameText` es un EditBox. `refresh` lo rellena desde
`PlayerInterface::factionName`. La validación nativa comprueba si el nombre ya
existe, abre el mensaje correspondiente cuando hay colisión y, al aceptar,
actualiza tanto el nombre del jugador como el de su facción.

El constructor conecta la aceptación del EditBox y los eventos de foco.
`loseFocus` llama también a `notifyEditTextChange` y habilita el control nativo.
Consecuencia: no basta con prestar el foco a un editor genérico. Hay que impedir
la aceptación doble, definir cancelación de la edición y mantener la propiedad
de `GameplayInput` cuando el callback nativo devuelve los controles. Una pérdida
de foco o destrucción del HUD no debe aplicar un nombre parcial.

Propuesta: Intro sobre la fila del nombre abre edición con selección completa;
Intro entrega el texto una vez a la validación nativa; Retroceso cancela la
edición según el patrón de las pantallas existentes. Tras cualquier mensaje se
reconsulta el nombre real y se devuelve el foco a esa fila. Hay que probar
específicamente nombres duplicados, vacíos, acentos y cancelación.

### Información, contratos y eventos

`FactionInfoPanel` corresponde a `FactionsScreen::infoPanel`, un `DatapanelGUI`.
`updateInfo` introduce dos bloques nativos:

- Contratos activos: un productor nativo consulta sus entradas y añade los
  datos que cada contrato decide mostrar.
- Próximos eventos: `FactionManager::getCampaignGUIInfos(panel, 0, true)` delega
  en `FactionWarMgr::getGUIData`. El argumento `playeronly` está activado.

Leer los textos y valores actuales, en orden visual, conservando los tiempos y
estados que proporcione Kenshi. No calcular llegadas ni caducidades propias, ni
deducir «sin eventos» únicamente porque no se encontró texto durante el refresco.
Los encabezados no deben decidir la geometría de las secciones mediante una
comparación con su traducción.

**Existe además un botón condicional de contrato.** El productor en RVA
`0x491d60` llama a `setLineButton` con clave interna `Renew` y etiqueta traducible
`Manage Contract`, cuando la oferta nativa lo permite, y guarda el handle del
platoon en `DataPanelLine_Button::userData`.

Su callback instalado apunta a `0x48b6a0`: llama a un método virtual de la fila
en el slot `+0x60` para obtener su dato y retorna. La tabla nativa de
`DataPanelLine_Button` en `0x1704c08` resuelve ese slot, mediante el thunk
`0x2417c`, a `getUserData` (`0x707df0`), que solo copia el handle.
En ese callback no se observa
una renovación, un pago ni una apertura de diálogo. **La existencia del botón no
demuestra una gestión de contratos funcional.** Al implementar habrá que leerlo
y conservarlo alcanzable cuando aparezca, verificar su efecto real y anunciar
solo el resultado comprobado; nunca simular una renovación escribiendo el
contrato. Esta ruta queda pendiente de prueba con un contrato activo.

La adaptación necesita lectura de controles tipados, no solo
`Panels::ReadCurrent`, que recoge texto pero no convierte por sí mismo esos
botones en acciones. También necesita asociar cada botón a su contrato mediante
identidad completa y revalidarlo tras cada refresco.

Propuesta de secciones: Relaciones, Nombre de facción e Información. Esta última
permite recorrer contratos, eventos y sus controles nativos. D amplía la fila con
su descripción disponible; un panel vacío sigue siendo alcanzable.

## IA

### Controles realmente ofrecidos

`ManagementScreen::refreshAI` crea un `DatapanelGUI` en `AIOptions` y un
`ToolTipStatic` en `AIToolTip`. En llamadas posteriores refresca las filas
existentes. La construcción de Steam 1.0.65 ofrece estas nueve casillas y un
selector, en este orden de creación; la lectura final debe respetar la geometría
de los widgets:

| Etiqueta nativa | Significado del tooltip y vínculo comprobado |
|---|---|
| Ditch items | Depositar materiales sobrantes en almacenes cuando no hay otra tarea. `autoDitchItems`. |
| Sleep when injured | Ir a la cama al estar herido y sin otra tarea. `autoSleep`. |
| Sit when idle | Sentarse en sillas o bancos disponibles al estar ocioso en casa. `autoSit`. |
| Heal Allies | Incluir aliados de otras facciones al curar; requiere trabajo de médico. `healAllies`. |
| Help Allies | Ayudar en combate a personajes aliados atacados. `helpAllies`. |
| Rescue Allies | Incluir aliados de otras facciones al rescatar; requiere trabajo de rescate. `rescueAllies`. |
| Share Food | Compartir comida de mochilas entre miembros del escuadrón que estén al alcance. `shareFood`. |
| Feed Animals | Permitir alimentar a los animales. `feedAnimals`. |
| Shoot first, ask later | Los artilleros pueden disparar a objetivos neutrales considerados peligrosos sin esperar un ataque a la base. `shootFirst`. |
| Follow Formation | Formación al seguir a un líder: Random, Military y Caravan. |

Las nueve casillas apuntan a `PlayerInterface::aiOptions`, no al personaje
seleccionado. La formación apunta al entero `squad formation` del GameData de la
facción del jugador, no al escuadrón actualmente enfocado. Deben presentarse como
ajustes generales, conservando las condiciones particulares de cada opción.
Activar «curar aliados» no equivale a asignar el trabajo de médico.

La estructura del SDK contiene también `stayInBase` y `ejectEnemies`, pero
**refreshAI no crea controles para ellos en este ejecutable**. No añadirlos como
si fueran opciones de esta pestaña por el simple hecho de aparecer en una
cabecera. Tampoco confundir esta pantalla con los botones de comportamiento del
HUD ya cubiertos por `Behaviour`.

### Lectura y activación

La base reutilizable está en `Options::ReadLine`: distingue `DPL_CHECK` y
`DPL_DROPBOX`, etiqueta la casilla con su texto asociado y lee estado/valor del
control correcto. Es una función privada del módulo; habría que extraer la
lectura compartida o añadir una adaptación acotada, no asumir una API pública que
todavía no existe. `Panels::Description` permite consultar el tooltip del widget
y su client widget; debe verificarse su correspondencia con `AIToolTip` en juego.

Propuesta: arriba/abajo recorre las diez filas; cada casilla dice nombre y estado;
Intro la activa mediante el botón nativo y después se relee el estado. D lee la
explicación del juego. Intro en Formación abre sus tres opciones; arriba/abajo
elige, Intro aplica mediante el evento nativo y Retroceso cancela. Así se
reservan izquierda/derecha para las secciones de la interfaz y no se cambia la
formación al recorrerla para conocer sus alternativas.

El callback `DataPanelLine_CheckBox::notifyToggleCheck` invierte el estado del
botón, actualiza su `valuePtr` y notifica a su propietario. En el desplegable,
`selectionChange` toma el valor asociado a la opción y lo escribe en `valPtr`.
Cambiar solo el caption o el resaltado no aplica el ajuste. Usar los controles y
callbacks nativos, con relectura tras la llamada y sin conservar filas entre
pulsaciones. No llamar virtuales del SDK sin comprobar sus slots, dado el
antecedente de `hand::operator==`.

`AIOptions::save` y `load` incluyen las casillas y la formación. La persistencia
pertenece al guardado nativo de Kenshi: no crear un CFG paralelo del mod ni
guardar la partida por cambiar una casilla. La inspección demuestra la ruta de
serialización; falta comprobar guardar/cargar y el efecto de cada opción en una
partida real.

## Cómo integrarlo sin perder Research ni Squads

Hoy `ResearchAccess::Open` y `SquadAccess::Open` adquieren su propio `Modal` y
rechazan entrar si hay otro propietario. Ambos tienen foco, barreras de teclas y
cierre privados. Llamarlos desde un menú de M que ya posea `Modal` sería rechazado.
Cerrar y reabrir sesiones para cada pestaña también devolvería momentáneamente
pausa y controles.

La propuesta es un coordinador de `ManagementScreen` que posea una sola sesión
mientras la ventana esté abierta y permita adjuntar/desadjuntar el lector de cada
pestaña. Cada lector conserva sus filas, secciones y operaciones. Las rutas
directas T y Mayús+S usan el mismo coordinador y siguen entrando inmediatamente
en el contenido de sus respectivas pestañas.

La corrección pendiente de M/T debe conservarse: Research ya no se autoabre por
observar la ventana compartida y exige el índice seleccionado de `ResearchTab`.
SquadAccess aún conserva autoapertura por visibilidad en su Tick y no comprueba
explícitamente `getCurrentTab` en `Screen`. Al integrar, la decisión debe pasar al
coordinador y todos los lectores exigir la pestaña seleccionada real. No dar por
demostrado un fallo actual de Squads: esto identifica una condición que la
integración debe cubrir.

### Teclado propuesto, todavía no implementado

| Contexto / tecla | Acción |
|---|---|
| M desde el mundo | Abre la ventana nativa en Mapa y enfoca el selector hablado de pestañas. |
| Izquierda/derecha en el selector | Cambia de pestaña nativa y anuncia nombre, posición y disponibilidad de su contenido. |
| Intro en el selector | Entra en el contenido adaptado. |
| Arriba/abajo en contenido | Recorre filas; Inicio/Fin va a extremos. |
| Izquierda/derecha o Re/Av Pág en Research/Squads | Conserva sus secciones actuales. |
| Retroceso en contenido abierto desde M | Resuelve primero el submenú/edición; desde el nivel principal vuelve al selector. |
| M o Retroceso en el selector | Cierra y devuelve pausa y controles. M no cierra mientras se escribe en un EditBox. |
| T / Mayús+S desde el mundo | Conserva entrada directa en Research / Squads y su cierre directo habitual. |
| D / F1 o numérico 5 | Descripción / repetición del foco o guía, siguiendo los patrones existentes. |

Una combinación configurable como Ctrl+Tab/Ctrl+Mayús+Tab podría ofrecer salto
directo entre pestañas, pero no es necesaria para la primera implementación.
El selector evita robar izquierda/derecha a las secciones ya aprendidas.
Mapa, Fabricación y Diálogo deben anunciar su estado real de adaptación, permitir
seguir navegando y cerrar; esta investigación no los declara accesibles.

La apertura debe reservar temporalmente el comando nativo correspondiente y
evitar la doble respuesta OIS/MyGUI y las solicitudes pendientes del MainBar.
Respetar reasignaciones sin insertar entradas al consultar, sin modificar
`controls.cfg` ni sobrescribir el CFG del mod. La pérdida de foco, mensajes
nativos, cargas anidadas, vuelta al título, destrucción de raíz y reconstrucción
del HUD deben suspender o invalidar la sesión de forma coherente. Los sonidos de
favoritos y radares siguen el estado modal común.

### Orden y comprobación necesarios

1. Selector accesible desde M, apertura/cierre y sesión compartida; comprobar que
   se llega por teclado a Facción e IA y se sale incluso desde una pestaña cuyo
   contenido no esté adaptado.
2. IA: lectura, descripciones, casillas y formación; comprobar el valor real tras
   actuar, persistencia nativa y ausencia de cambios por mera navegación.
3. Facción: relaciones, nombre e información, incluida la detección de controles
   condicionales. Comprobar contratos/eventos presentes y ausentes, cambios de
   lista, nombres duplicados y la ruta de gestión de contratos sin prometer un
   efecto que Kenshi no produzca.
4. Research y Squads dentro de la sesión común, conservando accesos directos.
   Validar ida/vuelta entre pestañas, transferencias/ediciones pendientes, mensajes
   de despedida, operaciones de investigación y pausa anterior.

El orden 2/3 puede intercambiarse por preferencia del jugador: ambos son
alcanzables tras el primer paso. La comprobación del coordinador incluye M antes
y después de T/Mayús+S, pulsaciones sostenidas, teclas personalizadas, pausa
previa, carga y pérdida de primer plano. Las pruebas con frontera simulada deben
modelar el índice de pestaña, el refresco diferido y los efectos reales de los
eventos; no reemplazan la validación auditiva del jugador.

## Evidencia y límites

Cabeceras locales revisadas bajo
`deps/KenshiLib_Examples_deps/KenshiLib/Include/`: `kenshi/gui/ManagementScreen.h`,
`FactionsScreen.h`, `DataPanelLine.h`, `DatapanelGUI.h`, `kenshi/PlayerInterface.h`,
`Faction.h` y `GameData.h`. Código del mod contrastado: `ResearchAccess`,
`SquadAccess`, `Options`, `Panels`, `Hud`, `Keys`, `Modal` y `GameplayInput`.

Las exportaciones de KenshiLib se resolvieron mediante su tabla instalada
`RE_Kenshi/RVAs/Steam_1.0.65.br`. Se desensamblaron fragmentos del ejecutable que
utiliza RE_Kenshi, incluyendo strings, callbacks y destinos. Las direcciones son
evidencia reproducible de esta versión, **no direcciones para fijar en el mod**.

| Función / ruta | RVA comprobado |
|---|---|
| MainBarGUI::toggleMapWindow | `0x720370` |
| ManagementScreen::setVisible / tabCallback | `0x49b780` / `0x49b500` |
| ManagementScreen::refreshAI | `0x494250` |
| FactionsScreen constructor / refresh / update | `0x493550` / `0x499610` / `0x498ed0` |
| FactionRelationsLine::update / comparador | `0x498ba0` / `0x48b630` |
| FactionsScreen::updateInfo / factionLineSelected | `0x493c90` / `0x493fc0` |
| FactionsScreen::notifyEditTextChange / loseFocus | `0x491940` / `0x491d40` |
| Productor de contratos / callback de Manage Contract | `0x491d60` / `0x48b6a0` |
| FactionManager::getCampaignGUIInfos | `0x7f2350` |
| DataPanelLine_CheckBox::notifyToggleCheck | `0x6f8010` |
| DataPanelLine_DropBox::selectionChange | `0x6fb600` |
| PlayerInterface::AIOptions::save / load | `0x3eb5d0` / `0x3ebe10` |

Huellas SHA-256 de las fuentes instaladas leídas:

```text
RE_Kenshi/Kenshi_x64.exe
504B362CDE850D56AFB1CEA6F5B7B0EE014D9DD7B47E188599D91C804502CD3E
KenshiLib.dll
5B6240622D06801DC39896E385EFB834B8E1FE2FCDF86067D071AE7A04F6C83B
RE_Kenshi/RVAs/Steam_1.0.65.br
573C395997ED8D93DD837E27F89A440323089EDD1BA93F68291631B448F9CBD0
data/gui/layout/Kenshi_OverviewWindow.layout
8C971C3A61703F69A152E75DDB44E48096AE2C04BD3BC506CC7C4D5FC1A705C7
data/gui/layout/Kenshi_FactionRelationsLine.layout
E5D0365817F5FD28C996F938F4BC96DE034CA6EEEB68F8E18EE7428E8FECB966
```

Consulta pública complementaria: la [cabecera de PlayerInterface del autor de
KenshiLib](https://github.com/BFrizzleFoShizzle/KenshiLib/blob/RE_Kenshi_mods/Include/kenshi/PlayerInterface.h)
declara `AIOptions`, sus campos y sus métodos de guardado/carga. La selección de
los nueve controles visibles, su orden de creación, tooltips, formación y rutas
de Facción se comprobaron en los archivos locales; no se dedujeron de una guía
web. Fragmentos de trabajo conservados en `build/map-investigation/`, generados
con la ayuda de lectura `build/map-investigation-native.py` y el analizador
existente `build/inventory-range-native.py`; son artefactos locales ignorados por
Git. El callback de contratos completo queda también en
`build/inventory-range-native/rva_0x48b6a0.txt`.

Falta observar estas pantallas abiertas y probar su adaptación con NVDA. Esta
nota acredita viabilidad y contratos de implementación, no funcionamiento
auditivo ni ejecución de acciones en la partida.
