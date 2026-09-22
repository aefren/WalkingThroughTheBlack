# Radares por planta y lowpass

El 23 sep el jugador confirma que la corrección de los Focus funciona mucho
mejor. Solicita además que el item1 al pulsar `[ / ]` use lowpass de **500 Hz**
cuando el marker esté en otra planta. En la misma planta sigue usando el PCM
original; Re/Av Pág permanece sin filtro. Es un ajuste independiente mediante
`marker_selection_other_floor_lowpass_hz`, predeterminado a 500. Los Focus y
los cinco radares conservan 100 Hz.

Pasan 192 comprobaciones de DSP/audio con WAV reales, incluida compensación de
pitch y restauración exacta del item1 original; 27 comprobaciones de rutas de
selección/Focus y 220 de radares por planta. El jugador confirma el
funcionamiento con NVDA y autoriza el commit tras revisar el log.

Revisión del log del 23 sep, 01:43:27–01:47:06: 1.004 pulsos de Focus,
neutrales y bajas tienen corte 0 para la misma planta y 100 Hz para otra,
sin discrepancias. Item1 registra 500 Hz para Camarero a las 01:44:42 y para
Cama a las 01:45:06–01:45:12; también hay selecciones sin filtro. No aparecen
excepciones, fallos de audio/voz ni desacuerdos con los controles nativos.
El Recurso de Cobre figura no disponible en tres recorridos, sin fallo de audio.
Hostiles, aliados y peleando no emitieron pulsos en esta sesión, por lo que
este log no valida por separado esas categorías ni todos los Focus/escenarios.

Release x64 v100 `/W4 /WX` compilada sin errores/avisos e instalada mediante
dev-install. La configuración instalada no contiene anulaciones de ninguno de
los dos cortes, por lo que toma 100/500 Hz de los valores predeterminados. DLL
compilada/instalada SHA-256
`352DA1CBB917A01C0B9D94C1D5668FA08A53B659851CB43A984393A8FFA9722C`.
188 archivos protegidos conservados, incluida configuración y partidas.

El 23 sep el jugador confirma que **100 Hz** ya produce una diferencia audible
y pide mantener ese corte. Aclara que «markers» se refiere a sus sonidos
asignados Focus1–Focus7, no al pulso de selección de `[ / ]`.

Corregido: los Focus periódicos filtran otras plantas a 100 Hz y conservan el
PCM original en la misma planta. Pitch y filtro se fijan por pulso; pan y
volumen siguen actualizándose. Se conserva la cadencia y el sonido asignado a
cada marcador. La planta se relee desde su objeto nativo, con las mismas guardas
de identidad y disponibilidad. Un fallo al leer al observador detiene el audio.
`[ / ]` y Re/Av Pág recuperan exactamente la ruta original de selección sin
lowpass. Los cinco radares mantienen su corte de 100 Hz.

Pasan 220 comprobaciones de plantas, 189 de DSP/audio con los siete WAV Focus,
27 de selección y Tick de markers extraídos del código real y 48 regresiones
de audio de selección. Fronteras del juego/DirectSound simuladas. La corrección
de Focus queda pendiente NVDA; no se da por validada por la confirmación previa
del corte. Sin commit.

Corrección Focus compilada Release x64 v100 `/W4 /WX` sin errores/avisos e
instalada por dev-install. DLL compilada/instalada coinciden por SHA-256
`4D8120899FCF725596149716DEBB0FB51327BE4ED885864DEA0BC37DF33C748A`.
188 archivos protegidos conservados, incluida configuración y partidas.

## Historial de la prueba a 100 Hz

Compilación de esta prueba Release x64 v100 `/W4 /WX` sin errores/avisos,
instalada mediante dev-install. DLL compilada/instalada coinciden por SHA-256
`58E5B665E32EEC51F5CFA44D67F9D6DC693456D136BDD304F5544C5C8DEA961E`.
188 archivos protegidos conservados. Pasan 220 comprobaciones de plantas con
el nuevo corte y 101 comprobaciones existentes de DSP/audio; medición adicional
de los siete WAV a 100 Hz en `build/radar-floor-check/audit-100.ps1`.

Primera implementación del 22 sep 2026, ampliada el 23 sep a Alt+U; la
ampliación inicial a la selección de markers fue corregida como se indica arriba.

## Comportamiento

Alt+W, Alt+A, Alt+F, Alt+C y Alt+U conservan sus criterios de personajes, sonidos,
radios, interruptores y cadencias. La cobertura por distancia separa además
cada número de planta: personajes superpuestos en X/Z pero situados en plantas
0, 1 y 2 producen grupos distintos. El lector anuncia nombres y cantidades
únicamente de la planta del personaje observador seleccionado. Si allí no hay
resultados, lo dice expresamente, aunque suenen grupos de otras plantas.

Los grupos de la misma planta reproducen el PCM original. Los de cualquier
otra planta usan lowpass de 100 Hz, tanto por encima como por debajo.
`radar_other_floor_lowpass_hz` permite ajustar el corte entre 20 y 20000 Hz;
sin clave en la configuración existente se usan 100 Hz.

Alt+U usa la misma separación por planta y limita sus anuncios a la del
observador. Los markers aplican el corte a sus Focus periódicos cuando su objeto
está en otra planta. Conservan nombre, ubicación hablada y pulso item1 al
recorrer la lista con `[ / ]`. No agrupan marcadores. Re/Av Pág y construcción
conservan su audio sin filtro.

La planta procede de `Character::getFloor()`, igual que la del observador en
Navigation y la de los elementos del sonar. No se deduce de Y, de la cámara ni
del edificio. El ejecutable Steam 1.0.65 devuelve el campo nativo `floorNum`
(offset A4). Una plataforma o muralla que Kenshi clasifique como planta 0 sigue
siendo planta 0 para estos radares.

La investigación del log previo encontró a las 10:26:03 un observador en
planta 1 y un Bandido Hambriento muerto en planta 0, seguido del pulso de bajas
para el mismo identificador. El log actual muestra a las 12:00:24 un Guardia
Ninja en planta 1 desde un observador en planta 0. La planta 2 se observó en el
cursor de construcción, sin acreditar entonces un personaje en esa planta.

## Pitch y audio

DirectSound cambia el pitch modificando la frecuencia de reproducción. Para
mantener el corte audible solicitado, cada pulso filtra una copia del PCM con
`corteFuente = corteSolicitado * frecuenciaWav / frecuenciaReproducciónReal`.
El filtro de un polo usa un coeficiente con respuesta de -3 dB en el corte.
La frecuencia real entera, el pitch y el filtro quedan fijados al iniciar ese
pulso. Pan y volumen continúan actualizándose durante la reproducción. El
siguiente pulso toma los valores nuevos, incluida la planta del observador.

Nunca se filtra de nuevo una copia ya filtrada ni se altera el WAV compartido.
Una restauración del buffer conserva su PCM y frecuencia; el siguiente pulso
de la misma planta recupera exactamente el PCM original. La ruta anterior de
audio mantiene su actualización de pitch para los demás propietarios.

Las plantas de los miembros cacheados se releen antes de reproducir. Si alguien
cambia de planta, su grupo se divide sin perder turnos pendientes ni repetir
una ronda manual ya agotada; se detiene la voz antigua. Se conserva la cadencia
de combate. La siguiente consulta normal reconstruye la cobertura por distancia
y puede reunir de nuevo los grupos. El cambio de planta del observador afecta
al próximo pulso, no modifica el filtro de un sonido que ya está en curso.

## Validación y prueba pendiente

- 220 comprobaciones de radares en inglés y español: plantas 0/1/2, recuentos,
  vacíos/parciales, separación, cambios de planta, rondas y cadencia.
- 101 comprobaciones de DSP/audio: corte a 1000 Hz con pitch 0,5/1/2, conservación
  de graves, atenuación de agudos, WAV reales, restauración, pan/volumen y
  exclusión de otros propietarios. No se bloquea un buffer en reproducción.
- 13 comprobaciones de las funciones reales de selección con frontera simulada:
  marcadores arriba/abajo/misma planta, cambio de planta, Re/Av Pág sin filtro y
  guardas de identidad, validez, posición del observador y ventanas.
- 49.246 regresiones previas de radares en ambos idiomas y 48 del audio de
  selección. Las fronteras del juego y DirectSound son simuladas.
- Fuentes y ejecutables de comprobación: `build/radar-floor-check/`.

La versión del 22 sep se compiló Release x64 v100 `/W4 /WX` sin errores ni avisos e instaló mediante
`tools/dev-install.ps1`. DLL y español coinciden por SHA-256; 191 archivos
protegidos conservados, incluidos configuración, marcadores y partidas.
DLL: `740A3A9FAD8A737513F72CFCC5915B665CE2D953B379457497B02044058C0D6D`.

Ampliación del 23 sep: Release x64 v100 `/W4 /WX` sin errores ni avisos,
instalada mediante dev-install. DLL/español verificados por SHA-256 y 191
archivos protegidos conservados, incluidos configuración, marcadores y partidas.
DLL: `B948269FC3C6BFC197F11E7601DEB5AC47E05B268DCB6DC5CDB2E6D523FFC96D`.

Pendiente escuchar en Kenshi cada radar con personajes en la misma planta y
en otra, cambiar el personaje observador y comprobar escaleras durante el
automático. Confirmar que NVDA cuenta solo los de su planta y que los demás
suenan amortiguados. El log registra planta de grupo/observador, corte,
frecuencia fijada y subdivisiones. Las pruebas automáticas no sustituyen esta
validación auditiva.
