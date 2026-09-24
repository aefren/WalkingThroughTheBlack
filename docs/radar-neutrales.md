# Radar de unidades neutrales

Ampliación del 23 sep 2026, confirmada por el jugador con NVDA: separa grupos por planta nativa,
anuncia solo los neutrales de la planta del observador y filtra los de otras
plantas a 100 Hz con pitch compensado. Detalles y comprobaciones en
[radares por planta](radares-plantas-lowpass.md).

Implementación del 13 de septiembre de 2026. Funcionamiento confirmado por el jugador con NVDA; commit autorizado.

## Uso

- Alt+U escanea alrededor del seleccionado, anuncia cantidades por nombre
  nativo y solicita una ronda sonora, incluso con el automático apagado.
- Alt+Mayús+U activa/desactiva el automático, inicialmente apagado.
  Conserva el interruptor en `neutral-watch.cfg`, dentro del mod.
- Neutral significa lo mismo que en el sonar: no pertenece a la lista nativa
  de personajes del jugador y player->isEnemy devuelve falso. Este radar
  excluye ahora los animales, que pasan al radar independiente de Alt+N.
- Como Alt+W, excluye muertos, inconscientes, identidades inválidas y objetos
  sin presencia física. Un enemigo incapacitado no se convierte en neutral.
  Estar en combate o moribundo, por sí solo, no excluye a una unidad consciente:
  puede pertenecer también al radar de combate, que mide otra condición.
- Usa `units.wav` para todos los grupos. Archivo del jugador, sin conversión:
  PCM mono de 16 bits, 48 kHz y 300 ms.

## Implementación

`NeutralWatcher` sigue el ciclo de `HostileWatcher` y reutiliza
`HostileGroups::Cover`, `MarkerMath` y `MarkerAudio`. `Sonar::FindNeutrals`
reutiliza `Query` con `FilterNeutrals`, sin cambiar foco ni categoría del sonar.
La clasificación procede de SonarCategories::CharacterCategory y del registro
de personajes propios, sin inferir relaciones por nombre de facción.
Character::isAnimal separa los animales tanto al construir la ronda como al
revalidar cada objetivo antes de reproducirlo.

Mismos parámetros de detección nativa: radio, radio/3, radio/10, cupos del
sonar y observador excluido. Consulta saturada o recortada se anuncia parcial,
incluso si el filtro posterior no conserva unidades. Un fallo de consulta
no se anuncia como ausencia de neutrales.

Radio horizontal de 150 m, círculos de 40 m inclusivos, una pertenencia por
unidad. Cobertura greedy y desempate por distancia e identidad como Alt+W.
El representante sonoro es el miembro válido más cercano. Revisión cada
2 segundos reales, un pulso pendiente por grupo, inicios separados al menos
500 ms y antigüedad de los turnos conservada al reescanear.

Entre consultas se resuelven handles y base de identidad; se revalidan
presencia física, muerte, inconsciencia, radio y clasificación. Una instantánea
local del registro propio por actualización permite retirar reclutados sin
esperar al siguiente escaneo. No se conservan punteros vivos entre fotogramas.
La pérdida de detección nativa y el reagrupamiento se reflejan al reescanear.

`MarkerAudio::Neutrals` aísla sus voces de favoritos, enemigos y combate.
Paneo, pitch y volumen usan las opciones de favoritos y orientación de cámara.
Cada propietario conserva sus turnos: los radares pueden sonar simultáneamente.
Los 500 ms separan inicios, no la duración completa de cada WAV.

Menús, edición, pérdida de primer plano, título y cargas suspenden objetivos
y audio. La pausa manual mantiene el radar. Al reanudar, cambiar de personaje
o reconstruir el HUD, el automático vuelve a consultar. Las cargas anidadas
permanecen bloqueadas hasta finalizar la última. Fallo de audio anunciado una
vez; Alt+U permite reintentar.

## Configuración y distribución

| Clave | Predeterminado | Límites |
|---|---|---|
| `key_neutral_watch_scan` | `alt+u` | Tecla configurable |
| `key_neutral_watch_toggle` | `alt+shift+u` | Tecla configurable |
| `neutral_watch_radius_metres` | 150 | 1..1000 m |
| `neutral_watch_group_metres` | 40 | 1..1000 m |
| `neutral_watch_scan_seconds` | 2 | 1..60 s |
| `neutral_watch_stagger_ms` | 500 | 1..10000 ms |

Los valores ausentes toman estos predeterminados. El CFG del jugador se
conserva. `neutral-watch.cfg` se escribe mediante sustitución de un temporal
al cambiar el interruptor y no forma parte del contenido del instalador.
Desarrollo, instalación distribuible y empaquetado incluyen `units.wav`.
Alt+U y Alt+Mayús+U se registran en las tablas de mundo y juego; U se reserva
en el mapa GLOBAL en memoria. No se edita `controls.cfg`.

## Comprobaciones y límites

Comprobaciones temporales en `build/neutral-watch-check`, con v100 y
`/W4 /WX`: 8.191 en inglés y 8.191 en español, sin fallos.
Incluyen código real del radar, clasificación, envoltorio `FindNeutrals` y rama
de consulta de personajes extraídos de las fuentes. Se simulan el mundo,
objetos, reloj, vista y salida de voz/audio. El montaje de filas de la consulta
es una frontera simplificada; no es una ejecución completa de `Sonar::Query`
ni prueba el algoritmo interno de detección de Kenshi.

Cubren combinaciones de propiedad/hostilidad/muerte/inconsciencia, duplicados,
reclutamiento y hostilidad durante reproducción, argumentos de la consulta,
cupo parcial vacío, radio inclusivo, cambios de observador, agrupación, turnos,
cargas anidadas, reconstrucción del HUD, persistencia, fallos y teclas.
Regresiones de Alt+W: 8.142 por idioma; Alt+C: 8.482 por idioma; sin fallos.
66 comprobaciones de `MarkerAudio` con WAV reales y controlador DirectSound
simulado pasan, incluido aislamiento de los cuatro propietarios.

Release x64 v100 `/W4 /WX` compilada y enlazada con MSBuild de VS 18,
sin errores ni avisos. Diez claves bilingües y sus parámetros coinciden;
los tres scripts de distribución pasan la comprobación sintáctica.
Instalada mediante `tools/dev-install.ps1` con Kenshi cerrado. DLL, español
y units.wav coinciden por SHA-256; 173 archivos protegidos, incluidas partidas
y preferencias, conservan sus hashes. El CFG del jugador se conserva y las
nuevas opciones usan sus predeterminados. SHA-256 de la DLL instalada:
`9372DDFDE5062253949680125AE13968A33585D96A10B9149B739AD48DE5FFAF`.

Lista original de prueba NVDA (parcialmente cubierta por la sesión posterior): escaneo manual y automático ante neutrales reales, ambos
interruptores, paneo/pitch, convivencia de radares y favoritos, cambios de
relación/reclutamiento, regreso desde menús, carga y reinicio. No se ha medido
el coste de las consultas en multitudes dentro del juego.

## Confirmación del jugador y revisión del log, 13 sep 2026

El jugador confirma que funciona bien y autoriza el commit. Sesión examinada:
18:41:22–19:40:13, NVDA activo. El log registra 1.188 escaneos de neutrales
y 862 pulsos units, sin excepciones, fallos de voz/audio ni discrepancias
registradas entre los controles solicitados y los leídos del dispositivo.

A las 18:43:00 se activa y detecta 24 neutrales en cuatro grupos. Hay recuentos
manuales por nombre de comerciantes, habitantes y animales; a las 19:17:19
anuncia cuatro Garru. A las 19:21:51–52 se desactiva y reactiva. Tras cerrar
pausa a las 19:39:50 vuelve a detectar cuatro neutrales en un grupo y sonar
desde un representante a 72,816 m. Las lecturas de nombres de bandidos no
prueban hostilidad: el filtro usa la relación nativa, no el nombre del personaje.

La confirmación no documenta por separado reclutamiento, cargas con radar
activo, persistencia tras reiniciar, consultas saturadas ni todos los límites
de distancia. Esta revisión no certifica el coste de la consulta en el juego.
