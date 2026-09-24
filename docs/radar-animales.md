# Radar de animales

Implementación del 24 de septiembre de 2026, funcionamiento confirmado por el
jugador con NVDA.

## Uso y alcance

- Alt+N escanea animales neutrales alrededor de la cámara, anuncia cantidades
  por nombre nativo y solicita una ronda sonora aunque el automático esté
  apagado.
- Alt+Mayús+N activa o desactiva el automático. La preferencia se guarda aparte
  en animal-watch.cfg.
- Los animales dejan de pertenecer al radar de neutrales de Alt+U. El radar
  nuevo exige a la vez la clasificación neutral existente y
  Character::isAnimal(); no incluye animales aliados ni hostiles.
- Conserva el alcance de 150 m, grupos inclusivos de 40 m, consulta cada dos
  segundos, inicios separados 500 ms y la separación por planta. La planta de
  la cámara se anuncia; otras plantas usan el lowpass común de 100 Hz.
- Cada grupo usa animal1.wav en un propietario de audio independiente.

## Integración

AnimalWatcher reutiliza la consulta nativa de personajes neutrales,
HostileGroups::Cover, Listener, RadarFloors, MarkerMath y MarkerAudio. Filtra
mediante isAnimal() durante el escaneo y vuelve a validarlo antes de cada pulso,
junto con identidad, presencia física, vida, consciencia, relación, radio y
planta. Cargas, HUD no disponible, título y pérdida de primer plano suspenden
sus objetivos sin cambiar la preferencia.

La configuración admite key_animal_watch_scan, key_animal_watch_toggle,
animal_watch_radius_metres, animal_watch_group_metres,
animal_watch_scan_seconds y animal_watch_stagger_ms. Instalación y empaquetado
distribuyen animal1.wav.

## Verificación previa a NVDA

El arnés regenerado desde el código actual pasa por idioma 31 comprobaciones
del radar de neutrales y 33 del radar de animales, además de las rutas de los
otros radares. Comprueba explícitamente la separación animal/no animal, el
cambio a hostil antes del pulso, Alt+N, Alt+Mayús+N, plantas, cámara y cadencia.
Las 205 comprobaciones DSP/audio cargan los WAV reales e incluyen el propietario
Animals con animal1.wav. Release x64 v100 compila con /W4 /WX sin errores ni
avisos. Instalada mediante dev-install; la DLL compilada e instalada coincide
por SHA-256 (BD1064E95E7392F8A7F1BDB0794F2A470EDCE1FFA77750A218D82FACF14E5104)
y animal1.wav también coincide con el archivo del repositorio.

La frontera simulada no demuestra por sí sola el resultado de isAnimal() ni de
la consulta espacial dentro de Kenshi.

## Confirmación del jugador y revisión del log

El jugador confirma que funciona bien. La sesión de 10:14 a 10:28 registra 352
escaneos del radar animal y 147 pulsos. Los anuncios manuales incluyen cinco
Garru y un Gorilo, tres Bestias de Carga, cinco Garru y un Gorilo en ubicaciones
distintas. El automático parte con cero animales, incorpora uno y después dos
al entrar en el radio, con grupos y distancias actualizados.

Los 16 identificadores que aparecen en grupos animales no se solapan con los
130 identificadores registrados por Alt+U durante el mismo tramo. Hay 103
comprobaciones de sound 17, propietario 8, con paneo, volumen y frecuencia
solicitados iguales a los controles leídos de DirectSound. Tolk devuelve true
en los seis anuncios del radar. No se registran excepciones, fallos de audio,
consultas no disponibles ni retornos falsos.

La sesión no acredita animales en otra planta, cambio de relación de un animal
ya detectado ni apagar y reactivar el automático en la misma ejecución.
