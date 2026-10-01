# Ajustes del mod dentro de Kenshi

Alt+1/2/3 dos veces (confirmación general del jugador el 1 de octubre): Sonar incorpora
`sonar_double_tap_ms`, intervalo de 100 a 1500 ms, predeterminado 400 ms.
Requiere reinicio; [detalles del filtro de diálogo](sonar-dialogo.md).

Actualización del 30 de septiembre de 2026, pendiente NVDA: el catálogo añade
`notices_speak`, `notices_history`, `notices_repeat_ms` y `notices_ping_volume`
en Voz, registro y entorno. Requieren reinicio y los CFG antiguos conservan
valores de respaldo válidos en el menú. Véase [Historial de avisos](historial-avisos.md).

## Radares separados (27 sep 2026, funcionamiento confirmado)

Alt+C conserva muertos, inconscientes y moribundos; Alt+F conserva únicamente
personajes peleando. Sus categorías pasan a «Radar de caídos: muertos e
inconscientes» y «Radar de personajes peleando». Cada una ofrece doce controles
con nombres traducibles: radio, radio de agrupación, distancia cercana, intervalo
cercano, intervalo lejano, separación entre pulsos, intervalo de escaneo, paneo,
tono base, distancia para el tono, atenuación y filtro de otras plantas.

Las claves `combat_watch_*` pertenecen ahora solo a Alt+C; las de Alt+F empiezan
por `combat_fighting_`. Cada consulta, revalidación, agrupación, pulso y reloj
automático usa la configuración de su propietario. El catálogo suma 125 valores
en quince categorías. Estos controles se guardan desde el menú y requieren
reiniciar Kenshi, como indica cada fila; no tienen todavía preescucha propia.

En la primera carga se copian los valores compartidos anteriores, incluidos los
cinco controles de audio generales, y se escriben solo las claves independientes
ausentes. Se conservan claves existentes, comentarios, teclas y entradas ajenas.
Los valores independientes presentes tienen prioridad. Cargas posteriores no
vuelven a vincular los radares, ni siquiera al cambiar el audio general. Si el
CFG está bloqueado, el reemplazo falla sin alterar el original: los valores
independientes funcionan en esa sesión y el log advierte que no se persistieron.

El log distingue `Casualty radar` y `Fighting radar` en escaneos, grupos y pulsos.
Pasan veinte comprobaciones de Config real: migración, reinicio con valores
distintos, conservación, idempotencia y bloqueo externo real. Pasan catorce del
CombatWatcher actual con personajes, consulta, reloj y audio simulados: radios,
agrupación, paneo/tono/atenuación, filtros por planta, cadencias y separación de
pulsos diferentes.

Release x64 v100 `/W4 /WX` compilada con cero errores y cero avisos e instalada
por dev-install. DLL compilada e instalada SHA-256:
`234DA71E038548B4E859F6981D680771A7B29F6129B8F72C7C2929B5F5A9609D`.
Español coincidente y once archivos protegidos conservados por hash. En la sesión
11:41–11:48, el CFG instalado conserva valores distintos: Alt+C usa agrupación
de 60 m y escaneo de 2 s; Alt+F usa 40 m y 1 s. El log mantiene esas diferencias
en cada barrido. Alt+C detecta grupos moribundos y muertos y solicita pulsos
dead1 con controles DirectSound coincidentes. Alt+F no encuentra personajes
peleando en esta sesión, por lo que queda sin una prueba real de combat1. No hay
excepciones, fallos de audio ni rechazos de Tolk. El jugador confirma que la
separación funciona y autoriza el commit.

## Escape durante los ajustes (27 sep 2026, funcionamiento confirmado)

El log de las 08:52:19 abre la edición de `sonar_navigation_structures` y a las
08:52:22 aparece `screen.pause`. Al cerrar la pausa tres veces, el propietario
de los ajustes sigue reteniendo la entrada; no se registra fin de edición.

Escape cancela ahora el texto de la edición actual, conserva el valor anterior
de esa fila —incluidos cambios confirmados antes con Intro— y devuelve el foco
visual y hablado a la misma fila. Los demás ajustes provisionales se conservan.
Fuera del editor, Escape mantiene los ajustes abiertos y anuncia Retroceso para
volver o Ctrl+, para cerrar. El menú de pausa de Kenshi no debe abrirse en ninguno
de esos estados. Cerrar los ajustes restaura el receptor de teclado anterior.

La inspección del ejecutable Steam 1.0.65 instalado confirma que el receptor OIS
en RVA `0x82a460` inyecta primero en MyGUI y después ejecuta la rama nativa de
Escape (`0x82a5c2`), antes de `InputHandler::keyDownEvent`. Esa rama no consulta
`controlEnabled` ni el resultado de `injectKeyPress`. Por ello no basta con
cancelar el EditBox ni con mantener el propietario modal. Se usa la API de
receptor de `OIS::Keyboard`, sin hooks con offsets ni modificaciones de teclas:
`SettingsKeyboard` consume pulsación y liberación de Escape antes del receptor
de Kenshi y reenvía las demás teclas y texto intactos. El procesamiento de UI
queda diferido a `Tick`; mantener Escape no repite la cancelación.

La apertura se rechaza si no hay receptor disponible. Si cambia mientras se
usan los ajustes, estos se cierran sin sobrescribir el nuevo receptor. Cierre,
fallo de apertura y reinicio del HUD retiran el filtro. La confirmación con Intro
espera su liberación antes de aceptar nuevas acciones de navegación, evitando
reabrir el campo con la misma pulsación. Los callbacks pendientes se limpian al
salir del editor; cancelar tiene prioridad sobre una confirmación pendiente.

Pasan 37 comprobaciones en `build/settings-escape-check`: se compila el filtro
real con las declaraciones OIS del SDK y se regeneran `FinishEdit` y `Tick`
desde el código actual. Se simulan dispositivo, receptor y widgets; cubren
cancelación, confirmación, foco, repetición, pulsación breve, Unicode, restauración,
reapertura, reemplazo del receptor y barrera de Intro. No acreditan aún el
comportamiento auditivo dentro de Kenshi.

Release x64 v100 `/W4 /WX` terminada con cero errores y cero avisos e instalada
mediante `tools/dev-install.ps1`. DLL fuente e instalada por SHA-256:
`705A1050D4BB9A87188E141755A8404847B3820FE64FAFCE01BF7860F99D419C`.
La traducción española coincide y los once archivos protegidos, incluido el CFG,
conservan sus hashes anteriores. Log 11:48:34: el filtro consume Escape antes de
la entrada de Kenshi y cancela la edición de idioma. La navegación continúa en
los ajustes y no aparece `screen.pause` después; su última apertura registrada es
anterior a esta sesión, a las 11:40:40. El jugador confirma el funcionamiento.
No se comprobó por separado Escape en categorías, durante la preescucha ni tras
cerrar el menú.

## Catálogo completo (27 sep 2026)

`Ctrl+,` abre ahora catorce categorías con los 108 valores que Config lee y que
no son teclas. La comparación automática entre las lecturas de `Config.cpp` y
`SettingsCatalog.cpp` no encuentra omisiones ni entradas adicionales; tampoco
encuentra `key_*` ni `blocked_gameplay_keys`.

La ventana muestra diez filas y desplaza la página conservando un único índice
visual y hablado. Retroceso vuelve desde un ajuste a las categorías y, desde la
raíz, descarta y cierra. Los números y activadores usan izquierda y derecha; D
anuncia el nombre del CFG, sus límites y si se aplica en vivo o al reiniciar.
Idioma, porcentajes de sangre, presets de cámara y listas de clasificación usan
un `EditBox` de MyGUI: Intro selecciona el contenido completo, anuncia cambios y
otro Intro termina la edición.

Guardar escribe únicamente los valores modificados mediante el reemplazo atómico
ya validado. Antes comprueba el orden de las cuatro bandas de vista, cerca/media
del radar hostil y zoom mínimo/máximo. Los ocho controles compartidos del audio
posicional conservan su preescucha y se publican en la sesión; los demás anuncian
que requieren reiniciar Kenshi.

La cobertura del catálogo pasa para los 108 valores y el arnés nativo de
persistencia pasa sus diez comprobaciones. Release x64 v100 `/W4 /WX` compila con
cero errores y cero avisos. Instalada mediante dev-install; DLL compilada e
instalada `A24BC1141F6B9EE80ED642D46866C9480392D6F4FF822FBE67239B2923EA8B4B`,
español fuente e instalado coinciden y se conservaron once archivos protegidos,
incluido el CFG. Pendiente prueba en Kenshi con NVDA; sin commit.

## Corrección del guardado (27 sep 2026)

El log de las 08:08:53 y 08:09:02 registra dos intentos de «Guardar y cerrar»
rechazados. El lector mantenía abierto el CFG durante `MoveFileExW`: el stream
del CRT no permite reemplazar un archivo que todavía tiene abierto. Ahora se
cierra y comprueba el stream antes de escribir y reemplazar el temporal. Los
fallos identifican su etapa en el log; un fallo de reemplazo incluye el código
Win32 capturado antes de limpiar el temporal.

El arnés nativo `build/settings-save-check` compila los archivos reales
`Config.cpp`, `KeyValues.cpp` y `Text.cpp`; sustituye únicamente el destino de
`Log::Write` por consola. Con el código anterior falla el guardado y seis de
las diez comprobaciones. Con la corrección pasan las diez: guardado, lectura
posterior, aplicación, conservación de comentarios y claves ajenas, bloqueo
externo real, conservación del archivo y valores activos tras fallo, limpieza
del temporal y reintento al liberar el bloqueo. No sustituye la prueba en Kenshi.

Release x64 v100 `/W4 /WX` final sin errores ni avisos; instalada por dev-install
tras cerrar Kenshi. DLL compilada e instalada:
`407C750CC2D7CC05FC0B31C46D6FCA27A31813E079F3A91F71E6C578A8D01FB1`.
Español verificado por SHA-256 y once archivos protegidos conservados, incluido el
CFG. La prueba posterior guarda, reinicia y conserva valores independientes de
Alt+C y Alt+F; el jugador confirma el funcionamiento.

## Uso

`Ctrl+,` abre una ventana MyGUI de Walking Through the Black dentro de Kenshi. No
inicia otra aplicación ni saca al jugador del juego. El mundo queda pausado mientras
está abierta y recupera el estado de pausa anterior al cerrarla.

Esta primera página cubre los ocho valores compartidos del audio posicional:
intensidad del paneo, tono base, escala de distancia para el tono, escala de
atenuación, frontera cerca/lejos, intervalos cercano y lejano y separación mínima
entre comienzos. La personalización de teclas queda deliberadamente fuera.

Arriba y abajo recorren la guía, los ajustes, la preescucha y las acciones finales.
Izquierda y derecha cambian el ajuste seleccionado. Intro sobre un ajuste reproduce
un ejemplo con los valores todavía provisionales; D explica su efecto. «Iniciar
preescucha continua» alterna una fuente cercana delante a la izquierda y otra lejana
detrás a la derecha, usando el mismo cálculo y los mismos WAV que el juego.

«Guardar y cerrar» sustituye únicamente los valores activos correspondientes en
`WalkingThroughTheBlack.cfg`, conserva sus comentarios y claves restantes mediante
un archivo temporal, y aplica los valores a la sesión. «Descartar cambios»,
Retroceso, `Ctrl+,` y el botón de cierre abandonan la copia provisional. Si falla el
guardado, el menú permanece abierto y la configuración activa no cambia.

## Diseño y límites de esta etapa

La ventana utiliza `Kenshi_WindowCX` y `Kenshi_Button1`, por lo que permanece dentro
del lenguaje visual de Kenshi. El foco hablado y el resaltado visual parten del mismo
índice. Los clics de ratón se difieren al fotograma siguiente para no destruir un
widget dentro de su propio callback.

La preescucha tiene propietario independiente en `MarkerAudio`; cerrar el menú,
reconstruir el HUD o fallar el audio elimina sus buffers sin detener los canales de
marcadores y radares. Los valores provisionales no se publican a `Config`: los usa
solamente la preescucha hasta guardar.

La primera implementación se compiló en Release x64 v100 `/W4 /WX` sin errores
ni avisos y se instaló mediante dev-install. Aquella DLL tenía SHA-256
`BF42BBE1CC2B4725309CCFBA7D308FA6F8CACB464E29CEAC598AF981582CE5AC`;
la traducción española fuente e instalada también coincide. Todavía no están
incluidos los demás ajustes numéricos, booleanos o de listas del
CFG, ni búsqueda, categorías múltiples o edición numérica directa. La primera prueba
con NVDA debe confirmar apertura, navegación, cambio y preescucha de los ocho valores,
guardar/reabrir, descartar y restauración de la pausa.
