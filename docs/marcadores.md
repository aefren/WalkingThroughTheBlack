# Marcadores sonoros de favoritos

Implementados el 8 sep 2026. El jugador confirma el modelo de paneo/pitch;
el nuevo escalonado está pendiente de validación auditiva con NVDA.
El jugador autoriza el commit el 9 sep 2026. Esa autorización no añade una
confirmación auditiva específica del escalonado a las pruebas documentadas.

## Uso

1. Seleccionar un objetivo en Alt+A, con Re/Av Pág en el sonar integrado o con
   Ctrl+Re/Av Pág en los objetos del explorador.
2. Alt+F abre sus sonidos: Focus 1, Focus 2, Focus 3, Focus 4, Focus 5, Focus 6 y Focus 7. Arriba/abajo recorren
   las opciones; Intro o Espacio eligen; Retroceso cancela. Si el objetivo ya
   tiene marcador, aparece también Desactivar marcador. Cambiar el sonido no
   añade otro favorito para la misma identidad.
3. `[` y `]` recorren circularmente los favoritos. Leen nombre actual, reloj,
   metros, diferencia de piso/altura, sonido y posición en la lista. Re Pág y
   Av Pág conservan su recorrido del sonar.
4. Intro camina al favorito; Mayús+Intro abre sus órdenes; D describe;
   F1/numérico 5 repite. Las flechas y la navegación de sonar/explorador
   devuelven el foco a esos cursores. Girar la cámara conserva el favorito.

Un objetivo descargado, desaparecido o que ya no es físico deja de sonar.
Conserva su puesto y se anuncia como no disponible. Alt+F permite desactivarlo
desde la lista de favoritos. No se sustituye por otra persona u objeto, ni
siquiera con el mismo nombre. Las escaleras geométricas sin `hand` no se marcan.
Además, el sonido exige que el objetivo aparezca en los resultados actuales
de su categoría del sonar. Si deja de aparecer, se corta el sonido en curso y
se descarta su turno pendiente, aunque el objeto siga cargado y sea físico.
El favorito se conserva y vuelve a sonar por turnos si reaparece en el sonar.
Cambiar la categoría que se está recorriendo no silencia otros favoritos.

## Sonido

Todos los marcadores disponibles tienen turno, independientemente de la
selección. Sus inicios se separan al menos 500 ms (`marker_stagger_ms`).
Cada marcador vuelve a estar listo un segundo después de sonar si está hasta
200 m inclusive, o dos segundos después si está más lejos. Si el turno está
ocupado, espera: se atiende primero al que lleva más tiempo listo, y el orden
de la lista desempata. No dependen de F2/F3/F4.

Dos cercanos pueden alternarse cada medio segundo y repetir cada segundo.
Con tres listos a la vez, empiezan a los 0, 0,5 y 1 segundos; el primero repite
a partir de 1,5 segundos. Con más marcadores, la cadencia individual se alarga
lo necesario para respetar los turnos. El escalonado separa los inicios,
sin depender de la duración del WAV ni bloquear el hilo del juego.

El origen es el personaje seleccionado y el eje lateral es el rumbo horizontal
de la cámara, como se propuso durante el diseño. El zoom o la inclinación de la
cámara no cambian el origen ni la altura. Cambiar de personaje actualiza el
oyente, conservando los favoritos. La distancia se mide horizontalmente y con
`sonar_units_per_metre`, como el sonar; no representa longitud de ruta.

- Paneo angular estéreo de potencia constante, siguiendo Godot 4.6.
  Las 12 (0) y las 6 quedan centradas; las 9, a la izquierda; las 3, a la
  derecha. Las posiciones intermedias se interpolan continuamente por su
  ángulo real, sin redondear a horas. `marker_panning_strength = 1.0` lleva
  9/3 al extremo; 0 conserva ambos canales iguales. El mismo rumbo produce
  el mismo paneo a cualquier distancia.
- Pitch por distancia delante/detrás, proyectada sobre el rumbo horizontal
  de la cámara. `marker_pitch_scale = 1.0` conserva el tono base. Por elección
  del jugador, cada 100 metros hacia delante suben una octava; hacia atrás
  la bajan. El cambio es continuo y lineal en semitonos: a +50 m es ×√2 y
  a −50 m, ×√0,5. A los lados el tono es neutro. La frecuencia final conserva
  el límite absoluto de ×0,5 a ×2, también al modificar el tono base.
- Volumen: amplitud lineal `max(0.1, 1 - metros / 200)`.
  Pierde 0,1 cada 20 m de forma continua: a 20 m es 0,9; a 100 m, 0,5;
  desde 180 m permanece en 0,1. La distancia no silencia un objetivo disponible.

La altura sigue disponible en la lectura hablada, pero no altera la mezcla.
`pitch_scale` tiene el significado de multiplicador de frecuencia de Godot;
la curva por distancia delante/detrás es una adaptación específica del mod,
no una función de posicionamiento que Godot aplique automáticamente.

La pausa elegida con Espacio conserva los sonidos. Ventanas, listas, diálogo,
edición de texto, modo editor y pérdida de primer plano los suspenden. Al volver
al mundo, los marcadores audibles vuelven a tomar turnos. Una consulta de voz no
interrumpe los efectos. El menú usa la pausa temporal compartida; dentro de
Alt+A devuelve al mismo sonar sin liberar la sesión que este ya tenía.

`MarkerAudio` reproduce los WAV mono PCM de 16 bits mediante búferes de software
independientes de DirectSound, sin hilos que consulten el juego ni bibliotecas
adicionales que instalar. Calcula las ganancias estéreo de potencia constante
y las convierte a la atenuación logarítmica de la API. `SetVolume` incluye
la ganancia del canal más fuerte y `SetPan`, la proporción del otro canal.
Así el centro no añade 3 dB al sonido: a volumen 1 reparte aproximadamente
0,707 por canal. Actualiza paneo, pitch y volumen durante el sonido.
Un fallo se anuncia, detiene ese marcador y permite reintentar eligiendo su tag.
Los archivos inválidos o ausentes no se anuncian como marcados correctamente.

Referencias: [AudioStreamPlayer3D de Godot](https://docs.godotengine.org/en/stable/classes/class_audiostreamplayer3d.html),
[ley estéreo de Godot 4.6](https://github.com/godotengine/godot/blob/4.6-stable/scene/3d/audio_stream_player_3d.cpp#L140)
y [IDirectSoundBuffer::SetPan, Microsoft](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/mt708938(v=vs.85)).

## Persistencia y configuración

Los favoritos viven en `mods/WalkingThroughTheBlack/markers/`, compartidos entre
los guardados vinculados de una misma partida. Conservan `hand`, id FCS, nombre de consulta y
tag. La resolución exige un objeto válido y el mismo id FCS; no usa el nombre
como identidad ni guarda punteros. El constructor nativo `hand(GameData*, type)`
recupera el handle serializado mediante `GameData::getHandle`.

Las modificaciones se guardan al elegir o desactivar el tag. Una partida nueva
sin guardar los conserva en memoria hasta su primer guardado. `saveGame`
vincula también guardar como, guardado rápido y autoguardado a la misma lista;
`loadGame` recupera la versión más reciente de esa lista, incluidas eliminaciones
y cambios de tag realizados desde otro guardado vinculado. El reset del mundo
limpia las identidades; importar una partida empieza sin marcadores para evitar
reutilizar identidades reconstruidas. No se escribe en archivos de guardado.

Ambos hooks conservan argumentos, número de llamadas y resultado nativo. Solo
persisten o recuperan tras retorno cero. Se inspeccionó el ejecutable que usa
RE_Kenshi 1.0.68: `saveGame` devuelve 0 en el camino normal y 1 en el de error;
`loadGame` devuelve la negación de la bandera de éxito. Estas direcciones no se
codifican en el plugin: los hooks se resuelven por KenshiLib.

El archivo auxiliar usa versión y longitudes verificadas, valida duplicados y
comprueba la clave completa además del hash del nombre de archivo. Escribe un
temporal y lo reemplaza al terminar. Los fallos de lectura/escritura se anuncian.
Reinstalar conserva estas listas y el CFG anterior.

El identificador de campaña se genera con `CoCreateGuid` y vive solo en el mod.
Cada ubicación/nombre de guardado tiene un enlace `.dat.link`, con clave completa
y versión WTL1, hacia un archivo WTM1 compartido. Primero se escribe la lista y
después el enlace; ambos usan temporales y reemplazo al completar. Un enlace
dañado o una lista compartida ausente se anuncian como error, sin recuperar
automáticamente favoritos antiguos ni guardar una lista vacía en otro destino.
Una partida nueva o importación obtiene otro identificador, incluso al reutilizar
quicksave; los demás guardados conservan su campaña anterior.

Los WTM1 anteriores se migran al cargarlos por primera vez y permanecen intactos.
No se infiere parentesco por nombres de archivo, personajes u objetos: los
guardados antiguos sin enlace empiezan separados hasta vincularlos expresamente
o volver a guardarlos desde una sesión ya vinculada. Mover, renombrar o reemplazar
guardados fuera del juego no actualiza estos enlaces; tampoco se detecta una
sobrescritura realizada sin el mod activo. No se añade información a la partida.

Valores configurables: `key_marker_menu`, `key_marker_previous`,
`key_marker_next`, `marker_panning_strength` (1.0, de 0 a 1),
`marker_pitch_scale` (1.0, de 0,5 a 2), `marker_pitch_distance_metres` (100 por
octava), `marker_fade_metres` (20 por 0,1),
`marker_near_metres` (200), `marker_near_ms` (1000), `marker_far_ms` (2000)
y `marker_stagger_ms` (500, rango 1–10000 ms entre inicios).
El límite de una octava en cada sentido y el volumen mínimo de 0,1 son fijos.
Un `marker_fade_metres` explícito conserva su valor; si falta, se usan 20 metros.
Las configuraciones anteriores
usan estos valores predeterminados sin necesidad de sobrescribirlas.
Los decimales del CFG usan punto. Los valores inválidos conservan el valor
predeterminado y los que exceden el rango se limitan y registran. Las claves
anteriores `marker_pan_metres` y `marker_pitch_metres` se ignoran, con aviso
en el log, para que una configuración antigua no recupere el modelo retirado.

## Pérdida tras reconstruir el HUD y listas compartidas, 9 sep 2026

El jugador informa de dos favoritos desaparecidos al volver a cargar. El log
actual, 09:27, muestra Continue → autosave0 → `loaded 0` → `No markers`.
El archivo auxiliar de autosave0 contiene cero registros y fue escrito a las
08:32:57; quicksave conserva Slavemonger e Iron Resource, ambos Focus 1.

La salida de log conservada en la tarea «Investiga recoger mineral minado»
permite recuperar el tramo anterior: a las 08:22:49 se cargan dos favoritos de
quicksave; ambos siguen emitiendo pulsos hasta las 08:23:16. A las 08:23:17 se
registra de nuevo el HUD. `Hud::Register` llamaba incondicionalmente a
`Markers::Reset`, borrando favoritos y asociación de guardado. `save.log`
registra a las 08:32:57 el autoguardado de esa sesión en autosave0. El defecto
estaba en tratar cada reconstrucción de MainBarGUI como un cambio de mundo;
el guardado posterior conserva el vacío creado por ese reinicio.

`Markers::HudRebuilt` cierra el menú, libera su foco y suspende el audio y las
esperas, conservando favoritos, asociación de campaña y plazo entre inicios.
Los hooks de título/reset/carga siguen limpiando el mundo correspondiente.
El log distingue reconstrucción con recuento conservado y reset con motivo.
El jugador pide además compartir los favoritos dentro de una misma partida:
la persistencia anterior por instantáneas independientes queda sustituida por
los enlaces descritos arriba.

427 comprobaciones temporales ejecutan el código real de marcadores,
almacenamiento y `Hud::Register`, con Kenshi, audio y reloj simulados. Pasan
sin fallos: reconstrucción antes/después de carga, ambas pausas, menú abierto,
sonidos escalonados, autoguardado posterior, cambios y eliminación desde otro
guardado, primer guardado y reutilización de quicksave en otra campaña.
Con el `Markers::Reset` anterior en el mismo Register reaparecen 13 fallos
(423 comprobaciones: desaparecen también pulsos que se habrían comprobado).
La migración conserva originales y se rechazan destinos compartidos ausentes,
identificadores inválidos y un guardado posterior a una carga malformada.
La simulación no comprueba los hooks completos ni la salida de NVDA en Kenshi.

La recuperación explícita usa `tools/dev-install.ps1 -MarkerCampaignRecovery`
y `tools/_marker-campaign.ps1`: un plan con GUID, archivos auxiliares fuente y
destinos y SHA-256 previamente revisados. Valida formato, claves y contenido
antes de crear archivos, rechaza destinos distintos, conserva todos los WTM1
antiguos y registra lo creado en un manifiesto `.recovery.json`. Es idempotente
y exige Kenshi cerrado. No lee ni escribe partidas nativas. El plan de esta
sesión toma los dos favoritos de quicksave y vincula los cuatro guardados:
save.log documenta autosave1 → autosave2 a las 23:17, autosave2 → quicksave
a las 23:26 y quicksave → autosave0 a las 08:32. No se unen los antiguos
Nomad Animal Trader/Ninja Guard a la lista más reciente.

La recuperación en una carpeta simulada pasa dos ejecuciones consecutivas.
Un proceso independiente con `MarkerStore.cpp` real verifica 20 condiciones:
los cuatro enlaces apuntan a la misma lista y devuelven las dos identidades,
nombres y tags esperados. Release x64 v100 /W4 /WX compilada sin errores ni
avisos. Instalada mediante dev-install con la recuperación explícita y Kenshi
cerrado. El lector real pasa las mismas 20 condiciones sobre la carpeta instalada.
DLL, español y tres Focus coinciden por SHA-256. Los 136 archivos protegidos
(127 archivos de partidas, cuatro WTM1 antiguos, CFG/preferencias del mod y tres
externos) conservan sus hashes; solo se añaden la lista compartida, cuatro
enlaces y el manifiesto. Windows PowerShell 5.1 comprueba también repetición
idempotente y rechazo de fuente cambiada, enlaces en conflicto y rutas inválidas.

Pendiente con NVDA: Continue → recorrer con corchetes los dos favoritos,
guardar rápido y volver a cargar; cargar otro guardado vinculado y comprobar
que conserva modificaciones y bajas, también después de reiniciar Kenshi.
Verificar reconstrucción del HUD sin pérdida de lista, menú abierto, ambas
pausas y una nueva partida/importación separada. Un objetivo fuera del sonar
debe conservarse en favoritos pero permanecer en silencio. Sin commit hasta
la confirmación del jugador.

El jugador confirma haber probado la corrección y autoriza el commit el 9 sep
2026. La sesión 09:48–09:50 corrobora la carga de dos favoritos desde autosave0
con el identificador compartido recuperado y pulsos de Iron Resource. Esta
confirmación sustituye el estado pendiente general anterior; no documenta por
separado todos los casos de reconstrucción, eliminación, importación y pausas.

## Volumen mínimo y atenuación revisada, 9 sep 2026

Por petición del jugador, la pérdida de amplitud pasa de 0,1 cada 50 metros a
0,1 cada 20, conservando la interpolación continua. El mínimo fijo es 0,1:
se alcanza a 180 metros con el ajuste predeterminado y permanece al alejarse.
Esto sustituye el silencio a 500 metros de las pruebas históricas siguientes.
Se cambia `MarkerMath::Calculate` y el valor predeterminado y distribuido de
`marker_fade_metres`. Los objetivos no disponibles siguen deteniéndose;
paneo, pitch, turnos, cadencias y persistencia conservan su funcionamiento.

330 comprobaciones temporales con el código real de marcadores, configuración,
teclas y almacenamiento, sustituyendo los límites del juego/audio y el reloj,
pasan sin fallos. Incluyen 19 distancias para cada Focus, ambos lados de 20 y
180 metros, retorno desde lejos, actualización de volumen durante la espera,
turnos a 500 metros, objetivos desaparecidos, guardas, errores y configuración
personalizada. No comprueban la salida auditiva de Kenshi.

Release x64 v100 con /W4 /WX compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1` con Kenshi cerrado. DLL, español y tres Focus coinciden
por SHA-256. Los ocho archivos protegidos (CFG, preferencias del sonar, tres
archivos externos y tres auxiliares de favoritos) conservan sus hashes.
El CFG instalado no contiene `marker_fade_metres`, por lo que usa el nuevo
valor predeterminado sin sobrescribir ajustes. Pendiente de prueba auditiva:
marcar con Alt+F, acercarse y alejarse, comprobar volumen a 20/100/180 metros
y que continúa al mínimo más allá de 500 metros si el objetivo está disponible.
El jugador autoriza el commit de esta revisión el 9 sep 2026. La autorización
no documenta por separado la prueba auditiva de estos límites.

## Silencio al desaparecer del sonar, 9 sep 2026

El jugador informa de que un objetivo sigue sonando después de desaparecer
de la lista del sonar. La guarda anterior solo exigía resolver el mismo
`hand`/id FCS y que el objeto fuera físico; eso no prueba su detección actual.

`Markers::Tick` consulta ahora `Sonar::FindAvailableTargets` antes de actualizar
o iniciar sonidos, en cada actualización del mundo que permite audio. La
consulta reutiliza `Query`: detección nativa, radio, categoría actual, puertas
de edificios, escaleras que ocupan filas, orden y límite final de resultados.
Los aliados conservan la excepción de radio de su lista real. No equivale a
comprobar solo distancia ni a buscar el nombre; compara objetos resueltos
durante la llamada, sin guardar punteros ni usar igualdad de `hand`.

Se consulta una vez cada categoría representada en los favoritos, sin cambiar
la categoría/fila/foco del jugador. Se omiten descripciones y ubicación hablada;
sin favoritos o con audio suspendido no hay barrido. El objeto ausente detiene
su búfer y pierde la espera, sin consumir el turno de otros. Al reaparecer
conserva tag y favorito y vuelve con mezcla actual y separación entre inicios.
Una excepción de consulta detiene todos los sonidos. El log registra los
cambios de disponibilidad con `sonar=yes/no`. La navegación, órdenes y lectura
hablada de favoritos conservan sus guardas anteriores; esta corrección limita
su sonido.

392 comprobaciones temporales del código real de marcadores, con audio,
consulta del sonar, reloj y Kenshi simulados, pasan sin fallos. Incluyen los
tres Focus, ambas pausas, corte de un búfer en curso, ausencia prolongada,
cancelación de espera sin bloquear a otros, retorno, guardado/carga mientras
está ausente, eliminación, suspensión y excepción de consulta.

Otras 826 comprobaciones ejecutan las funciones reales de consulta, ordenación,
recorte y pertenencia extraídas de Sonar.cpp, con API nativa y clasificación
simuladas. Contrastan pertenencia frente a las doce listas, límites de 1 a 6
filas, nombres repetidos, distancia vertical, detección perdida con objeto
cargado, invalidez, cambio de observador/categoría, puertas y escaleras, y una
sola consulta para varios favoritos de la misma categoría. No miden detección
ni coste por fotograma en una partida real.

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada con
`tools/dev-install.ps1`, con Kenshi cerrado. DLL, español y Focus comprobados
por SHA-256; nueve archivos protegidos (CFG, preferencias, cuatro auxiliares
de favoritos y tres externos) conservados. Pendiente de prueba con NVDA:
marcar un personaje u objeto, dejar que salga del sonar y comprobar silencio
completo, mientras otro favorito presente sigue sonando; volver a detectarlo
y comprobar que recupera su sonido por turnos.
El jugador autoriza el commit el 9 sep 2026. Esa petición no documenta
por separado la prueba auditiva de estos casos.

## Verificación histórica

La primera batería temporal ejecutó 702 comprobaciones con el código real de
marcadores, configuración, teclas, localización, distancias y almacenamiento,
sustituyendo solamente el límite del juego/audio y el reloj. Detectó seis
fallos en las posiciones anunciadas: `Ring::Position` contaba una guía que estas
listas no tienen. Corregido el recuento, pasan las 702 comprobaciones.
La batería ampliada pasa 708: añade conservación de un archivo dañado y
cadencias al desbordar el reloj de Windows. Otras 35 ejecutan `MarkerAudio.cpp`
con el límite DirectSound simulado: leen los tres WAV originales, verifican
búferes independientes, conversiones de paneo/volumen, ambas octavas, cambios
durante la reproducción, silencio, recuperación de búfer, errores y liberación.
Incluyen siete archivos ausentes o inválidos rechazados. Las 18 claves nuevas
y sus parámetros coinciden en inglés/español. Scripts de instalación y
empaquetado analizados; los tres Focus están incluidos en sus manifiestos de
archivos. Estos controles no comprueban el dispositivo de audio real.

Release x64 v100 con /W4 /WX compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1` con Kenshi cerrado. DLL, español y los tres Focus
instalados coinciden por SHA-256. CFG del jugador, `sonar-settings.cfg`,
`Plugins_x64.cfg`, `data/mods.cfg` y `RE_Kenshi.ini` conservan sus hashes.
Sin commit: falta la confirmación auditiva del jugador.

### Informe de sonido centrado, 8 sep, sesión de las 21:56–22:00

El jugador informa de ausencia de paneo, pitch y volumen para Mercenary:
11 o'clock, 100 metres, 20 metres above, Focus 1, 2 of 2. Confirma que solo
probó ambos favoritos con Focus 1. El log calcula para Mercenary paneo −11,964,
pitch ×1,260 y volumen 0,800; simultáneamente Nomad Animal Trader, a 4,528 m,
usa paneo −0,688, pitch ×1,018 y volumen 0,991. El log inicial solo registraba
el cálculo: no demostraba qué retenía DirectSound ni qué salía por audio.

Una prueba temporal del código real, compilada con v100 y usando DirectSound
de Windows, verifica 18 lecturas nativas de paneo, frecuencia y volumen,
incluidos los tres WAV y ambos límites de octava. Sin fallos. Otra prueba
reproduce Focus 1 mediante el mismo código y captura exclusivamente su propio
proceso con el loopback de Windows. Solo sustituye la ventana por una oculta y
habilita GLOBALFOCUS en el programa de prueba para sonar en segundo plano;
el plugin conserva sus guardas originales. La salida aislada de Mercenary
pasa de 659,9 a 831,3 Hz, presenta una relación derecha/izquierda de 0,881
—unos 1,1 dB— y una amplitud estimada de 0,813 respecto del caso neutro, tras
compensar su duración por pitch. La mezcla de ambos tiene el pico dominante
a 673,1 Hz, próximo al Nomad, y solo 0,36 dB entre canales.

Estas mediciones apoyan la superposición como explicación del centro percibido;
no descartan un comportamiento distinto dentro de Kenshi. El criterio inicial
de silencio exacto en el canal opuesto al pan extremo resultó demasiado estricto:
la captura conserva transitorios inferiores al 0,007 % de la energía del canal
activo. No se altera el audio para cumplir ese criterio artificial.

Se añade diagnóstico después de Play: GetPan, GetVolume y GetFrequency,
valores solicitados frente a devueltos e identificación de la voz vinculada al
objetivo. Solo escribe al cambiar valores, en la primera reproducción o ante
discrepancias/errores. No modifica escalas, mezcla, sonidos ni cadencias.
La batería existente de audio pasa sus 28 casos principales con este diagnóstico.
Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada por
`tools/dev-install.ps1`. DLL, español y Focus coinciden por SHA-256;
los cinco archivos de configuración protegidos y el auxiliar con los dos
favoritos de autosave1 conservan sus hashes. La comparación auditiva local
está en `build/marker-audio-check/comparacion-focus1.wav`: dos pulsos neutros,
dos de Mercenary y dos de ambos, sin normalizar niveles entre casos.
La prueba posterior del jugador confirma que Mercenary solo sí tiene paneo.
Después pide sustituir el modelo por paneo angular como Godot y corregir
el pitch a delante/detrás; este cambio se describe a continuación.

### Paneo angular y pitch delante/detrás, 8 sep

Se sustituye la relación de metros laterales por la ley estéreo angular de
Godot 4.6, con fuerza 1.0. El pitch deja de consultar la altura y usa distancia
con signo hacia delante/detrás; tono base 1.0 y una octava cada 100 metros,
elegida explícitamente por el jugador. Se mantiene la atenuación por distancia,
cadencias, reproducción simultánea, selección, guardas y persistencia. El log
añade metros laterales y frontales a la identidad y los controles nativos.

2079 comprobaciones temporales del código real con los límites del juego/audio
simulados pasan sin fallos: ángulos a distintas distancias, ley de canales
contrastada con la expresión independiente del coseno del semiángulo, potencia
constante dentro de la precisión de DirectSound, rotación de cámara, origen en
el personaje, independencia de altura, ambos límites de pitch, volumen,
cadencias y regresión de listas/guardado. Pasan los 28 casos existentes de la
capa de audio. Doce procesos prueban CFG ausente/antiguo, decimales, límites,
NaN/infinito y entradas mal formadas. Dieciocho comprobaciones con DirectSound
real y v100 devuelven los controles esperados, incluido el centro a −3,01 dB.
Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1`, con Kenshi cerrado. DLL, español y tres Focus coinciden
por SHA-256; CFG, preferencias del sonar, tres archivos externos y el auxiliar
de favoritos conservan sus hashes. El CFG instalado usa los nuevos valores
predeterminados aunque todavía no contenga sus claves.

El jugador confirma que el nuevo modelo funciona. El log de las 22:53 muestra
Mercenary y Nomad Animal Trader con paneos y distancias frontales diferentes,
pero aún con inicios separados solo 8–9 ms. Después solicita medio segundo
de escalonado. La confirmación general no documenta por separado todas las
posiciones del reloj, límites de distancia ni restauraciones de partida.

### Escalonado entre marcadores, 8 sep

Cada favorito conserva como máximo un pulso pendiente. El más antiguo listo
obtiene el siguiente turno de 500 ms; los retrasados tienen prioridad sobre
los que acaban de completar su cadencia, evitando que los dos primeros tapen
siempre al resto. El siguiente plazo se cuenta desde la reproducción efectiva.
No se acumulan repeticiones atrasadas durante un fotograma largo.

Mientras espera, su paneo, pitch y volumen se actualizan con la posición
actual. Silencio por distancia, desaparición, datos inválidos, eliminación,
cambio de tag o suspensión descartan la espera correspondiente. Un fallo de
audio no consume un turno exitoso. Volver rápidamente de un menú conserva
la separación desde el último inicio; cargar/resetear reinicia el estado.
La cola temporal no se guarda en el archivo de favoritos. El log añade
`waited_ms` y `gap_ms` para contrastar espera y separación.

2080 comprobaciones temporales de regresión del código real, con límites del
juego/audio simulados, sin fallos. Otras 207 comprueban específicamente turnos:
uno cercano/lejano, dos tags iguales, tres y diez marcadores, variaciones entre
fotogramas, distancias mixtas, eliminación, desaparición, regreso al radio,
posición actual al sonar, datos inválidos, cambio de distancia, pausa de audio,
fallo de reproducción, cambio de tag, fotogramas tardíos, desbordamiento del reloj
y tiempo consumido por la llamada de audio. No se modifica la mezcla que el
jugador acaba de confirmar. Sin commit; falta oír el escalonado en Kenshi.
Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1` con Kenshi cerrado. DLL, español y tres Focus coinciden
por SHA-256; CFG, preferencias del sonar, favoritos y tres archivos externos
conservan sus hashes. El CFG anterior usa 500 ms por defecto.

Pendiente con NVDA: marcar objetos/personajes en las tres interfaces; oír los
tres Focus por turnos; comprobar separación entre inicios, volumen y distancias
200/500; modificar y quitar tags pendientes; recorrer en ambos sentidos;
caminar y abrir órdenes; cambiar de personaje; cerrar menús en pausa y en marcha;
perder/recuperar primer plano; guardar, reiniciar Kenshi y cargar la misma partida,
otra partida, un autoguardado y un guardado con otro nombre. La simulación y la
compilación no verifican la identidad restaurada ni la percepción auditiva real.
