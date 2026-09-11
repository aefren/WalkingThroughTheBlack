# Menú de pausa y Options

Implementación del 9 sep 2026, navegación y edición numérica confirmadas por el jugador.
Petición: recorrer con flechas el menú de Escape y cubrir todos los controles
de Options. Las otras secciones quedan fuera de esta implementación.

## Uso

Escape abre el menú nativo. Arriba/abajo o Tab/Mayús+Tab recorren New Game,
Save Game, Load Game, Options, Exit y Resume, leyendo los rótulos del juego.
Desde el 10 sep, Save Game y Load Game también se abren: [guardar y cargar](guardar-cargar.md).
La descripción siguiente conserva el alcance inicial de Options.
Intro abre Options o activa Resume; Retroceso activa Resume. Las otras cuatro
entradas se leen pero su activación anuncia que aún no son accesibles.
No se abre una ventana que dejaría al jugador sin navegación.

Options sirve tanto desde Escape como desde el título. Arriba/abajo recorren
una lista completa de la pestaña actual. Re/Av Pág cambian pestañas. En el
selector de pestañas, izquierda/derecha también cambian y Intro pasa al primer
ajuste. En un ajuste, izquierda/derecha modifican su valor; Intro/Espacio
activan casillas y botones. Inicio/Fin van al primer/último elemento.

Los números editables tienen deslizador y campo de texto separados: Intro
sobre el campo selecciona el valor completo para sustituirlo al escribir.
Las flechas permiten situar el cursor para una edición parcial. Intro o Tab termina la
edición. D lee la descripción nativa; F1/numérico 5 repite. Retroceso o Close
ejecuta el cierre original, con el guardado que Kenshi realiza al cerrar.
El juego gestiona los ajustes inmediatos y los que requieren reinicio.
En los campos numéricos se aplaza la validación hasta terminar de escribir:
Intro o Tab aplican el número completo con el callback nativo. Escape, pérdida
de primer plano o una entrada vacía conservan el valor anterior. No se escribe
directamente en la variable del ajuste ni se cambian sus límites.

Controls incluye las dos asignaciones de cada acción. Intro espera a que se
suelten las teclas antes de pulsar el botón nativo: evita asignar el propio
Intro. Durante la captura el teclado pertenece al editor de Kenshi; Escape
cancela. Se espera a soltar la nueva tecla antes de devolver la navegación.
El resultado lee todas las filas modificadas, incluidas las que pierden una
asignación al ocupar una tecla que ya estaba usada. Al perder el primer plano
se descarta la activación pendiente o se cancela la captura nativa.

Las teclas de navegación siguen siendo configurables con las claves actuales.
La pantalla cambia las asignaciones de **Kenshi**, no el CFG del mod.

## Fuente y arquitectura

- Layout instalado `Kenshi_MainMenuPopupPanel.layout`: panel directamente bajo
  la raíz, con seis botones. Cursor descubre únicamente ese nivel de MyGUI,
  sin barrer el HUD. La raíz prestada y sus botones usan el unlinker existente.
- `OptionsWindow::create` registra Options cuando termina la construcción.
  `isVisible` decide si sigue abierta; prioridad 80, pausa 70, mensajes 100.
- Cada pestaña de `OptionsTab` guarda un `DatapanelGUI*` en su `Any`. El lector
  consulta ese mismo dato, usado por `OptionsWindow::hide` antes de destruirlo,
  y no guarda punteros a paneles o líneas entre consultas. Solo lee la categoría
  nativa actual. Hay un lector de widgets de respaldo si falta el dato tipado.
- `Options.cpp` lee los controles por `DataPanelLine::LineType`: casillas,
  deslizadores, números editables, desplegables y botón asociado, textos,
  botones y las dos asignaciones de las líneas personalizadas de Controls.
  Los estados y valores proceden de widgets nativos, no de una tabla de valores
  del mod. Las descripciones reutilizan la lectura de tooltips de `Panels`.
- `Widgets` cambia pestañas por la API de TabControl y valores por las acciones
  MyGUI existentes. Nunca modifica archivos de ajustes directamente.
- Cursor mantiene el foco del menú al volver de Options y protege las teclas
  de entrada/salida. Los menús usan la propiedad compartida de `GameplayInput`;
  `OwnsGameplay` evita que las mismas pulsaciones operen el explorador o HUD.
  La pausa sigue siendo la de Kenshi, sin crear otra sesión Modal encima.
- Los punteros recordados y las activaciones aplazadas se invalidan al recibir
  el aviso de destrucción de MyGUI. La reconstrucción por fuente y el cierre
  nativo pueden destruir los controles durante sus propios callbacks.

Se consultaron las cabeceras locales y, en modo lectura, el ejecutable que usa
RE_Kenshi. El log de RE_Kenshi identifica este ejecutable como Steam 1.0.65;
no se confunde con la versión del ejecutable lanzador de la raíz. La tabla
local `RE_Kenshi/RVAs/Steam_1.0.65.br` contiene RVA sin compresión pese a su
extensión. Se verificaron `create`, `hide`, `setKey`, `clickButton`, `cancel`
y el constructor del número editable. La categoría de asignaciones es 25,
como en el editor nativo; no es el índice de la pestaña ni un límite de búsqueda.

## Comprobaciones y límites

### Confirmación del jugador y commit autorizado (9 sep, 14:50–14:52)

El jugador confirma que ya funciona y pide hacer commit. El log corrobora
View Distance de 5000 a 2000 a las 14:50:49, Terrain Feature Range de 1.93 a 1
a las 14:51:38 y Shadow Range de 9000 a 2000 a las 14:52:23: texto completo
al salir, una invocación de validación y lectura final del valor solicitado.
Options vuelve a registrarse a las 14:52:39. No hay excepciones ni fallos de
Tolk en esta sesión. La navegación del menú ya había sido confirmada.

Esta confirmación no documenta por separado todos los controles, reasignación
de teclas, cancelación, reconstrucción por fuente ni persistencia de cada valor
tras reabrir o reiniciar. Las notas siguientes conservan la historia de los
fallos y las pruebas que no los detectaron; sus estados pendientes y «sin commit»
corresponden a esas etapas anteriores.

### Shadow Range: validación en cada carácter (9 sep, 14:21–14:22)

La prueba posterior del jugador confirma que seleccionar todo tampoco permite
poner Shadow Range en 2000. Cuatro ediciones del nuevo log entran con 9000 y ya
contienen 9000 antes de `StopEditing`: el error ocurre durante la escritura.
La hipótesis anterior de concatenación no explicaba por completo el fallo.

Se revisó el ejecutable real Steam 1.0.65 y su tabla de símbolos local.
`DataPanelLine_SliderEditable::createMe` (RVA 0x6f8090) conecta `editCallback`
(0x6f63f0) a `eventEditTextChange`. Los offsets se comprobaron compilando las
cabeceras MyGUI: evento en 0x4e8, firma moderna en 0x500. El callback convierte
el texto, limita el valor y reescribe el campo inmediatamente. Options construye
Shadow Range con mínimo 1000 y máximo 9000: el primer «2» se convierte en 1000,
los siguientes ceros superan el máximo y el campo termina en 9000.

Ahora solo los campos asociados a una línea numérica nativa DPL_EDIT prestan
temporalmente sus callbacks de cambio al mod. La asignación de CMultiDelegate
transfiere su propiedad según el código MyGUI; se conservan ambas firmas de
EventPair. Al confirmar se devuelven y se invocan una sola vez sobre el texto
completo. Cancelar restaura el texto previo sin validar; destruir el campo
descarta los callbacks sin invocar un propietario destruido. El puntero se
libera antes de entrar al callback, que puede reconstruir la interfaz.

59 comprobaciones temporales pasan sobre las funciones reales de Options y
BeginEditing/OnEditKey/StopEditing, con delegates/EventPair reales del SDK y
límites de campo/foco simulados. Reproducen la escritura carácter por carácter,
validación única de 2000, límites, decimales, ambas firmas, reapertura, Escape,
Intro numérico, Tab, repetición sin confirmar, pérdida de foco y destrucción.
Sin aplazar la validación fallan 38 de las 50 comprobaciones de la transacción.
Las 31 pruebas anteriores simulaban validación al perder foco y no representaban
el fallo real. No se cuentan como prueba de esta corrección.

Compilación Release x64 v100 /W4 /WX e instalación por dev-install; DLL/español
verificados por SHA-256 y 15 archivos protegidos conservados. Pendiente escribir
2000 en Shadow Range con NVDA, confirmar y cerrar/reabrir Options. Sin commit.

### Edición numérica tras confirmar la navegación (9 sep, 12:19–12:33)

El jugador confirma que el menú funciona, pero indica que los valores escritos
terminaban en 9000. El log corrobora descubrimiento de pausa, entrada a Options,
ediciones entre 12:26 y 12:27, cierre, reapertura y devolución de controles;
no contiene los números escritos ni el texto de cada anuncio. No hay excepciones
ni fallos de Tolk. No se atribuye un campo exacto basándose solo en la proximidad
de los anuncios de Shadow Range.

`BeginEditing` situaba el cursor al final sin seleccionar el contenido: escribir
un número lo concatenaba al anterior. Se corrige seleccionando todo el texto de
los campos de Options después de los callbacks de foco nativos. Los campos de
otras pantallas conservan su comportamiento. No se borra nada al entrar ni se
cambian valores directamente: Kenshi mantiene validación y límites. Se registran
campo y valor al empezar y texto/lectura al salir para investigar la siguiente prueba.

31 comprobaciones sobre `BeginEditing` y `StopEditing` reales, con foco, edición
y límite nativo simulados, pasan; el código previo falla 18. Cubren sustitución,
decimales, límite superior simulado, entrada sin escribir, edición parcial, borrar
selección, retorno del foco, entrada genérica y registro único del delegado.
No prueban la validación real de cada ajuste ni demuestran por sí solas que el
9000 comunicado proceda de ese límite. Release x64 v100 /W4 /WX correcta e
instalada por dev-install. DLL/español coinciden; 15 archivos protegidos conservados.
Pendiente repetir la edición en Kenshi con NVDA. Sin commit.

Otro hallazgo de esta sesión: a las 12:33:00 la cámara registra «did not move»,
pero la línea siguiente refleja un cambio de rumbo de −179 a 125 grados para
un objetivo de 135. Hay cinco rechazos de recalibración que invertirían el eje.
La traza merece revisión aparte; no demuestra por sí sola un fallo perceptible
de control ni se modifica la cámara en esta corrección.

### Corrección tras la primera prueba del jugador (9 sep, 12:09–12:10)

El jugador informa que Escape muestra el menú, pero no habla y las flechas
siguen moviendo el explorador. El log no registra `screen.pause`; sí registra
lecturas del explorador y pulsos de marcadores durante la prueba. La voz devuelve
éxito: el problema está antes del anuncio, en la detección de la pantalla.

El detector usaba `ShortName`, una abreviación para logs que solo admite un
prefijo hexadecimal. Los nombres reales de BaseLayout en esta sesión incluyen
separadores, por ejemplo `0,000,000,066,699,158_ContinueButton`. Esa función
conservaba el nombre completo y la comparación con `MainMenuPopupPanel` fallaba.
Ahora se compara el sufijo del layout, con límite de nombre o guion bajo, sin
interpretar la dirección. Se siguen exigiendo los botones Resume y Options.
El registro añade al log los nombres originales de panel y raíz; se abandona
la enumeración tras registrar porque crear el capturador de teclas puede
modificar la colección de raíces.

138 comprobaciones temporales pasan sobre las funciones reales de descubrimiento,
búsqueda de widgets, selección de pantalla y `OwnsGameplay`, con MyGUI y el
registro simulados. Incluyen prefijos de la sesión, nombres sin prefijo,
otros separadores, falsos nombres, botones ausentes, visibilidad heredada,
prioridad de Options, cierre, reapertura, reconstrucción y la invalidación
del enumerador al registrar. El código anterior produce 16 fallos (90
comprobaciones alcanzadas; no alcanza todas las de pantallas no detectadas).
Estas pruebas verifican la guarda que impide usar el mundo, pero no inyectan
flechas en OIS ni verifican el foco real del juego. La siguiente prueba del
jugador debe confirmar anuncio, recorrido y entrada a Options.

La corrección se compiló Release x64 v100 /W4 /WX y se instaló mediante
`tools/dev-install.ps1`. DLL y español coinciden por SHA-256; los 15 archivos
protegidos inventariados antes de esta instalación conservan sus hashes.
Pendiente de nueva prueba con NVDA; sin commit.

### Cobertura de Options

317 comprobaciones temporales fuera del repositorio, sin fallos, ejecutan `Options.cpp` y la
función real `Cursor::OptionsFrame` con MyGUI/Kenshi simulados. Cubren nombres,
valores, casillas, campos numéricos, botones asociados, pestaña activa,
disponibilidad heredada, ambas asignaciones, reasignación que desplaza otra,
teclas mantenidas, captura nativa, pérdida de foco y paneles ausentes.
No cubrían el descubrimiento de pausa que falló en la primera prueba del jugador.
No verifican el orden de eventos real de OIS/MyGUI ni la audición con NVDA.
Las 11 claves nuevas coinciden en inglés y español, incluidos sus parámetros.

Release x64 con v100 y /W4 /WX compilada sin errores ni avisos. Instalada con
`tools/dev-install.ps1`. DLL y traducción española instaladas coinciden por
SHA-256 con las del repositorio/compilación. Los 15 archivos protegidos
inventariados, incluidos CFG, preferencias, favoritos y los tres archivos
externos, conservan sus hashes. No se ha hecho commit.

La herramienta de control de Windows no consiguió abrir Kenshi: devolvió
`system cursor manager did not become ready` y, tras comprobar que no había
ventana del juego, `computer-use request timed out: launch_app`. No se toma
ese intento como una prueba del mod ni se atribuye el fallo a Kenshi.

Pendiente con el jugador:

1. Escape, recorrido de los seis botones y apertura de Options con Intro.
2. Recorrer las cinco pestañas, incluidos controles fuera del área visible;
   comprobar nombres, valores, estado de casillas y descripciones con D.
3. Cambiar y devolver un volumen, una casilla y un desplegable; introducir un
   número exacto, cerrar/reabrir y comprobar la persistencia nativa.
4. Probar ambos huecos de una asignación, una combinación, Escape para cancelar
   y el anuncio de la acción desplazada. Reponer la asignación original.
5. Cambiar tamaño de fuente y comprobar que continúa la navegación; volver
   a su valor original. Revisar avisos nativos de reinicio y botones de reset.
6. Retroceso hasta el menú y Resume, tanto con el mundo pausado antes de abrir
   como en marcha. Comprobar explorador, cámara y pausa después del cierre.
7. Teclas mantenidas y Alt+Tab durante activación/captura, y entrada desde el
   título. Confirmar de oído antes de darlo por validado o hacer commit.
