# Prospección: primera apertura accesible

## Funcionamiento confirmado (17 sep 2026; commit autorizado)

El jugador confirma el funcionamiento y solicita el commit. El log de 03:05–03:15
registra cinco aperturas con 11 filas en dos secciones, cuatro cierres nativos con
devolución del teclado y selecciones Cobre, Agua y Cobre. La última captura muestra
Cobre seleccionado y el mapa actualizado; agua 60, fertilidad 100, piedra 7,
hierro 46 y cobre 65 coinciden con el log. No hay excepciones ni fallos de voz
relacionados con prospección. La confirmación no valida por separado cada fila,
estado oculto o asignación personalizada. La descripción espacial del mapa queda
fuera de esta implementación.

## Resumen y recursos agrupados (17 sep 2026, funcionamiento confirmado)

La captura y el log de las 02:50:44 confirman la ventana nativa tras P a las
02:50:37. El lector genérico encontraba 16 elementos en una sección: mezclaba
las columnas y separaba botones de cifras. Evidencia conservada en
`build/prospecting-results-before.log`.

El lector específico recorre cada OverviewDatapanel por separado mediante
Widgets::Scan y reúne sus filas en Resumen. La continuación con etiqueta vacía
(Árido 100%) se une al Ambiente del mismo panel. Recursos empareja CheckboxButton
y ValueText dentro de su contenedor nativo, ordena por posición vertical y lee
getStateSelected. Con esta captura: seis filas de Resumen y cinco de Recursos.
Arriba/abajo recorren filas; Re/Av Pág alternan secciones; Intro pulsa el botón
nativo y relee su selección. Retroceso conserva el cierre nativo corregido.

Antes de activar se reconstruye la lectura y se exige conservar el widget
enfocado. Se comprueban visibilidad y habilitación propias y heredadas; un valor
oculto se anuncia no disponible, nunca cero. Se conserva la limpieza central
de voz. No se añaden hooks, offsets ni cadenas. El mapa continúa visible y
responde al botón nativo, pero aún no tiene interpretación espacial accesible.

19 comprobaciones pasan con el código del lector extraído de Cursor.cpp y
widgets/Widgets::Scan simulados: columnas, Ambiente, recursos, selección,
habilitación, visibilidad y reapertura. No validan los productores nativos ni
el escaneo real de MyGUI. Prueba pendiente: contrastar las seis filas del
Resumen, las cinco de Recursos y seleccionar otro recurso con Intro, comprobando
voz y mapa visible, además de cierre/reapertura.

Release x64 v100 `/W4 /WX` sin errores ni avisos, instalada mediante dev-install.
DLL/español coinciden por SHA-256; los 24 archivos protegidos conservan sus hashes.
Log de compilación: `build/prospecting-reader-build.log`.

## Corrección de visibilidad (17 sep 2026, pendiente NVDA/visual)

El log de las 02:34:40 registra la entrada en prospección inmediatamente después
de cargar, sin solicitud de P ni clic en PROSPECTAR. La raíz figuraba visible por
`getInheritedVisible()`, pero todos los descendientes estaban ocultos y el lector
anunciaba cero elementos. Retroceso solicitaba el cierre sin liberar el lector.
La captura del jugador muestra el mundo sin ventana de prospección dibujada.
Evidencia conservada en `build/prospecting-hidden-window.log`.

La detección exige ahora visibilidad propia y heredada. La misma función se
registra como `visibilityTest`, de modo que también deja de elegir la ventana
cuando Kenshi la oculta, incluida la ruta de cierre nativo. Se conservan la
prioridad, la protección de widgets destruidos y la liberación del teclado del
Cursor. El volcado distingue `own_visible`, `inherited_visible` y el resultado
combinado; el antiguo campo `visible` solo contenía el valor heredado.

Prueba pendiente: cargar sin pulsar P (no debe anunciar prospección ni capturar
el teclado), pulsar P y comprobar la ventana visible, cerrar con Retroceso y
reabrir. La prueba anterior no validó la apertura mediante P ni el contenido.

Corrección compilada Release x64 v100 `/W4 /WX`, cero errores/avisos, e instalada
mediante `tools/dev-install.ps1`. DLL y español coinciden por SHA-256 y 24 archivos
protegidos conservan hashes. Log: `build/prospecting-visibility-build.log`.
La revisión del código comprueba detección y `BestVisibleScreen` con el mismo
predicado; no sustituye la prueba auditiva/visual pendiente. Sin commit.

17 sep 2026. Implementación inicial, pendiente de prueba en Kenshi con NVDA y
comprobación visual. No se considera adaptado todavía el mapa de recursos.

## Alcance

Los controles instalados no contienen una asignación de prospección ni usan P.
`key_prospect` tiene P como valor predeterminado configurable. Desde el mundo,
solicita el clic del botón visible y habilitado `OrdersProspectButton`, el mismo
que el log identifica como PROSPECTAR. No modifica `controls.cfg` ni calcula por
su cuenta el personaje, la habilidad, la posición o el resultado de la prospección.
La voz confirma la solicitud, no que haya terminado. Se conserva la pausa del
juego; no se pausa anticipadamente una posible tarea de análisis.

Cuando aparece la ventana original, el lector la reconoce por `ResourcesList`,
`OverviewDatapanel1`, `OverviewDatapanel2` y `CameraMarker`. Permanece visible:
no se crea una ventana alternativa ni se sustituye el mapa. Se reutilizan el
cursor, la navegación por secciones, la protección de widgets destruidos y la
retención del teclado de las ventanas del mod. La ventana tiene prioridad menor
que pausa, opciones y confirmaciones.

- Arriba/abajo: recorrer lo que detecte el lector genérico.
- Re Pág/Av Pág: cambiar de sección.
- Intro: activar el control nativo enfocado.
- Retroceso: enviar `eventWindowButtonPressed(window, "close")`, el evento que
  declara el botón de la plantilla instalada `Kenshi_WindowCX`.

No añade hooks, estructuras de prospección ni offsets. Los nombres y números
proceden de captions nativos. En esta primera versión su agrupación sigue siendo
la genérica: no se ha comprobado todavía cómo quedan emparejados en el juego.

## Evidencia e investigación siguiente

El log previo del 17 sep registra el botón ocho veces entre 00:33 y 01:26, pero
no el interior de la ventana. Los layouts instalados muestran dos paneles de
resumen, filas con `CheckboxButton` y `ValueText`, y un `ImageBox` para el mapa.

Con `log_screens` habilitado, al entrar se registran tanto los elementos leídos
como el árbol de controles, incluidos los vacíos u ocultos, con tipo, nombre,
caption, visibilidad, habilitación y geometría. El volcado tiene límites de 24
niveles y 1024 widgets. Se genera al entrar, no cada fotograma.

Prueba pendiente: cargar una partida, seleccionar un personaje y pulsar P.
Comprobar que aparece la ventana del juego; si Kenshi requiere completar el
análisis, dejar que lo haga. Recorrer las secciones y cerrar con Retroceso.
Revisar el log y una captura antes de diseñar el emparejamiento definitivo de
filas o una representación accesible del mapa. Comprobar también reapertura y
que las flechas no actúan a la vez sobre el mundo.

## Comprobaciones previas

20 comprobaciones del código real de Keys/Config pasan: P, las siete combinaciones
de modificadores, reserva del atajo, reasignación a Ctrl+Q y conservación de M,
T y Retroceso. Solo se sustituye la inclusión de Game por el enum MyGUI y el log
por una función vacía; no se ejecutan OIS, widgets ni callbacks de Kenshi.
Tres claves bilingües y sus parámetros coinciden; `git diff --check` pasa.

Release x64 v100 `/W4 /WX` compilada e instalada mediante `tools/dev-install.ps1`.
Log de compilación: `build/prospecting-build.log`. DLL y español instalados
coinciden por SHA-256; 24 archivos protegidos conservan sus hashes, incluidos
`controls.cfg`, la configuración del mod y favoritos. Pendiente comprobación
auditiva y visual en la partida; sin commit.
