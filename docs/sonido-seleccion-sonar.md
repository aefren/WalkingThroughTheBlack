# Sonido al seleccionar un elemento del sonar

## Acceso directo a aliados con { y } (20–21 sep 2026, pendiente NVDA)

`{` y `}`, configurables mediante `key_sonar_ally_previous` y
`key_sonar_ally_next`, fijan el sonar integrado en Aliados y recorren sus filas
en ambos sentidos. La consulta procede de `getAllPlayerCharacters()`: reúne los
personajes de todos los escuadrones, no aplica el radio del sonar y omite solo al
personaje que sirve de observador, igual que la categoría Aliados existente.

El recorrido conserva identidad, orden por distancia, vuelta entre extremos,
pulso espacial `item1.wav`, lectura, repetición, descripción, estadísticas,
acción predeterminada y menú contextual del sonar. Al entrar desde otra categoría
empieza por el primer aliado en `}` o el último en `{`, sin reutilizar el índice
de un edificio u otro objetivo anterior. Una lista vacía detiene el pulso y dice
el recuento nativo de aliados.

Los valores predeterminados son `shift+leftbracket` y `shift+rightbracket`: las
llaves son asignaciones desplazadas exactas, mientras `leftbracket` y
`rightbracket` siguen recorriendo favoritos. Ambas parejas conviven sin quitarse
teclas y continúan siendo configurables.

Desde el 21 de septiembre, Inicio/Fin omiten Aliados además de las categorías
vacías. Conservan el orden circular entre las otras once categorías. Si ninguna
tiene resultados, lo dicen sin afirmar que tampoco existan aliados. Alt+A sigue
abriendo en Aliados y permite recorrer todas las categorías con izquierda/derecha;
Re/Av Pág conserva el filtro enfocado y las llaves siguen siendo la ruta directa.

La frontera real de Config/Keys pasa 16 comprobaciones con valores predeterminados
y 19 con configuración personalizada. Verifica la separación entre llaves y
corchetes, la reasignación y la conservación de Re/Av Pág.
También pasan 167 comprobaciones por idioma de acción y localización.
Release x64 v100 con `/W4 /WX`: cero errores y cero avisos. Instalada mediante
`tools/dev-install.ps1`; la DLL compilada y la instalada comparten SHA-256
`C515826AF5D16C841F9B95ACA8BABCF05F80ED7EC283028EFE7E9067B8780C9A`.
La frontera no ejecuta `getAllPlayerCharacters()` ni objetos reales de Kenshi.

Pendiente con NVDA: confirmar varios personajes repartidos entre al menos dos
escuadrones, ambos sentidos, vuelta entre extremos, entrada desde otra categoría,
pulso espacial, lectura y una acción sobre el objetivo retenido.

## Extensión a marcadores con [ y ] (17 sep 2026, funcionamiento confirmado)

`[` y `]`, o las asignaciones de MarkerPrevious/MarkerNext, solicitan ahora
el mismo pulso único `item1.wav` antes de anunciar el favorito seleccionado.
Markers conserva su comprobación del handle y base guardados; Sonar revalida
el objetivo físico y lee su posición actual mediante el mismo PlaySelection
que Re/Av Pág. Posición del personaje, orientación de cámara y ajustes `marker_*`
son los mismos, sin duplicar el cálculo espacial.

Ambos recorridos comparten el canal SonarSelection: pulsar cualquiera de esas
teclas corta el pulso previo. También se corta si la lista está vacía o el
favorito ya no está disponible. Repetir la lectura no genera otro pulso.
Los Focus periódicos de favoritos y los radares conservan sus canales y cadencias.
Se reutilizan las guardas de mundo, menús, foco, teclado y Reset del sonar.
No se cambia ningún WAV, tecla, traducción ni archivo de favoritos.

Las 63 comprobaciones existentes de `build/focus67-check/run-audio.ps1` pasan
con MarkerAudio.cpp y WAV reales sobre un controlador DirectSound simulado.
Cubren posicionamiento, pulso único, corte y aislamiento entre propietarios;
no prueban las pulsaciones ni los objetos nativos de Kenshi.

Compilación Release x64 v100 /W4 /WX finalizada el 17 sep: cero errores y
cero avisos. Instalada mediante tools/dev-install.ps1; DLL, español e item1
coinciden por SHA-256 y 22 archivos de configuración/favoritos conservan sus
hashes. Log de compilación: build/marker-selection-build.log.

El 17 de septiembre el jugador confirma que funciona bien y autoriza el commit.
La confirmación no acredita por separado los escenarios siguientes: recorrer
favoritos en ambos sentidos, pasar
del último al primero, alternar [/] con Re/Av Pág, pulsar rápido y comparar
izquierda/derecha y delante/detrás al girar la cámara. Comprobar también un
favorito no disponible y repetir su lectura sin pulso adicional.

## Sonar integrado: funcionamiento confirmado

Implementado el 14 de septiembre de 2026. El 15 de septiembre el jugador confirma
que funciona bien y autoriza el commit. La confirmación no detalla cada escenario
de prueba por separado.

Re Pág y Av Pág, o las asignaciones configuradas para SonarItemPrevious y
SonarItemNext, reproducen `sounds/sonar/item1.wav` una vez al seleccionar una fila
del sonar integrado. Se inicia antes de construir y solicitar su lectura hablada;
no espera a que termine el WAV ni bloquea el hilo de UI. La voz puede solaparse
con el sonido según la latencia del lector de pantalla.

La posición se consulta durante la pulsación. Objetos con handle deben seguir
siendo válidos y físicos; escaleras usan el centro copiado del escaneo recién
realizado. El origen es el personaje seleccionado, y los ejes corresponden a la
cámara, igual que en Alt+U/Alt+W. Se usa MarkerMath::Calculate y los ajustes
compartidos marker_panning_strength, marker_pitch_scale, marker_pitch_distance_metres
y marker_fade_metres. No se utiliza su intervalo de repetición.

MarkerAudio añade Item1 al final del catálogo y SonarSelection como propietario
independiente. Una única voz se reutiliza: la siguiente pulsación corta el sonido
anterior, también al cambiar de categoría o encontrar una categoría vacía. No hay
cola ni reproducción periódica. Menús, pérdida de acceso al mundo, teclado ausente
y reinicios detienen el canal; Reset libera sus recursos sin tocar otros dueños.
Si faltan coordenadas u orientación válidas no suena. Si falla el audio se registra
el fallo y la lectura continúa. Repetir la lectura, cambiar de categoría y navegar
otros menús no generan este pulso.

El WAV proporcionado se conserva: PCM mono, 16 bits, 44.100 Hz. Tanto dev-install
como build-release lo incluyen en el payload del mod.

## Comprobaciones

48 comprobaciones con el código real MarkerAudio.cpp, WAV reales y un controlador
DirectSound simulado: carga de item1, cinco propietarios simultáneos con el mismo
identificador, dirección a ambos lados y delante/detrás, distancia cero y diagonal,
frecuencia/atenuación, una llamada sin flags de bucle por pulso, reutilización del
buffer, aislamiento al detener/liberar, restauración de buffer perdido, fallo de
reproducción y recuperación. El dueño Combat usa combat1 para combate y dead1 para
inconscientes, agonizantes y muertos; ambos son WAV mono.

Comprobación local reproducible: build/item-selection-check/run-audio.ps1.
No simula el teclado ni la posición de los objetos dentro de Kenshi.

## Escenarios de prueba propuestos

Recorrer una categoría en ambos sentidos, incluyendo el paso del último al primero.
Comparar objetivos a izquierda/derecha y delante/detrás, y girar la cámara para
comprobar el cambio de referencia. Pulsar rápidamente para comprobar que se oye
solo la selección más reciente. Repetir con favoritos, Alt+U y Alt+W activos;
comprobar categorías vacías, apertura de menú y carga de partida. Confirmar que
se oye el pulso inmediato y la lectura sigue funcionando. La confirmación general del jugador no acredita por separado todos estos escenarios.

## Compilación e instalación

Release x64 v100 con /W4 /WX: cero errores y cero avisos. Instalada mediante
tools/dev-install.ps1. DLL, español, item1, combat1 y dead1 coinciden por SHA-256;
88 archivos protegidos, incluidas partidas y preferencias, conservan sus hashes.
Sintaxis de dev-install y build-release comprobada; no se generó una release.

El jugador autorizó adaptar combat1 de estéreo a PCM mono de 16 bits, manteniendo
48 kHz, e instalarlo. Original exacto conservado en:

D:\repos\Kenshi accessible\build\item-selection-check\combat1-original-20260914-183039.wav

SHA-256 del original: FC913363AE6393ED3CBE503C40A46769AA32F0B3D16BE1FCA6B1669795D1E3C3.
Las 48 comprobaciones se repitieron con combat1 adaptado y pasaron. item1 conserva
su WAV original. El jugador confirma el funcionamiento el 15 de septiembre.
