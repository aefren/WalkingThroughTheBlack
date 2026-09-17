# S y selección: distancia al destino

17 sep 2026. Funcionamiento confirmado por el jugador; commit autorizado.

El log de las 18:53–19:01 repite «Manko san. Normal. Objetivo: Orden de
movimiento», coincidiendo con las capturas. `Hud::SpeakStatus` sirve tanto a S
como al anuncio posterior a seleccionar por número.

Solo para el objetivo nativo MOVE_CUS_ORDERED se sustituye el valor de Objetivo
por «A 400 metros al noreste». Nombre, salud y etiqueta nativa se conservan.
Inglés predeterminado: «Going: 400 metres north-east». Singular y llegada
(«Aquí») tienen claves propias en L10n. No añade avisos automáticos.

Se exige que la primera orden nativa tenga el mismo tipo y sujeto que el
objetivo actual. TaskText consulta getLocation mediante getter nativo, sin
leer offsets de TaskData. Para un sujeto existente se consulta su posición
de aproximación actual. No usa el destino global recordado por Navigation ni
un punto intermedio de la ruta. No requiere velocidad positiva: sirve en pausa.

Distancia horizontal en línea recta desde el personaje consultado; no estima
la longitud del camino. Bearings conserva escala de metros y calibración del
norte configuradas. Llegada redondeada a cero no anuncia un rumbo arbitrario.
Orden ausente, otra tarea, identidad diferente, sujeto no resuelto o coordenadas
no finitas conservan el texto original. Se registran destino X/Z y resultado.

35 comprobaciones por idioma del lector real y TaskText/Bearings/L10n con
frontera nativa simulada: ocho rumbos, metros, singular, llegada, cambio de
posición, objetivo móvil, calibración y rechazos. No verifican los getters ni
el ciclo completo de órdenes dentro de Kenshi. La prueba posterior aporta
evidencia nativa limitada a los casos descritos a continuación.

## Confirmación en partida

Log del 17 sep, 19:21–19:23: Fedor anuncia 515 metros al sur a las 19:21:54
y 469 metros al sur a las 19:22:11, manteniendo el destino X=-31840.72,
Z=10867.28. La segunda lectura sigue a seleccionar el puesto 6. A las
19:22:55 anuncia otro destino X=-33704.75, Z=5767.91, a 206 metros al noroeste.
«Sin objetivo» y «Hablando» conservan sus textos nativos. Las salidas hud-status
devuelven true; no aparecen excepciones, errores ni fallos de voz en este log.
La configuración es language=en: las frases nuevas en inglés son esperadas,
aunque el HUD nativo siga en español.

El jugador confirma que funciona bien y autoriza el commit. No detalla cada
escenario individual: llegada, todas las direcciones, pausa, órdenes cargadas
y objetivos móviles no quedan validados por separado por esta sesión.

Release x64 v100 /W4 /WX compilada y enlazada sin errores ni avisos
(`build/move-status-final-build.log`). 163 regresiones por idioma de acción
nativa pasan, también con frontera simulada. Instalada mediante dev-install
tras cerrar Kenshi: DLL y español verificados por SHA-256; 25 archivos de
configuración, activación y marcadores conservan sus hashes.
