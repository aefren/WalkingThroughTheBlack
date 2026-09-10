# Avisos automáticos de tiempo y clima

9 de septiembre de 2026. La primera instalación provocó un cierre al cargar.
Causa confirmada en el volcado; corrección instalada, pendiente de nueva prueba
con NVDA. Commit autorizado por el jugador el 10 de septiembre de 2026.
Aclara que todavía no ha comprobado los avisos de cambio porque no ha cambiado
el clima; no se da por validada esa función ni se infieren otras pruebas.

## Cierre al cargar: causa confirmada y corrección

El jugador comunica un cierre. Ambos registros conservados terminan al cargar
con Continue, en la primera consulta meteorológica. El informe conservado
`crashDump1.0.65_x64.zip` corresponde al 9 de septiembre, 15:40:31. El registro
anterior termina igual a las 15:39:59. En la sesión con volcado, el último mensaje
del mod es `Environment: clock baseline 'Day: 2', '04:43'`.

El volcado registra una violación de acceso `0xC0000005`, lectura de `0x98`, en
`kenshi_x64.exe + 0x9e91b1`. Es la instrucción `mov rbp,[rax+0x98]` al inicio
de `WeatherSystem::addWeatherListener(GameData*, Listener*)`; `RAX` vale cero.
`RDI` apunta a `WalkingThroughTheBlack.dll + 0xead90`, el receptor del mod.
La búsqueda regional nativa anterior (`0x8f63d0`) devuelve nulo si su mapa no
contiene la identidad recibida y la función meteorológica no comprueba ese nulo.
El mod sí comprobaba que el dato del terreno existía, pero **ese dato no es
la identidad de AreaBiomeGroup**. Esto confirma la relación causal con la nueva
consulta del mod; el fallo ocurre antes de recibir cualquier callback.

La afirmación anterior de que la sobrecarga por posición resolvía el mismo bioma
que `ZoneManager::getBiome` era incorrecta. La vía nativa por posición consulta
AreasList y obtiene AreaSector → AreaBiomeGroup. Las 378 comprobaciones anteriores
simulaban una suscripción siempre resoluble, por lo que no cubrían este contrato.
`catch (...)` con `/EHsc` tampoco captura una violación de acceso de Windows.

Se elimina por completo el receptor y las llamadas a registrar/quitar listeners.
Ahora se obtiene `ZoneMap` para la posición del seleccionado y su `AreaSector`,
se lee el grupo regional y su `WeatherRegion`, y se consulta la instancia ya
existente. No se modifica el sistema meteorológico ni se conserva ningún puntero
entre consultas. Cada enlace ausente produce «clima no disponible»; nunca normal.

El SDK deja AreaSector y AreaBiomeGroup opacos. Se usan dos enlaces medidos en
el ejecutable real: sector `+0x28` → grupo y grupo `+0x98` → región. Se leen con
`ReadProcessMemory` sobre el propio proceso y se comprueba que el enlace inverso
de la región corresponde al grupo. Solo se habilitan para el ejecutable examinado
Steam 1.0.65: PE x64, timestamp `0x65d604d7`, tamaño de imagen `0x232c000`.
Otro ejecutable conserva el reloj y devuelve clima no disponible. También se
comprueban las coordenadas 0..63 del sector antes de llamar al getter nativo,
que indexa un array sin comprobar límites. No se añaden direcciones de funciones
fijas: los getters se llaman a través de KenshiLib.

Esta adaptación pasa 201 comprobaciones en inglés y 201 en español, más 28 sobre
siete cabeceras de ejecutable no compatibles. Incluye lectura real de memoria
válida/no legible con `ReadProcessMemory`, grupos/regiones ausentes, vínculo
inverso incorrecto, límites de coordenadas, hora, estabilización y consulta manual.
Usa los bytes de cabecera del ejecutable instalado como dato de prueba; el resto
de la frontera del juego sigue simulado. No demuestra por sí sola la carga ni
los climas de una partida. La repetición con NVDA sigue pendiente.

La corrección está compilada Release x64 v100 `/W4 /WX`, sin errores ni avisos,
e instalada mediante `tools/dev-install.ps1`. Se verificó que la DLL ya no
importa `addWeatherListener` ni `removeWeatherListener`; DLL y español coinciden
con lo instalado por SHA-256. Los 20 archivos protegidos conservan sus hashes,
incluidos ajustes, favoritos, ejecutables y datos originales. La DLL instalada
tiene SHA-256 `39916C0CD45347F669D4A407493DCA5F332A4BA4174A4367873B1E856824634C`.

## Comportamiento

El mod anuncia las 06:00, 12:00, 18:00 y 00:00 una vez por día de juego.
La primera lectura presenta la hora actual. Detecta el cruce de cada frontera,
no una coincidencia exacta de fotograma: si la consulta llega a 06:02, anuncia
esa hora actual; no pierde el aviso ni dice que todavía son las 06:00.
En el minuto de la frontera dice «Son las 6 de la mañana», «Son las 12 del
mediodía», «Son las 6 de la tarde» o «Son las 12 de la noche».

El clima corresponde a la región del personaje propio seleccionado, consultada
por su posición. La primera lectura estable lo presenta; después solo anuncia
cambios de categoría. Variaciones de intensidad o dos variantes de la misma
tormenta no repiten el aviso. Una consulta incierta no significa clima normal.

**Mayús+T conserva día, hora y dinero y añade el clima actual**, también en pausa
y con la voz automática desactivada. La lectura meteorológica es nueva en cada
pulsación: no devuelve una instantánea anterior al cambio de región o personaje.

**Por petición expresa del jugador, ni la hora ni el clima se guardan en Alt+D.**
El módulo no llama a `Journal` ni al registro nativo del juego. Los avisos usan
`Speech::Queued`, sin interrumpir, y solo dejan diagnóstico en el archivo técnico
del mod. Una lectura manual puede cancelar voz en cola; Mayús+T permite recuperar
el estado. La investigación anterior proponía Alt+D: esa propuesta queda retirada.

## Pausa, menús y ciclo de la partida

La voz automática se suspende al pausar, abrir un menú/modal, editar texto o
perder primer plano. Cuando el HUD sigue actualizándose se observan las horas,
pero al volver se da como máximo la hora actual, sin reproducir cada frontera
atrasada. El clima debe volver a estabilizarse; si cambió y volvió al mismo
estado durante la suspensión, no se repite ese estado.

La reconstrucción del HUD conserva la última hora y categoría confirmada.
La carga, reset de mundo y título empiezan otra base. Los hooks de carga y
reset tienen una guarda anidable, retirada también durante el desenrollado
de excepciones C++; un reset dentro de una carga no reactiva el detector antes
de que termine la carga exterior. No se guardan punteros a widgets ni a regiones
entre consultas. No se escriben las partidas.

## Fuentes nativas comprobadas

Se revisaron `docs/pasos-iniciales.md`, el código del mod, las cabeceras locales
de KenshiLib y la DLL instalada. Dependencia local:
`b566d74bf3d74629cc2fb632a97595b8202993f1`.

| Fuente | Uso |
|---|---|
| `MainBarGUI::dayText/timeText`, `Widgets::Caption` | Día localizado y hora HH:MM, después de actualizar el HUD nativo. |
| `ZoneManager::getZoneMap(selected->getPosition())`, `ZoneMap::getAreaSector()` | Sector regional del seleccionado; no de la cámara ni del cursor. |
| AreaSector → AreaBiomeGroup → `WeatherRegion::getWeatherInstance()` | Instancia regional existente; enlaces medidos y protegidos, sin suscripción. |
| `WeatherInstance::getHasEnded/getWeather` | Rechaza una instancia finalizada y obtiene su definición. |
| `Weather::affectCharactersType`, `rainSound`, `wetness`, `fogEnabled`, `effects`, `weatherData`, `getName()` | Clasificación y diagnóstico del clima regional. |

Las funciones utilizadas están exportadas por la `KenshiLib.dll` instalada.
Los RVA de comentarios de cabecera no corresponden necesariamente al ejecutable
instalado. Las funciones se llaman mediante KenshiLib. Los dos enlaces de datos opacos
se limitan al ejecutable comprobado, como explica la corrección del cierre.
Para la comprobación estática se usaron `RVAs/Steam_1.0.65.br` y los thunks de la
DLL, siguiendo el procedimiento previo de Options. El ejecutable analizado es
`RE_Kenshi/Kenshi_x64.exe`. El desensamblado inicial de la investigación usaba
las direcciones de las cabeceras y no era evidencia; ahora se resolvieron.

Hechos comprobados en esa versión nativa:

- `MainBarGUI::update`, RVA `0x728220`, asigna ambos widgets. El formateador
  `0x66ca50` produce HH:MM con dos dígitos; `0x66cb70` localiza `Day: {1,num}`.
  El detector admite el prefijo localizado y separadores de miles habituales.
  Un formato no reconocido se registra y suspende la detección; Mayús+T sigue
  leyendo el texto original.
- La ruta nativa por posición (`0x9e93c0`) llama a la búsqueda regional de
  AreasList (`0x8f48a0`), que obtiene un sector (`0x8f47e0`) y lee su grupo
  en `+0x28`. Ese grupo aporta los datos de la región en `+0x10`; **no son
  los datos de terreno que devuelve `ZoneManager::getBiome`**.
- `ZoneMap::getAreaSector` (`0x8f3e00`) usa las mismas coordenadas y array de
  AreasList, con sectores de tamaño `0xb8`. La sobrecarga meteorológica por
  datos (`0x9e9190`) demuestra el enlace grupo `+0x98` → WeatherRegion;
  también contiene la lectura nula que provocó el cierre. Ya no se llama.
- El enlace inverso `WeatherRegion::biomeGroup` y su getter de instancia
  (`0x9db200`, campo `+0x30`) coinciden con el SDK. Se conserva la lectura
  en UI y las guardas de carga/reset; no se fuerza una actualización del clima.
- `getHasEnded` (`0x9db150`) compara tiempo actual y fin de la instancia. Una
  instancia finalizada es desconocida hasta otra lectura válida; no es normal.

`GameWorld::getTimeStamp_inGameHours()` existe, pero no se usa para reconstruir
el reloj: la fuente es el texto que ve el jugador. Tampoco se deduce el ambiente
de `Character::getCurrentWeatherAffectStatus()`: refugio, equipo e inmunidad
pueden cambiar la exposición de la persona sin cambiar el clima.

## Clasificación y límites

`WA_DUSTSTORM` corresponde a tormenta de arena; `WA_RAIN`, a lluvia. `WA_ACID`
se anuncia como lluvia ácida cuando la definición tiene lluvia y humedad
positivas; en otro caso, como clima ácido. Se conservan categorías de clima
abrasador y gas sin inventar un origen concreto como rayos o géiseres.

Para `WA_NONE`, lluvia y humedad positivas permiten reconocer lluvia aunque no
afecte al personaje. Las definiciones sin efectos ni niebla se consideran
normales; también los registros nativos de calma `5460-weather.mod`,
`5463-weather_otto.mod`, `46965-Newwworld.mod`, `57739-rebirth.mod` y
`55676-rebirth.mod`. Se contrastaron nombres y campos en `gamedata.base`,
`Newwworld.mod` y `rebirth.mod`, en modo lectura. Otros climas conservan su
nombre nativo si es legible; una definición sin nombre útil se anuncia como
no disponible al consultar. No se modifica ningún dato FCS.

Esto describe el clima regional. No añade un detector de todas las nubes de gas,
rayos, tornados u otros peligros localizados ni alerta a todos los escuadrones
simultáneamente. Los nombres desconocidos se leen en el idioma del juego;
las categorías del mod tienen inglés y español mediante `L10n`. Otras
definiciones introducidas por mods pueden necesitar una clasificación adicional.

## Configuración e integración

| Clave | Predeterminado | Función |
|---|---|---|
| `time_speak` | `yes` | Voz automática del reloj. |
| `weather_speak` | `yes` | Voz automática del clima. |
| `environment_poll_ms` | `500` | Consulta periódica, limitada a 100–5000 ms. |
| `weather_settle_ms` | `1500` | Estabilidad antes de anunciar, limitada a 0–10000 ms. |

Los cuatro hitos son horarios de juego. Las cadencias de consulta y
estabilización son tiempo real de observación. Claves ausentes usan sus
predeterminados; reinstalar conserva el CFG. Mayús+T sigue usando la asignación
configurable `key_time_money`.

`Environment.cpp` se llama desde `Hud::Update` después del vigía y usa las guardas
de exploración del HUD. `Game.h` da a esta unidad una selección de cabeceras
separada: el SDK define `WeatherRegion` tanto en `Weather.h` como en
`PhysicsCollection.h`. No se han editado dependencias para resolverlo.

## Verificación de la primera instalación (histórica)

Release x64 v100 `/W4 /WX` final completada sin errores ni avisos. Pasan 189
comprobaciones en inglés y 189 en español (378 en total), cuatro escenarios
del lector CFG real y la correspondencia de 14 claves y sus parámetros.
Instalada con `tools/dev-install.ps1`; DLL y español coinciden por SHA-256.
Los 20 archivos protegidos conservan hashes: CFG/preferencias, favoritos y sus
enlaces, los tres archivos externos de configuración, ambos ejecutables y
los tres archivos de datos de juego consultados.

La compilación y comprobaciones temporales se hacen con v100, Release x64,
`/W4 /WX`. El banco temporal compila el código de `Environment.cpp` junto con
`L10n.cpp`, `Text.cpp` y `KeyValues.cpp` reales; sustituye la frontera de Kenshi,
los widgets, la voz y el reloj de muestreo. Cubre horarios, medianoche,
frontera saltada, pausa, carga anidada, HUD reconstruido, cambio de personaje,
normal/arena/lluvia/ácido, estabilización, errores de registro y retirada,
consulta manual, preferencias y retirada de las suscripciones normales.
No representa una ejecución de los climas en Kenshi.

Pendiente oír con NVDA: Mayús+T, cuatro horarios a velocidades normal y rápida,
tormenta → normal y lluvia → normal; comparar refugio/cámara alejada; cargar y
reabrir menús; confirmar que Alt+D no incorpora estos avisos. No se ha forzado
clima, daño ni avance de la partida para sustituir la prueba del jugador.

Referencias públicas del SDK:
[Weather.h](https://github.com/BFrizzleFoShizzle/KenshiLib/blob/RE_Kenshi_mods/Include/kenshi/Weather.h),
[TimeOfDay.h](https://github.com/BFrizzleFoShizzle/KenshiLib/blob/RE_Kenshi_mods/Include/kenshi/util/TimeOfDay.h)
y [reglas de integración](https://github.com/BFrizzleFoShizzle/KenshiLib).
