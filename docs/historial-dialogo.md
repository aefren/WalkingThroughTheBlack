# Historial de diálogo accesible

Actualización del 1 de octubre de 2026: el jugador confirma el funcionamiento de
los cambios pendientes. El log acredita un aviso `screen-with-log` («Alarma
elevada») entregado por Alt+H con voz y ping; su ruta conserva la copia nativa de
diálogo sin una segunda lectura automática.

Actualización del 30 de septiembre de 2026, pendiente NVDA: Alt+H añade un
[historial de avisos](historial-avisos.md) independiente. Las líneas que Kenshi
envía a `showPlayerAMessage_withLog` conservan su copia nativa en Alt+D, pero
su única lectura automática y su ping corresponden ahora al historial de avisos.
Los descubrimientos y demás avisos sin copia nativa siguen fuera de Alt+D.

Estado del 30 de septiembre de 2026: funcionamiento confirmado por el jugador
con NVDA. Alt+D conserva únicamente las líneas que Kenshi envía a la pestaña
`DIALOGUE` mediante `ManagementScreen::addMessage`.

## Diagnóstico del log

En la sesión iniciada el 30 de septiembre, Alt+D abrió 30 líneas y mostró entre
las más recientes «Manejando una máquina», «Orden de movimiento» y «Sin
objetivo». Esas frases no procedían del diálogo de Kenshi. `Watcher` observaba
el texto de objetivo del HUD y lo añadía mediante `Journal::Note`.

Al cerrar Alt+D a las 09:17:31, Kenshi reconstruyó inmediatamente la barra
principal. `Hud::Register` llamaba a `Journal::Reset`, por lo que eliminó las 30
líneas. Desde las 09:18:15, cada apertura respondió «sin mensajes». No fue un
fallo de captura del diálogo: el historial se había borrado durante esa
reconstrucción ordinaria del HUD.

## Contrato actual

- `ManagementScreen::addMessage` es la única entrada al historial. Conserva
  conversación, voces ambientales y cualquier otra línea que el propio juego
  coloque en la pestaña `DIALOGUE`.
- Los cambios de objetivo, estados médicos y de combate de `Watcher` siguen
  teniendo voz y registro diagnóstico, pero no se mezclan con el diálogo.
- Los resultados de recogida y saqueo siguen teniendo voz y registro `Loot:`,
  pero tampoco se guardan en Alt+D.
- El descubrimiento de asentamientos sigue pronunciando el aviso nativo del
  `MessageRoller` cuando `journal_speak` está activo, sin añadirlo a Alt+D.
- Una reconstrucción de la barra principal conserva el historial. Solo
  `GameWorld::resetGame` y la pantalla de título lo vacían, con motivo y número
  de líneas en el log diagnóstico.

El límite `journal_history`, la lectura más reciente primero, la pausa y las
teclas de navegación permanecen sin cambios.

Siete comprobaciones de contrato sobre las fuentes actuales confirman una sola
llamada a `Journal::Record`, situada en `AddMessageHook`; ninguna llamada a
`Journal::Note`; ausencia de dependencias desde Watcher, Loot y HUD; y dos
limpiezas ligadas al mundo. La compilación Release x64 v100 con `/W4 /WX`
termina sin errores ni avisos. DLL SHA-256:
`C26E8C7C9B91FB3A4ACD60CB9127A1FBD8F464F6769DDE9211441BCA9D89C599`.
La DLL instalada coincide con ese hash. El español instalado también coincide
con el proyecto.

## Verificación en Kenshi

El log 10:44–12:10 registra limpiezas de cero líneas al entrar por título y reset
de mundo, y de 47 líneas en el siguiente reset de mundo. No registra limpiezas
por reconstrucciones de la barra principal. Alt+D abre dos veces seguidas la
misma línea a las 10:46, luego 21 líneas a las 11:02 y 17 a las 12:09. Las filas
recorridas son conversación de comerciantes, guardias y el personaje jugador.

Entre las 12:05 y 12:09, `Watcher:` registra repetidamente «Saqueando», «Sin
objetivo» y «Orden de movimiento», y `Loot:` registra varias recogidas. Ninguno
aparece entre las filas de Alt+D. Tolk acepta todas las lecturas observadas y no
hay errores del historial. El jugador confirma que funciona bien y autoriza el
commit. La sesión no prueba específicamente que un descubrimiento de asentamiento
mantenga su voz sin añadirse al historial.
