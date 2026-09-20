# Objetos soltados que Intro no recoge

Investigación y corrección del 21 de septiembre de 2026. Se ha localizado la
causa mediante el log, el código del mod y el ejecutable instalado. El log real
confirma las órdenes y la recogida; queda pendiente la confirmación auditiva
explícita del jugador y probar las rutas secundarias.

Los objetos afectados entran en la protección nativa de propiedad ajena.
Haberlos llevado en un inventario no elimina necesariamente su propietario
original. Kenshi exige el modificador de robo para recogerlos del suelo;
`DefaultAction::Release` lo borra antes de llamar a `itemSelected`.

## Evidencia de la sesión

Instantánea en `build/dropped-items-investigation/session.log`, iniciada a las
04:27:40; captura del jugador conservada como `screenshot.png` en esa carpeta.
El extracto `item-requests.txt` conserva números de línea del log completo.

- Hay 15 solicitudes de acción predeterminada sobre ítems. Las 15 producen
  tarea 29, `Orden de movimiento`; ninguna produce tarea 3, recogida.
- A las 04:48:45 se suelta un Casco Con Púas, a las 04:49:05 un Protector del
  Corazón y a las 04:49:08 unas Botas Samurái. Pack confirma suelo y ausencia
  del objeto en su sección de origen antes de anunciar que se ha soltado.
- Botas `33674-288574208-0-0-3`: ya figuran en el inventario de Fedor a las
  04:31:45.994. A las 04:49:22.385 y 04:49:25.684, Intro reconoce correctamente
  el ítem y solicita tarea 29. En el segundo intento están a 0,070 metros.
- Casco `33667-2511352576-0-0-3`: figura en ese inventario a las 04:31:45.978;
  Intro solicita también tarea 29 a las 04:49:31.294.
- Ya ocurre a las 04:34 con otras botas, casco, falda y flechas. Mayús+Intro
  conserva el resultado: tarea 29 y cero trabajos permanentes añadidos.
- Fedor pasa de «Sin objetivo» a «Orden de movimiento» y vuelve a «Sin
  objetivo» inmediatamente en los intentos cercanos. No hay orden de recogida
  esperando a completarse.

## Verificación de la corrección en partida

Instantánea en `build/dropped-items-investigation/verification.log`, sesión
iniciada a las 05:21:12:

- A las 05:22:23, G sobre las Botas Samurái
  `34816-3953369088-0-0-3` registra `steal 0`, tarea 29 y «Orden de movimiento».
  El sonar conserva las 17 filas y vuelve a seleccionar el mismo objeto.
- A las 05:22:27, Alt+Intro sobre ese mismo identificador registra `steal 1`,
  tarea 3 y «Recogiendo item». El siguiente barrido contiene 16 filas.
- El Protector del Corazón `34807-994750976-0-0-3` se recoge a las 05:22:03,
  se suelta desde el inventario de Fedor a las 05:28:30 y Alt+Intro vuelve a
  solicitar su tarea 3 a las 05:29:16. El objetivo de Caitlin pasa de
  «Recogiendo item» a «Sin objetivo» a las 05:29:26.
- La sesión repite seis recogidas más mediante Alt+Intro y todas producen tarea
  3. No registra excepciones, fallos de acción predeterminada ni fallos de Tolk.

Esto acredita el productor nativo en el sonar integrado y el caso concreto de
un objeto que ya había estado en el inventario. El log no demuestra por sí solo
la percepción auditiva ni las rutas Alt+A, explorador y favoritos.

## Condición exacta del juego

Se volvió a inspeccionar `RE_Kenshi/Kenshi_x64.exe` con las exportaciones de
KenshiLib y la tabla `Steam_1.0.65.br`. Desensamblados y script de inspección
conservados en `build/dropped-items-investigation/`.

`PlayerInterface::itemSelected`, RVA `0x7fb8a0`:

1. En `0x7fb940` llama a `getProperOwner` (virtual `+0x2a8`).
2. Resuelve al propietario de tipo personaje y consulta su facción (virtual
   `+0x58`). La protección se activa si existe facción, `isPlayer` es nulo
   (`+0x250`) y `notARealFaction` es falso (`+0x1d0`). Esta rama no pregunta
   si el ítem estuvo antes en el inventario del jugador.
3. Tras comprobar el flanco derecho, en `0x7fba41` consulta `highlight`, el
   modificador nativo asociado a Alt. Si está apagado y la propiedad está
   protegida, solicita el mensaje original «Hold down the ALT key to steal
   items» (cadena en RVA `0x1695b40`) y en `0x7fbaf1` elige tarea `0x1d`, 29.
4. Si la propiedad no exige esa protección o el modificador está activo,
   llama a `pickupItem` en `0x7fbb07`. `pickupItem`, RVA `0x7fa800`, solicita
   tarea 3 y conserva la elección nativa del ejecutor.

La tarea 29 observada durante estas llamadas identifica la rama de propiedad.
La conclusión sobre esa rama se deduce del flujo del ejecutable contrastado
con el log; no se ha leído la memoria viva de cada propietario. El log actual
no guarda su identidad ni facción, por lo que no permite nombrar al propietario
concreto de cada objeto.

La rutina nativa de soltar tampoco convierte el objeto en propiedad del jugador:
`Inventory::dropItem` (`0x745250`) delega en el dueño del inventario y retira el
ítem. `CharacterHuman::dropItem` (`0x5c9cb0`) vacía el inventario contenedor
mediante `setInventoryWeAreIn`, actualiza interior/posición, activa el objeto
físico y lo retira; no llama a `setProperOwner`. El getter de propietario
(`0xd2110`) devuelve el campo `properOwner`, separado del inventario contenedor.

## Dónde quedaba inaccesible

En la versión investigada de `DefaultAction.cpp`, el constructor de `Release`
forzaba `input->ctrl`, `input->alt`, `input->highlight` e `input->mRight` a falso.
La llamada de ítems sí llega a `player->itemSelected`; no es la alternativa
de movimiento que el mod reserva a edificios sin interacción.

Mantener Alt tampoco proporcionaba una salida por teclado: Alt+Intro estaba
asignado a Go to y `Sonar::Order` lo dirigía a `Navigation::OrderToTarget`.
Mayús+Intro únicamente presta Shift para trabajos permanentes. Incluso una
reasignación de la acción predeterminada conservaría el borrado de `highlight`.

La frontera simulada anterior comprobaba que `highlight` quedara apagado, pero
su `itemSelected` se limitaba a emitir la tarea
preconfigurada. No reproduce la bifurcación por propietario. Las comprobaciones
anteriores, por tanto, no acreditan acceso a la recogida de estos objetos.

La corrección añade `key_sonar_steal`, por defecto Alt+Intro y Alt+Intro numérico.
Esa acción llama al mismo productor que Intro prestando `alt=true` y
`highlight=true`, que es el contrato observado del Alt+clic derecho nativo.
Intro conserva la acción ordinaria y Mayús+Intro los trabajos permanentes. Go to
pasa a G mediante `key_sonar_go_to`; una configuración existente que conserve
exactamente el antiguo valor predeterminado de Alt+Intro se migra en memoria a G,
sin tocar personalizaciones distintas. Las cuatro rutas —sonar integrado, Alt+A,
objetos del explorador y favoritos— comparten el mismo despacho.

No se cambia `properOwner`, no se llama directamente a `pickupItem` y no se
fuerza el robo desde Intro. Kenshi conserva la selección del ejecutor, sus
comprobaciones y la tarea resultante.

La DLL de la sesión investigada, anterior a la corrección, compilada e instalada
coincidía por SHA-256:
`748E5972BAB1D11544BB9E94E39D929E160B7A8465215EE810E318A6437EC8A0`.
Ejecutable inspeccionado:
`504B362CDE850D56AFB1CEA6F5B7B0EE014D9DD7B47E188599D91C804502CD3E`.

La frontera actual pasa 171 comprobaciones por idioma de acción predeterminada,
incluido el préstamo/restauración de Alt/highlight. Las teclas pasan 18 casos
predeterminados, 21 personalizados y 18 con un CFG que conserva el antiguo
Alt+Intro; G se reserva del mapa nativo solo cuando es una tecla sin modificador.
Las pruebas simulan el productor de Kenshi; la sesión real descrita arriba
demuestra la recogida mediante el sonar integrado.

Release x64 v100 `/W4 /WX` compilada sin errores ni advertencias e instalada
mediante dev-install. El CFG existente se conservó. DLL compilada e instalada:
`08D3AD545F3C014400E07F4311FFEC9D70B03A7B9EAB924C3BD3F4A250D614A4`.
Pendiente: confirmación auditiva explícita, Intro normal, restauración de teclado
y las rutas Alt+A, explorador y favoritos.
