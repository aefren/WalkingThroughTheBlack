# Radar de personajes aliados

Adaptación por planta y lowpass confirmada por el jugador el 23 sep:
[comportamiento y validación](radares-plantas-lowpass.md). Alt+A anuncia solo su
planta y reproduce también los grupos de otras plantas. La confirmación
histórica siguiente corresponde al comportamiento anterior.

Implementado el 22 de septiembre de 2026. Funcionamiento confirmado por el
jugador en Kenshi con NVDA; commit autorizado. La confirmación no documenta cada
escenario por separado y el log de la sesión aún no se ha revisado.

## Uso

- **Alt+A** escanea inmediatamente y anuncia cantidades por nombre nativo,
  aunque el automático esté apagado.
- **Alt+Mayús+A** activa o desactiva el automático y conserva la preferencia en
  `ally-watch.cfg` dentro del mod.
- La lista completa del sonar pasa a **Alt+L** y sus ajustes a **Alt+Mayús+L**.
  Las asignaciones históricas exactas se migran en memoria; otras
  personalizaciones se conservan.

## Consulta y elegibilidad

El radar consulta personajes alrededor del miembro seleccionado mediante la
misma frontera nativa que los radares existentes. Conserva únicamente miembros
de `getAllPlayerCharacters()`, incluidos animales y personajes de otros
escuadrones. Excluye al observador, muertos, inconscientes, objetos no físicos,
identidades inválidas y objetivos situados fuera del radio actual.

El valor predeterminado es 100 metros. El cupo procede de `sonar_max_results`;
si la consulta nativa puede estar truncada, el anuncio manual se declara
parcial. Los cambios de plantilla y estado se revalidan antes de cada pulso.

## Agrupación y sonido

Reutiliza la cobertura greedy por círculos de los demás radares, con radio de
grupo predeterminado de 25 metros. Cada grupo emite `sounds/sonar/ally1.wav`
desde su miembro válido más cercano, con el paneo, pitch y volumen de los
marcadores. `MarkerAudio::Allies` mantiene voces independientes de enemigos,
neutrales, bajas, personajes peleando, favoritos, selección y construcción.

Cada escaneo crea como máximo un pulso pendiente por grupo. Los inicios se
separan al menos 500 ms dentro de este radar; otros radares pueden sonar a la
vez. El automático vuelve a consultar cada dos segundos reales. Los menús,
cargas, pérdida de primer plano y ausencia de HUD suspenden objetivos y audio;
la pausa manual conserva el radar.

## Configuración

| Clave | Predeterminado |
|---|---|
| `key_ally_watch_scan` | `alt+a` |
| `key_ally_watch_toggle` | `alt+shift+a` |
| `ally_watch_radius_metres` | `100` |
| `ally_watch_group_metres` | `25` |
| `ally_watch_scan_seconds` | `2` |
| `ally_watch_stagger_ms` | `500` |

## Comprobaciones locales

La compilación Release x64 con toolset v100, `/W4 /WX`, termina sin errores ni
avisos. `ally1.wav` es RIFF/WAVE PCM mono de 16 bits a 48 kHz. Pasan 15
comprobaciones específicas por idioma de clasificación, recuento, radio, estados,
parcialidad, fallos y audio solicitado; siete comprobaciones cargan el WAV real y
validan el aislamiento del canal. También pasan 8.191 regresiones por idioma del
radar neutral y 8.142 por idioma del vigía de enemigos. La DLL, español y
`ally1.wav` instalados coinciden por SHA-256 con el repositorio; DLL
`BB760C8507ED63FCE2B20A4AC02883E0390AE7108ECE449422568B73998E9F66`, WAV
`F82FD6F3FCCEA449DAF9FE90936FDB46435CA575580660E86C0FA190B345D631`.
Estas fronteras no sustituyen la prueba del radar aliado dentro del juego.
