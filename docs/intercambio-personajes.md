# Intercambio entre personajes del jugador

21 sep 2026. Corrección pendiente de confirmación auditiva en Kenshi.

## Fallo observado

El log instalado de las 21:49:47 sitúa a Manko san a 5,101 metros de Majjno.
A las 21:49:53 se activa la fila nativa «Comerciar», tarea 26. La solicitud
del lector termina inmediatamente con `loot.awake`: «The target is no longer
down. Looting cancelled». No llega a intentar una transferencia ni registra
un rechazo por distancia. El menú contextual comparte la tarea LOOT_TARGET
con el saqueo, pero Participants exigía que cualquier personaje estuviera caído.

## Corrección

La solicitud directa admite personajes del jugador conscientes. Personajes
ajenos siguen necesitando estar muertos, inconscientes o caídos; la adopción
de una pareja de inventarios abierta por una orden nativa conserva sus reglas.
La identidad y pertenencia actuales se vuelven a consultar durante la sesión.

El intercambio permite enviar y recibir una unidad mediante RClickAutoTrade,
incluidas filas de mochila y equipo. Antes tus objetos eran solo de consulta.
Kenshi sigue decidiendo compatibilidad, capacidad y aceptación; el anuncio de
éxito exige comprobar la pérdida en origen y llegada al destino. Se consulta
el alcance nativo desde el origen de cada transferencia. Los depósitos en
edificios conservan su limitación al inventario principal.

El límite configurable de recogida se mantiene para recursos y saqueo ajeno;
no se aplica al intercambio entre personajes del jugador. No se cambian radios
nativos ni se añaden órdenes de movimiento. La apertura, guía y cierre del
intercambio tienen textos en inglés y español diferenciados del saqueo.

## Verificación

2.274 comprobaciones del código real con frontera simulada pasan, con casos
en inglés y español: compañero consciente, dar y recibir, alcance nativo en
ambos sentidos, distancia superior al límite propio de recogida, mochila,
rechazo nativo de capacidad, pérdida de pertenencia al jugador, pausa y
regresiones de saqueo/recursos. La misma comprobación contra el código anterior reproduce el rechazo por
`loot.awake` al abrir al compañero consciente. El entorno simulado no acredita los callbacks
ni la transferencia real de Kenshi. Comprobador local en
`build/loot-pickup-check/run.ps1`.

Pendiente: repetir Comerciar de Majjno con Manko san, recibir un objeto,
alternar de lado con izquierda/derecha, entregar uno con Intro y cerrar con
Retroceso. Confirmar voz, cantidades y devolución del teclado con NVDA.
La prueba real sigue pendiente; el jugador autoriza el commit el 22 sep 2026.

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante tools/dev-install.ps1. DLL y español coinciden por SHA-256; 5 archivos de configuración/marcadores conservados. DLL: 158F782386718F2628B97C5F06730EBCB80A767BDF4439882911084C3AA3112F.
