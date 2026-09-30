# Doble toque del sonar: diálogo, caídos y combate

## Confirmación del jugador (1 de octubre de 2026)

El jugador confirma que las últimas implementaciones de doble toque funcionan
bien y autoriza el commit de Alt+1/2/3 y de la exclusión de caídos y combatientes
en Neutrales. La confirmación es general; no detalla cada límite temporal,
reasignación, especie, facción ni transición de estado por separado. Los estados
pendientes de las entradas siguientes describen el momento de su implementación.
No se ha realizado una instalación adicional para este commit.

## Alt+3 dos veces: unidades en combate (1 de octubre de 2026)

Una pulsación de Alt+3 selecciona Recursos inmediatamente. Dos dentro de
`sonar_double_tap_ms` muestran personajes y animales en combate cuerpo a cuerpo
o a distancia, sin limitar facción. El predicado usa
`Character::isInCombatMode(true, true)` y exige que la unidad sea válida, viva y
consciente. Así, una marca de combate que persista al caer no mezcla esta lista
con Alt+2.

La consulta conserva el radio, el límite, la posición de cámara y la revalidación
por handle del sonar. Incluye al personaje seguido por la cámara si combate.
Re/Av Pág anuncia identidad, estado, dirección y distancia y reproduce `item1`
posicional. Al cesar el combate, morir, quedar inconsciente o desaparecer, la
unidad sale en la siguiente consulta. Alt+3 una vez restaura Recursos; Inicio/Fin
y las otras categorías quitan el filtro.

Alt+1 cambia a la vez: su categoría Neutrales y su filtro de diálogo descartan
muertos, inconscientes y unidades en combate. Conserva únicamente neutrales
válidos, vivos, conscientes y fuera de combate. La disponibilidad de diálogo se
comprueba después mediante `Character::hasDialogue()`.

El detector exige dos pulsaciones del mismo atajo, también con teclas
personalizadas. El arnés actual regenera manejador, consultas, predicados, audio
y etiquetas desde las fuentes. Pasan 107 comprobaciones por combinación de
idioma (en/es) y teclas (predeterminadas/personalizadas): 428 en total. Incluyen
facciones distintas, personaje seguido, caída durante combate, fin de combate,
mezcla de Alt+1–3, límites de 400/401 ms y regresiones de diálogo y caídos.
Mundo, estados nativos y audio están simulados. Release x64 v100 `/W4 /WX`
compilada sin errores ni avisos. DLL SHA-256
`73852D79F6641CF16BB1F6B0CEC0FF9B9C5D371532B56E653C11418D83E9C39D`.
Sin instalar ni commit; pendiente probar con NVDA.

## Alt+2 dos veces: unidades caídas (30 de septiembre de 2026)

Una pulsación de Alt+2 selecciona Hostiles inmediatamente. Dos dentro de
`sonar_double_tap_ms` (400 ms por defecto) muestran unidades muertas o
inconscientes de cualquier facción, también aliados y animales. Incluye al
personaje seguido por la cámara si cumple la condición. Usa `isDead()` o
`isUnconcious()` nativos; estar tendido o moribundo, si sigue consciente, no
basta. El radio y límites conservan los del sonar.

Re/Av Pág reconsulta la lista y anuncia identidad, estado, dirección y distancia,
con item1 posicional. Los que recobran el conocimiento o desaparecen dejan de
pertenecer al filtro. Las acciones revalidan el mismo handle antes de actuar.
Alt+2 una vez restaura Hostiles; Inicio/Fin y otras categorías quitan el filtro.

El detector exige dos pulsaciones del mismo atajo: Alt+1 seguido de Alt+2 no
activa ni diálogo ni caídos. Ambos respetan teclas personalizadas. No modifica
Alt+C ni su radar automático.

El arnés actualizado regenera manejador, consulta, predicados y audio desde las
fuentes actuales. Pasan 80 comprobaciones por combinación de idioma (en/es) y
teclas (predeterminadas/Ctrl+K y Ctrl+J): 320 en total. Incluyen mezcla de teclas,
aliado inconsciente, neutral muerto, hostil muerto, recuperación, lista vacía,
identidad inválida, restauración de categoría y regresiones de diálogo.
Mundo, estados nativos y audio simulados. Pendiente instalar y probar con NVDA.

Release x64 v100 `/W4 /WX`: compilación correcta, cero errores y avisos.
DLL SHA-256: `12E332EE42A269C952DC773A5E34C89BD20BDB3CAE89FB5B0185BE918D0779C0`.
Sin instalar ni commit. Prueba pendiente: Alt+2 una vez, doble toque y Re/Av Pág
ante muertos e inconscientes; comprobar que una unidad recuperada deja la lista.

## Alt+1: implementación inicial

30 de septiembre de 2026. Implementado; pendiente instalación y prueba con NVDA.

Alt+1 selecciona Neutrales inmediatamente. Dos pulsaciones separadas dentro de
400 ms seleccionan su filtro «Diálogo disponible». Se puede mantener Alt y pulsar
1 dos veces, o soltar Alt entre pulsaciones. Mantener 1 pulsado no genera el
segundo toque. Si se cambia `key_sonar_category_neutrals`, el doble toque sigue
la tecla configurada. Los demás atajos no reciben una función de doble toque.

Re/Av Pág recorre los personajes filtrados, anuncia su identidad, estado,
dirección y distancia y reproduce `ping1.wav` en lugar de `item1`. El ping usa
el paneo, pitch y atenuación espacial del sonar, en su canal de selección,
independiente de NVDA y de los avisos de Alt+H. Cambiar de fila detiene el sonido
anterior; volver a leer la fila no reproduce otro ping.

Una pulsación aislada de Alt+1 restaura Neutrales. Inicio/Fin, otros atajos de
categoría y el recorrido de aliados desactivan el filtro. Una tercera pulsación
rápida de Alt+1 inicia una nueva pareja y vuelve primero a Neutrales. Otra tecla
entre los dos toques, una ventana, pérdida de disponibilidad del mundo o reset
cancela la primera pulsación. La navegación conserva la pausa y cámara actuales.

## Fuente nativa

El filtro mantiene el radio, límite de candidatos y clasificación de Neutrales.
Incluye personajes válidos, vivos y conscientes con `dialogue` y respuesta
positiva de `Character::hasDialogue()`. No clasifica por nombre ni por el texto
«hablar». No modifica la clasificación general ni el radar de neutrales.

En Steam 1.0.65, la inspección del ejecutable resuelve `Character::hasDialogue`
en RVA 0x67A170: delega a `Dialogue::hasDialogue_Accurate`, RVA 0x679FC0. Esta
última admite `playerInterruptionDialog` o evalúa el diálogo del evento nativo
de conversación con un personaje de la selección del jugador. La prueba nativa
se vuelve a consultar en cada recorrido; si el objetivo desaparece o deja de
pertenecer al filtro, las acciones no se redirigen a otro personaje del mismo
nombre. El mod conserva handles, no punteros nativos entre fotogramas.

«Diálogo disponible» incluye comerciantes y otros NPC con conversación, no
identifica exclusivamente a quien acaba de llamar al jugador. Ese último caso
requeriría capturar el hablante al producirse la frase.

## Configuración y verificación

`sonar_double_tap_ms = 400`, ajustable entre 100 y 1500 ms, se ofrece en la
categoría Sonar de Ctrl+,. Requiere reinicio. Los CFG anteriores reciben el
valor efectivo en el menú sin sobrescribir el archivo instalado.

El arnés local `build/double-tap-check/run.ps1` regenera desde las fuentes
actuales el manejador, la rama de consulta de personajes, el predicado nativo,
la etiqueta y el reproductor de selección. Usa Config, Keys, L10n y Text reales;
simula reloj, mundo, consultas nativas, audio y UI. Pasan 53 comprobaciones con
teclas predeterminadas y otras 53 con Ctrl+K, tanto en inglés como en español:
212 en total. Incluyen límite de 400/401 ms, desbordamiento del reloj, otra tecla,
ventana, ausencia de diálogo, pérdida del objetivo, audio fallido y conservación
de las teclas 1–0 sin modificadores.

Release x64 v100 `/W4 /WX` compilada con cero errores y cero advertencias.
DLL SHA-256 `18C60E7C32D4A983B28463C54DD56013D5533AC0FD351F3AF279A8E355340072`.
No instalada; sin commit.

Pendiente NVDA: Alt+1 una vez y dos veces junto a varios NPC; comprobar recuento,
ping y nombre al recorrer con Re/Av Pág, hablar desde las acciones nativas y
volver a Neutrales. Estas pruebas simuladas no ejecutan Kenshi ni DirectSound.
