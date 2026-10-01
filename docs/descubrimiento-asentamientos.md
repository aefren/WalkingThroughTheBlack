# Descubrimiento de asentamientos

Actualización del 1 de octubre de 2026: funcionamiento confirmado. El log registra
«Descubierto Minas Sagradas» y «Descubierto Base Militar Sagrada» en Alt+H, cada
uno con `ping1`, voz en cola aceptada por Tolk y el texto localizado de Kenshi.

Actualización del 30 de septiembre de 2026, pendiente NVDA: el descubrimiento se
integra en el [historial general de avisos de Alt+H](historial-avisos.md), con
`ping1.wav` y voz regida por `notices_speak`. Ya no se exige una guarda de
`TownList::updateTownsDiscovery`: se capturan todas las solicitudes de aviso
de `showPlayerAMessage` y su variante con log. Los detalles inferiores describen
la implementación anterior.

Actualización del 30 de septiembre de 2026: el aviso de descubrimiento conserva
su voz cuando `journal_speak` está activo, pero ya no se añade a Alt+D. Alt+D
queda reservado a la pestaña nativa `DIALOGUE`; la descripción inferior de
`Journal::Record` documenta el comportamiento anterior. Véase
[Historial de diálogo accesible](historial-dialogo.md).

Estado: implementado e instalado el 27 de septiembre de 2026. La consulta de
asentamientos y sus tooltips en Mayús+Z está confirmada con NVDA; queda pendiente
una prueba específica del aviso al descubrir un asentamiento nuevo.

## Ruta nativa comprobada

El log del mod anterior a este cambio no contiene el aviso de descubrimiento.
Sí contiene asentamientos encontrados por el explorador, pero esos datos son una
consulta independiente y no acreditan que el juego acabe de descubrirlos.

La inspección del ejecutable de Steam 1.0.65 muestra que
`TownList::updateTownsDiscovery` cambia los estados `recentlyDiscovered` y
`discovered`, compone el texto localizado `Discovered {1}` con el nombre devuelto
por `Town::getUnexploredName()` y llama síncronamente a
`GameWorld::showPlayerAMessage(message, true)`. Esa función alimenta el
`MessageRoller`; no pasa por `ManagementScreen::addMessage`, que era el único
embudo de texto espontáneo escuchado por el mod.

## Implementación

`Hooks.cpp` engancha ambas funciones mediante KenshiLib. Una guarda
`__declspec(thread)` permanece activa solo durante la llamada original a
`updateTownsDiscovery`. El hook de `showPlayerAMessage` ejecuta primero el aviso
visual original y, cuando esa guarda está activa, entrega el mismo `std::string`
a `Journal::Record` como mensaje del sistema.

Esto conserva la localización, el nombre y el formato que eligió Kenshi. También
incorpora el aviso al historial de Alt+D y respeta `journal_speak`; los demás
mensajes que atraviesan el `MessageRoller` no se anuncian por este cambio. La
guarda por hilo evita atribuir al descubrimiento un aviso simultáneo emitido por
otro hilo del juego.

El log añade `Settlement discovery: <texto>` antes de la entrada ordinaria de
`Journal`. La llamada original ocurre antes que el código del mod, de modo que un
fallo en voz o historial no impide que Kenshi muestre su aviso.

## Verificación actual y prueba pendiente

Release x64 v100 con `/W4 /WX` compila y enlaza sin errores ni avisos. La DLL
resultante tiene SHA-256
`C43341F00A9D9329766FBB1BDACFA9AA4FA17EEDDC1403373697DD9A5DD7FADD`.
La sesión de las 14:21 confirma que KenshiLib acepta en ejecución los hooks de
`showPlayerAMessage` y `updateTownsDiscovery`. La compilación prueba sus firmas y
enlace, y la inspección nativa prueba que el aviso ocurre dentro de la llamada
marcada. La partida no descubrió un lugar nuevo, por lo que todavía no acredita
que NVDA reciba ese anuncio concreto.

Para verificarlo en partida, cargar una campaña desde la que pueda alcanzarse un
asentamiento desconocido, entrar en su radio y comprobar que:

1. Kenshi conserva el aviso visual.
2. NVDA dice una sola vez el mismo texto y nombre.
3. Alt+D permite repetirlo.
4. El log registra los dos hooks, `Settlement discovery` y la entrada de
   `Journal`, sin rechazos ni excepciones.
5. Volver al asentamiento ya descubierto no produce otro anuncio.

## Consulta posterior en Mayús+Z

La consulta de lugares ya conocidos vive en una nueva sección **Asentamientos**
del menú Mayús+Z; Re Pág y Av Pág alternan esa sección con **Regiones**. Las filas
usan la posición y orientación de cámara, anuncian dirección, hora y distancia y
reproducen `item1` desde el lugar. D abre como lista las filas que el tooltip
nativo de Kenshi genera en ese momento: nombre, facción, relación, población,
residentes y ocupantes hostiles. Véase [Regiones y asentamientos](regiones.md).
