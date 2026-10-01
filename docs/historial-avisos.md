# Historial de avisos y panel de crimen

## Confirmación dentro de Kenshi (1 de octubre de 2026)

El jugador confirma que los cambios pendientes funcionan y autoriza el commit.
La DLL instalada y la compilada coinciden: SHA-256
`73852D79F6641CF16BB1F6B0CEC0FF9B9C5D371532B56E653C11418D83E9C39D`.

El log de las 08:51–09:05 registra avisos de guardado, destrucción y alarma con
`ping1` y respuestas positivas de Tolk. Alt+H abre tres filas, anuncia la guía,
recorre «Madriguera de Lobos 30 ha sido liquidado» y cierra. «Alarma elevada»
entra por `screen-with-log`, conservando la ruta con copia nativa. El panel de
crimen detecta Allanamiento pese al color `#492620(20)`, guarda personaje,
recompensa y explicación, reproduce el ping y entrega voz interruptora. También
se guardan y anuncian «Descubierto Minas Sagradas» y «Descubierto Base Militar
Sagrada». Un reset de mundo limpia cinco filas.

La confirmación es general. No documenta por separado el filtro de repetición,
los límites de capacidad, todos los ajustes, cambio de personaje, contador estable
ni una segunda aparición del mismo delito. Las secciones inferiores conservan la
evidencia de implementación y sus comprobaciones simuladas.

## Corrección del contador con color (30 de septiembre de 2026)

La captura del jugador muestra «¡Cometiendo un Crimen! (20)». La sesión iniciada
a las 16:32:52 usa la DLL `18C60E7C...`, coincidente con el build del doble toque.
El log registra el panel desde las 16:39:02.556 como `#492620(3)`, con tooltip
«En este momento, este personaje está cometiendo Robo, asegúrate de que no haya
testigos». A las 16:39:12.132 llega «¡atacadlo!» como diálogo nativo. Más tarde
el contador es `#492620(20)` y el tooltip informa que fue pillado, con recompensa
de c.1.000. El registro no demuestra por sí solo la acción exacta que activó
ese delito. Alt+H, abierto a las 16:39:22, contenía cuatro avisos de guardado y
ninguna entrada de crimen.

La causa era una comparación del contador sin retirar las etiquetas de color.
`Panels::ReadCurrent` conserva el caption renderizado; `CrimeCountdown` exigía
que empezara por `(` y rechazaba `#492620(20)`. La lectura se reintentaba en cada
fotograma, pero nunca llegaba a `Notices::Record`, al ping ni a la voz.

Ahora el detector aplica `Text::Clean` antes de validar `(N)`. Mantiene la
validación de propietario, visibilidad, nombre nativo del delito y tooltip;
no confunde una recompensa coloreada con un contador. El arnés reproduce el
fallo anterior al sustituir el contador simulado por el valor exacto del log.
La corrección pasa 237 comprobaciones por idioma (474 en total), incluidos
colores distintos, cambios de contador, etiquetas malformadas y `##` literal.
Mundo, panel, voz y audio siguen simulados; falta volver a probar con NVDA.

Release x64 v100 `/W4 /WX`: cero errores y cero advertencias. DLL corregida
SHA-256 `F760A01916755C9E9D658BB18F804827085DD2187DFFD553F905E07584212143`.
No instalada; sin commit.

## Implementación inicial

Estado de implementación del 30 de septiembre de 2026. La prueba y confirmación
posteriores se documentan arriba.

## Uso

Alt+H abre el historial de avisos, del más reciente al más antiguo. Arriba y
abajo recorren las filas; Inicio vuelve a la guía y Fin va al aviso más antiguo.
Retroceso o Alt+H cierran. Comparte el mecanismo de pausa y restauración de
teclado del historial de diálogo, pero conserva sus mensajes por separado.

Un aviso nuevo se guarda antes de anunciarse. Los avisos de crimen usan voz
interruptora; los mensajes generales usan la cola. Cada tanda pendiente reproduce
`ping1.wav` en un canal DirectSound independiente, centrado y con pitch original.
Una tecla que interrumpa NVDA no detiene ese sonido. Recorrer las filas del
historial no vuelve a reproducir el ping.

La lista abierta es una copia estable: los avisos que lleguen durante la lectura
se guardan y producen el ping, pero no desplazan las filas ni interrumpen su voz.
Cerrar y volver a abrir incorpora esos avisos a la lista. Por defecto conserva
100 mensajes durante la partida; título y reset de mundo vacían el historial y
registran el motivo. Reconstruir el HUD no lo borra. No se persiste entre sesiones.

## Fuentes nativas

Se interceptan las dos entradas de `GameWorld` al `MessageRoller`:

- `showPlayerAMessage`: ya no exige estar dentro del descubrimiento de un
  asentamiento. Copia todos sus textos no vacíos después del original.
- `showPlayerAMessage_withLog`: conserva tanto el aviso visual como la copia que
  Kenshi escribe en `ManagementScreen::addMessage`. Una guarda por hilo y texto
  exacto evita pronunciar dos veces esa copia. El aviso figura en Alt+H y su
  entrada nativa de diálogo sigue figurando en Alt+D.

La inspección del ejecutable Steam 1.0.65 resuelve las entradas en RVA 0x723ED0 y
0x723EF0. Ambas llegan a la rutina del roller en 0x723A00; la segunda llama a
`addMessage` con remitente vacío y color 2. `showPlayerAMessageD` es un retorno
sin presentación visual en esta versión. No se engancha.

Los mensajes pueden proceder de hilos distintos. `Notices::Record` copia y
protege historial y pendientes con SRWLOCK. La presentación y el audio se ejecutan
en el hilo de UI, tras el HUD o desde el evento de fotograma de MyGUI cuando no
hay HUD. Este último permite entregar avisos del editor/título.

Esta cobertura corresponde a los avisos del roller. No convierte cada caption,
tooltip o ventana de Kenshi en un aviso automático.

Kenshi filtra duplicados dentro de su cola visual. El hook observa solicitudes;
el historial añade una ventana configurable de 4 segundos para textos idénticos,
incluso si hubo otro aviso intermedio. Este filtro no pretende reproducir el
estado interno de la cola visual. Las transiciones de crimen no pasan por él.

## Panel de crimen

`CrimeNotice::Tick` lee el personaje del jugador seleccionado tras la actualización
nativa del HUD. Verifica visibilidad de `BountyPanel`/`BountyText` y propietario
del `DatapanelGUI`; no atribuye a un personaje la ficha de otro.

El seguimiento distingue delito y fase del tooltip. En Steam 1.0.65,
`Character::getGUIData` usa `crimeExpiry > 3` para elegir la explicación de
«descubierto cometiendo» frente a «cometiendo actualmente». Ese umbral reproduce
la decisión nativa; no es un cálculo independiente de si un guardia lo ha visto.
El valor numérico del contador queda fuera de la comparación.

Al cambiar el estado se actualiza el panel con su productor nativo y se copia la
fila cuyo valor tiene la forma `(N)` y cuya descripción incluye el nombre
localizado del delito. Se pronuncian nombre del personaje, cabecera y tooltip.
Esto evita confundir las otras filas que comparten el banner, como recompensa o
esclavitud. No requiere hover ni guarda punteros entre fotogramas. Una lectura
incompleta no marca el estado como anunciado y puede reintentarse.

El observador sigue disponible durante pausa; reinicia el seguimiento al cambiar
entre personajes del jugador o de mundo. Delito cero permite anunciar una nueva
aparición del mismo delito. La reconstrucción ordinaria del HUD conserva el estado.

## Configuración

`key_notices = alt+h` permite cambiar el atajo. Ctrl+, incluye cuatro opciones
nuevas en Voz, registro y entorno, con aplicación tras reiniciar:

| Clave | Predeterminado | Rango/efecto |
| --- | --- | --- |
| `notices_speak` | true | Voz automática; no desactiva historial ni ping |
| `notices_history` | 100 | De 1 a 1000 mensajes |
| `notices_repeat_ms` | 4000 | De 0 a 60000 ms; 0 desactiva el filtro de repeticiones |
| `notices_ping_volume` | 100 | De 0 a 100; 0 silencia únicamente el ping |

Los CFG instalados anteriores reciben valores efectivos como respaldo en el
menú, sin requerir sobrescribir su archivo. `journal_speak` continúa controlando
el diálogo; los avisos con copia nativa en diálogo se pronuncian una sola vez
según `notices_speak`.

`ping1.wav` es PCM mono de 16 bits, 48 kHz y 22.283 muestras (0,464 s). Se incluye
en las listas de instalación de desarrollo, instalador y empaquetado de release.

## Verificación y límites

El arnés local se regenera desde las fuentes actuales mediante
`build/notices-check/run.ps1`: compila Notices, Journal, Config, Keys, Ring, Text,
KeyValues y L10n, además de los hooks y el observador de crimen actuales con
frontera nativa simulada. Se ejercitan teclado predeterminado y personalizado,
voz desactivada, ping silenciado, historial limitado, revisión congelada, reset,
propietario incorrecto, carga, NPC, tooltip ausente y contador cambiante.

Pasan 217 comprobaciones en inglés y 217 en español. No ejecutan el MyGUI real,
DirectSound ni NVDA. La compilación de la DLL y el empaquetado del sonido no
sustituyen la prueba dentro de Kenshi.

Release x64 v100 `/W4 /WX`: cero errores y cero advertencias. DLL compilada
SHA-256 `F724C4D28FD728A618E063B38ADA29EA478684A1C7729F1D6B43EDCE53DDCF77`.
La revisión final instalada y confirmada se documenta al principio.

Siguen sin evidencia separada: interrupción deliberada de la voz, contador estable,
repetición del mismo texto, cambio de selección, carga y nueva aparición del mismo
delito, además de los límites y ajustes configurables.
