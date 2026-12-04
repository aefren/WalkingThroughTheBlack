# Apertura de inventarios y alcance de transferencia

Actualización del 30 sep 2026: los rechazos de transferencia mantienen voz y
registro `Loot:`, pero ya no se guardan en Alt+D. La mención inferior a Alt+D
describe el comportamiento histórico. Detalles:
[Historial de diálogo accesible](historial-dialogo.md).

Actualización del 9 sep 2026: el jugador solicita ampliar el límite compartido de recogida de recursos y personajes caídos a **15 metros espaciales inclusive**. El predeterminado y el CFG distribuido usan ahora `loot_pickup_metres = 15`; se conservan altura, comparación sin redondear y restricciones nativas. Los valores personalizados siguen prevaleciendo. Las referencias a 5 metros y sus pruebas más abajo son históricas. Pendiente de validación del nuevo alcance en Kenshi con NVDA.

Revisión del 9 de septiembre de 2026. Se investigan los commits `f00cb6d`
(saqueo de personajes) y `af5bbbb` (inventario de recursos), el código actual,
el log instalado y el ejecutable de Kenshi 1.0.65 que carga RE_Kenshi.
La revisión inicial fue de lectura. La prueba posterior y el límite provisional
solicitado por el jugador se documentan a continuación.

Verificación de la ampliación: Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante tools/dev-install.ps1. DLL instalada idéntica por SHA-256; 15 archivos protegidos conservados. El lector real de configuración confirma 15 metros y escala 10 con el CFG instalado. Pendiente de prueba auditiva; sin commit.

## Límite provisional de recogida: 5 metros

El jugador informa de una recogida distante y pide expresamente permitir mirar
a distancia, pero recoger únicamente a 5 metros hasta confirmar las reglas.
El nuevo log corrobora el caso: a las 10:53:35 Iron Resource está a 87 metros;
los pulsos anteriores y posteriores miden 87,301 metros horizontales y la voz
indica 11 metros por debajo. A las 10:53:38 `RClickAutoTrade` devuelve OK:
Raw Iron `6320-1342651392-0-0-4` desaparece de `out` y llega a Inventory con la
misma identidad. El origen pasa de una fila a cero y el destino de cuatro a cinco.
La unidad anterior `5139-1055908224-0-0-4` sigue en destino. Esta vez sí se
documenta una recogida a distancia, a diferencia de la primera sesión vacía.
La captura muestra pausa y Goal: Aimless; la transferencia la demuestra el log.

Implementado en `Loot::Execute` para recursos y todos los personajes caídos
admitidos por el saqueo, incluidos inconscientes y muertos:

- Máximo **5 metros inclusive**, configurable mediante `loot_pickup_metres`
  (predeterminado 5, intervalo 1–1000). Los CFG existentes reciben el valor
  predeterminado sin sobrescribir el archivo del jugador.
- Distancia espacial entre las posiciones actuales del personaje seleccionado
  y el dueño del inventario, incluida la altura. Usa `sonar_units_per_metre`
  para convertir unidades y compara sin redondear. Un objetivo a 5,0001 metros
  se rechaza aunque el sonar redondee a 5. La mochila usa la posición de su
  personaje, no la del objeto transportado.
- Se comprueba al intentar cada recogida, antes de transferir. Una posición
  no finita impide recoger y se anuncia. No se reutiliza la distancia al abrir.
- Si supera el límite, anuncia el máximo y pide cerrar y acercarse con Go to.
  Conserva ventana, selección y lectura; no transfiere, no camina ni reintenta.
  El rechazo queda en Alt+D. Para caminar se cierra el modal con Retroceso.
- La apertura deja de exigir el alcance de transferencia: permite consultar
  a distancia si Kenshi mantiene la pareja válida. No modifica la detección
  del objetivo ni las guardas de identidad, personaje caído y visibilidad.
- Dentro de los 5 metros siguen siendo obligatorios el alcance y los controles
  nativos de robo, espacio e interior/piso que correspondan. Un rechazo nativo
  también conserva la consulta mientras la pareja siga válida.
- El comercio de pago no recibe este límite. La confirmación de pérdida y
  llegada y la devolución de pausa/controles conservan sus reglas anteriores.

El log añade distancia espacial con seis decimales, máximo, identificadores y
aceptación/rechazo en cada intento. Es un límite provisional decidido por el
jugador, no una afirmación de que el alcance original de Kenshi sea 5 metros.

Verificación: 2.152 comprobaciones del código real con la frontera de Kenshi
simulada pasan, también sobre los archivos actuales de la compilación conjunta.
Incluyen inglés/español, ambas pausas, 5 exactos y justo fuera, 87 metros,
altura/diagonales, posiciones nuevas, mochila, valores no finitos, consulta fuera
del alcance nativo, rechazo sin transferencia y sin reintento, recogida y recibos.
La versión anterior reproduce el fallo al superar 5 metros. Cinco escenarios
del lector real de configuración pasan: ausencia, valor/escala propios, mínimo,
máximo y texto inválido. No sustituyen la prueba auditiva dentro de Kenshi.

Por petición posterior del jugador, la compilación final incluye todos los
cambios actuales del espacio de trabajo, también navegación y avisos de tarea.
Release x64 v100 /W4 /WX conjunta compilada sin errores ni avisos e instalada
con `tools/dev-install.ps1` y Kenshi cerrado. DLL, español y los tres Focus
coinciden por SHA-256; 15 archivos protegidos conservan sus hashes. El lector
real confirma máximo 5 y escala 10 sobre el CFG instalado. Hash de la DLL:
`EFF2E08B8F9EE979DD5D3ED6E74A92A58CFF070D0C4912C5390D105592702DA8`.
El jugador confirma que la compilación conjunta funciona bien y autoriza el
commit el 9 sep 2026. La confirmación general no documenta por separado el borde
exacto de 5 metros, altura, personajes inconscientes, mochila ni ambas pausas.

La copia local del nuevo log se conserva en `build/loot-pickup-check/evidence.log`,
SHA-256 `46ABCCA7AF90C26C5DBCA2250647A89D51A8D9990941F9B64CB03C0D7E9BCE46`.

## Revisión inicial: apertura vacía a 86 metros

### Resultado anterior al límite provisional

El recurso se abrió a **86 metros**, tal como informa el jugador. La consulta
de distancia no está omitida ni recibe los participantes al revés: usa la misma
orientación que `RClickAutoTrade`. La confusión es interpretar su respuesta como
«el personaje está junto al objetivo». Es una comprobación de **transferencia**;
en su rama amplia Kenshi permite una distancia horizontal inferior a 100 metros
con la escala actual del mod. No es una prueba de llegada ni de ruta transitable.

También existe una diferencia de apertura: `Loot` solicita directamente las
ventanas, tanto para recursos como para personajes caídos. No emite `LOOT_TARGET`
ni espera el acercamiento de una orden de IA. En cambio, el comercio accesible
detecta la tienda que ha abierto Kenshi después del diálogo.

Los 86 metros por sí solos no justifican imponer un límite propio de proximidad
al recurso. Tampoco demuestran que la apertura directa reproduzca todos los
requisitos del menú contextual nativo. La equivalencia de ese recorrido completo
sigue sin comprobarse; abrir, acercarse y transferir son operaciones distintas.

## Evidencia de la partida

Sesión del log instalado: 09:59:30–10:00:43, 9 sep 2026. Recurso
`742-401611328-2069-11111-0`; personaje `1-1563598592-1-2997924864-1`.

| Hora | Hecho registrado |
|---|---|
| 09:59:51 | Favorito Iron Resource a 7 metros. |
| 09:59:54 | Pareja nativa verificada; `out` contiene una unidad de Raw Iron. |
| 09:59:58 | Recogida confirmada: la unidad sale de `out` y llega a Inventory con la misma identidad. |
| 10:00:16–27 | Orden de caminar 80 metros hacia atrás y anuncio de llegada. |
| 10:00:30 | El mismo favorito queda a 86 metros y 10 metros por debajo. Los pulsos miden 86,430 metros horizontales. |
| 10:00:32 | Open inventory solicita TW_LOOTING y verifica la pareja. `out` está vacío. |
| 10:00:40 | Cierre del inventario del recurso y devolución de controles. |

La unidad que aparece en el inventario propio durante la segunda apertura ya
se había recogido a 7 metros. **No hubo intento de recogida a 86 metros**.
No aparecen excepciones ni respuestas falsas de Tolk en la sesión revisada.
La captura adjunta muestra el juego pausado, Goal: Aimless y ventanas de
inventario cerradas. No permite medir los 86 metros ni demostrar una transferencia.

## Cómo abría cada ruta del mod antes del límite provisional

- **Recurso:** `Sonar::ActivateAction` llama a `Loot::RequestResource`.
  Tras ceder el menú de órdenes, `Loot::Tick` entra en Modal y solicita
  `showTradeWindow(player, target, TW_LOOTING)`. Verifica dueños, inventarios,
  visibilidad, pareja recíproca y ausencia de pago. Después consulta `InRange`
  antes de construir la lista. Así conserva la orden de minería.
- **Personaje caído:** `ActivateAction` intercepta `LOOT_TARGET` y llama a
  `Loot::Request`; no lo entrega a `addOrderSelectedCharacters`. Comparte la
  apertura anterior y exige además muerto, inconsciente o caído. Si el alcance
  nativo rechaza, cierra y pide Go to y repetir Loot. No camina automáticamente.
- **Barman:** Hablar sí se entrega a `addOrderSelectedCharacters`. La respuesta
  de comercio abre la sesión nativa; `Trade::Resolve` solamente la detecta.
  Lee el inventario de tienda mediante `ShopTrader`, que puede reunir stock de
  varios contenedores y no equivale al equipo personal del barman. La proximidad
  observada al hablar no demuestra un límite universal de todas las ventanas.

Antes de cada recogida `Loot::Execute` repite `InRange`; `RClickAutoTrade` también
comprueba el alcance internamente. La verificación de pérdida y llegada sigue
protegiendo la confirmación hablada.

## Qué hace el ejecutable nativo

Inspección estática con dumpbin. Las direcciones se resuelven desde las
exportaciones/trampolines de KenshiLib y la tabla `Steam_1.0.65.br`, no desde
los comentarios de dirección de las cabeceras, que corresponden a otra build.
Los RVA siguientes son referencias de investigación, no offsets para el mod.

- `showTradeWindow`, RVA `0x790C90`, guarda los handles y el tipo de solicitud.
  `_showTradeWindow`, `0x790D00`, abre ambos RootObject mediante `showInventory`
  y los registra como participantes. La rama TW_LOOTING no ordena caminar ni
  verifica llegada. La presencia de dos ventanas no certifica proximidad.
- `showInventoryBuilding`, `0x6E5EA0`, crea o muestra la ventana de un edificio
  sin medir la distancia al personaje. `Building::select` (`0x54FA10`) y
  `MainBarGUI::autoChangeSelectedObject` (`0x729150`) tienen rutas hacia ella
  condicionadas por propiedad/estado del edificio. No se afirma que todos los
  recursos ajenos sean elegibles por esas rutas de selección.
- La clase identificada por RTTI como `Task_Loot_Order` llama a
  `showTradeWindow(..., TW_AUTO)` desde su inicio, RVA `0x354D60`, y vigila
  las ventanas durante su actualización (`0x354E90`). El mod entra directamente
  en GUI con TW_LOOTING. Esta inspección no reconstruye todos los requisitos
  de IA anteriores al inicio de `Task_Loot_Order`, ni fija su radio de llegada.
- `RClickAutoTrade`, `0x713150`, consulta `source.isStealing(destination)` y
  después `source.isWithinRangeToTrade(destination.getCallbackObject(), stealing)`.
  `Loot::InRange` utiliza esos mismos participantes y sentido de llamada.
- `isWithinRangeToTrade`, `0x70C6C0`, calcula la distancia horizontal al cuadrado
  entre las posiciones nativas de los dueños. La rama amplia compara con
  **1.000.000 unidades²**, con desigualdad estricta. La escala predeterminada
  y utilizada por esta sesión es 10 unidades por metro: **menos de 100 metros**.
  Los 86,430 metros del log quedan dentro. Los 10 metros verticales no entran
  en esta distancia horizontal.
- Activa una rama restringida cuando hay robo, cuando la ubicación del dueño
  consultado devuelve `TownBase::isNotFriendly`, o cuando uno de los personajes
  implicados está `IN_PRISON`, también a través de un ShopTrader. Esa rama exige
  el mismo interior y piso. Para un personaje ordinario compara con
  **3.600 unidades²**, es decir, **menos de 6 metros** con la escala actual.
  Para un edificio usa su tamaño geométrico más 40 unidades, en vez de fijar
  el mismo radio que para personajes. No debe trasladarse ese 6 a todo recurso.
- `isStealing`, `0x710B70`, tiene excepciones nativas, entre ellas participantes
  del jugador, una facción marcada `notARealFaction` y edificios con categoría
  nativa CAMPING. El log actual no registra cuál de esas condiciones se aplicó
  al recurso. No se deduce la regla de propiedad solo del nombre Iron Resource.

La rama amplia explica la aceptación observada; no constituye una prueba en
partida de transferencia a 86 metros o de todos los casos de robo y propiedad.
En particular, no puede generalizarse «todo enemigo caído siempre tiene 6 metros»
sin atender al juicio nativo de robo y al resto de condiciones.

## Límites de las comprobaciones anteriores

Las 472 comprobaciones de recursos simulaban `isWithinRangeToTrade` mediante
un booleano `range`. Comprobaban que un rechazo cerraba la sesión e impedía la
transferencia. No medían el radio real de Kenshi ni demostraban cercanía física.
Su resultado correcto no contradice la apertura a 86 metros.

Para contrastar el recorrido completo queda reproducir la apertura manual y la
accesible con el mismo objetivo, personaje, distancia y propiedad; probar un
recurso con producto dentro y fuera del alcance nativo y un enemigo caído; y
comparar cualquier recogida con las instantáneas de origen/destino. No se ha
controlado el juego ni modificado la partida durante esta revisión.

## Identificación de la evidencia local

SHA-256 de los archivos leídos:

```text
RE_Kenshi/Kenshi_x64.exe
504B362CDE850D56AFB1CEA6F5B7B0EE014D9DD7B47E188599D91C804502CD3E
KenshiLib.dll
5B6240622D06801DC39896E385EFB834B8E1FE2FCDF86067D071AE7A04F6C83B
RE_Kenshi/RVAs/Steam_1.0.65.br
573C395997ED8D93DD837E27F89A440323089EDD1BA93F68291631B448F9CBD0
WalkingThroughTheBlack.log (sesión indicada arriba)
5CE8E4A0BF8178F4E8DAA5226B5AC5FBEEDDA70AE00B5F7A4EB7890D76EE7C9B
```

Herramienta auxiliar y desensamblados locales en `build/inventory-range-native.py`
y `build/inventory-range-native/`, ignorados por Git. El ejecutable del juego y
su desensamblado no se incorporan al repositorio. Las búsquedas web no aportaron
una especificación oficial del contrato interno; los límites de este documento
proceden del ejecutable local, no de testimonios externos.
