# Indicador accesible de sigilo

Estado: funcionamiento confirmado por el jugador el 24 de septiembre de 2026.

## Ampliación del 24 de septiembre: direcciones y luz

Alt+E lee nombre y estado. Si el ojo está rojo o amarillo, añade las horas de
las flechas del mismo color: «te ven, a las 2, a las 6». Agrupa horas iguales,
omite aliados y no revela nombres, distancias ni plantas. Usa la cámara actual.
La última captura nativa sigue disponible durante la pausa.

Alt+L lee solo «Oscuro», «Poca luz» o «Luz», también fuera del sigilo. Se
configura con `key_sneak_light`. El sonar completo pasa de Alt+L a Alt+Mayús+E;
una asignación histórica exacta se migra en memoria. E mantiene su función.

El hook de `Character::stealthUpdate` copia el resultado justo después del
productor nativo. Conserva coordenadas, color y dueño; no retiene punteros ni
iteradores. La consulta transforma esa última captura en horas de reloj. Así la
flecha sigue disponible mientras la pausa congela la actualización del juego.
Activar o desactivar sigilo invalida la captura hasta la siguiente actualización,
evitando presentar como nuevo el ojo rojo antiguo observado en el log.

La consulta filtra las flechas por el estado final del ojo: rojo usa solo las
detectadas; amarillo, solo las potenciales. Carga y cambio de dueño invalidan.

### Contrato nativo comprobado

Ejecutable Steam 1.0.65, timestamp `0x65d604d7`, SizeOfImage `0x232c000`:

- `stealthUpdate`, RVA `0x857800`: mapa `Character+0x1f0`; registro con tiempo
  double +0, estado +8 y progreso +12. Estado 1 detectado, 2 potencial, 0 fuera.
  Omite handles ausentes y muertos. `observer->isAlly(subject, true)` determina
  la flecha verde. No se usa facción ni radar como sustituto.
- Caducidad: Kenshi usa el reloj `0x25b370` y descarta registros que superan
  cuatro segundos dentro de `stealthUpdate`. El mod no vuelve a calcular esa
  edad: captura las flechas que sobrevivieron a la propia actualización. Esto
  evita que el reloj real las borre solo porque el jugador pausó la partida.
- `notifyICanSeeYouSneaking`, RVA `0x855060`, escribe ese mismo reloj y retira
  estado cero. El progreso no se anuncia como probabilidad ni tiempo restante.
- La actualización del nombre `0x6e7960`, tramo `0x6e7ce2–0x6e7d25`, solicita
  luz y lee `_lightLevel` +0xd8, limitado a 0–1. El sol `0x6e2480` calcula
  `round((1-luz)*(fotogramas-1))`. `getLightLevel` (`0x642f30`) devuelve esa
  muestra y solicita su próxima actualización. Las palabras del mod dividen la
  escala en tercios: <1/3 oscuro; <2/3 poca luz; resto luz. Son bandas de lectura,
  no umbrales nativos de detección ni porcentajes de éxito. NaN/infinito da
  «Luz sin datos». Conserva la cadencia de la muestra del juego.

Evidencia desensamblada bajo `build/inventory-range-native/`. La captura limita
el recorrido a 4096 registros. No modifica los registros del juego.

### Verificación de la ampliación

El arnés `build/stealth-observers-check/run.ps1` regenera el código actual y
sustituye Game por una frontera simulada. Pasan 22 comprobaciones por idioma:
captura, pausa, filtro por color, aliado, rumbo, horas repetidas, invalidación,
carga y luz fuera del sigilo. Teclas: 31 comprobaciones predeterminadas y 31
personalizadas, incluida la migración del sonar. Localización: 10 claves por idioma.

Seis aserciones ABI compiladas con v100 verifican offsets del mapa y la luz,
campos y tamaño del registro frente a la evidencia nativa. Release x64 v100
`/W4 /WX` termina sin errores ni avisos. Instalación de desarrollo finalizada
con código 0; DLL compilada/instalada SHA-256
`9EB2CC4D9DF2F9DDA07DE43FDE08B1076C764A084C43167D043497D41E5530DC`.
La DLL probada e instalada antes de la limpieza de textos sin uso es
`F7B93DE296107757DDEBE96D0F40C3F5FFD1DEBEDC507BE3B46F0000D0E3AE53`;
Kenshi abierto impidió reemplazarla. El código ejecutado no cambia.
Español compilado/instalado coincide por SHA-256
`E9F3CC40735FBB74ECD5A05A25F7A23BD1E9E84D78F893AF16A081DCB943E1DF`.
El CFG del mod, mods.cfg, Plugins_x64.cfg y RE_Kenshi.ini conservan sus hashes.
El CFG instalado no anula las claves de sigilo. Sin commit.

El log 06:14–06:18 confirma el hook y consultas rojas con una, dos y tres horas.
Fuentes repetidas se agrupan; al girar cambian las horas; oculto no añade rumbo.
Alt+L lee luz para Majjno y Fujita. Todas las llamadas Tolk devuelven true y no
hay errores, excepciones ni fallos. El jugador confirma el funcionamiento.

## Confirmación del 24 de septiembre

El jugador confirma que funciona bien y anuncia los tres estados. El log
03:12–03:52 muestra transiciones automáticas para Fujita y Majjno. En Majjno,
03:50:53 registra oculto; 03:52:40.645 registra en línea de visión aún no
detectado y 03:52:41.039 registra detectado. Alt+E consulta sigilo desactivado
a las 03:13:21 y 03:50:51, oculto a las 03:16:28, 03:17:52 y 03:31:15, y
detectado a las 03:52:50. No aparece una consulta manual del amarillo.
Las llamadas Tolk de sigilo registradas devuelven éxito; no hay coincidencias
de exception, failed o error en el log revisado. Esto no valida por separado
cada cambio de selección, carga o combate.

La DLL instalada al revisar esta sesión tiene SHA-256
`227869C42DD3738211C4C98BC8023C4205222632D375F873AA785669D2843536`;
es posterior al primer build documentado más abajo. No se compila ni instala
otro build en esta revisión. Sin commit ni autorización de commit en este turno.

## Comportamiento

`E` conserva la alternancia nativa de sigilo. `Alt+E` consulta el indicador del
personaje seleccionado:

- azul: «oculto»;
- amarillo: «expuesto» (en línea de visión, aún no detectado);
- rojo: «te ven»;
- sigilo desactivado: lo dice explícitamente.

Mientras el sigilo está activo, cada cambio estable entre azul, amarillo y rojo
se anuncia automáticamente. El valor predeterminado de
`sneak_status_settle_ms` es 250 ms; evita hablar oscilaciones de un solo frame.
`key_sneak_status` permite reasignar `Alt+E`.

La consulta manual interrumpe la voz porque responde a una petición del jugador.
Los cambios automáticos usan la cola de eventos para no borrar daño, muerte u
otros sucesos ya pendientes. Cambiar de personaje, abrir una interfaz que impide
explorar o reconstruir el HUD sincroniza el estado sin atribuir al nuevo dueño
una transición observada en el anterior.

## Fuente nativa

El SDK declara `Character::stealthUnseen` en `Character+0xe8` como
`YesNoMaybe`, cuyos valores son `NO=0`, `YES=1` y `MAYBE=2`. El campo pregunta
si el personaje permanece *sin ser visto*, por lo que la correspondencia es:

| `stealthUnseen` | Indicador |
| --- | --- |
| `YES` | azul, oculto |
| `MAYBE` | amarillo, detección en curso |
| `NO` | rojo, detectado |

Se contrastó `Character::stealthUpdate` en el ejecutable Steam 1.0.65. Esa
función agrega `whoSeesMeSneaking`, aplica la prioridad de los observadores y
escribe el resultado anterior. También fuerza `NO` durante combate. La
implementación accesible lee ese resultado final; no intenta reconstruirlo por
distancia, enemigos cercanos ni colores de MyGUI.

`whoSeesMeSneaking` conserva observador, estado, progreso y marca temporal para
las flechas direccionales. La ampliación anterior documenta su lectura y límites.

## Verificación de la primera fase

Release x64 con toolset v100 y `/W4 /WX`: cero errores y cero avisos. El arnés
de teclas recompilado desde el código actual pasa 27 comprobaciones con valores
predeterminados y otras 27 con configuración personalizada. Comprueba que E
sigue siendo `SneakToggle`, Alt+E es `SneakStatus` y el asentamiento
predeterminado es 250 ms. Esta frontera simulada no prueba el orden real de las
actualizaciones de `stealthUnseen` ni la experiencia auditiva.
Otras cinco comprobaciones por idioma, compiladas contra `L10n.cpp` y los
archivos actuales, validan presencia e interpolación de todos los mensajes.

La instalación de desarrollo contiene la misma DLL que el build, con SHA-256
`17E6F5C52B969EE10E9C360E0B7F8649645CB49816AC586D324DAD32E6B0ADDE`.
Los cinco textos españoles están presentes en la instalación. El CFG existente
se conserva; al no contener anulaciones para estas claves, se aplican los
valores predeterminados compilados de Alt+E y 250 ms.

Lista de escenarios de prueba (la confirmación anterior no detalla todos):

1. Seleccionar un personaje y activar sigilo con E.
2. Pulsar Alt+E en azul, amarillo y rojo.
3. Acercarse y retirarse de un observador; comprobar un solo anuncio por cambio.
4. Entrar en combate y comprobar «detectado».
5. Cambiar a otro personaje y comprobar que no hereda un anuncio del anterior.
6. Desactivar sigilo y comprobar que Alt+E dice «sigilo desactivado».
