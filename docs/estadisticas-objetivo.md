# Estadísticas del objetivo — 9 sep 2026

## Investigación de fidelidad al HUD — 16 sep 2026

Las capturas de personajes, recurso de cobre y choza muestran diferencias de
valores, etiquetas y cobertura frente a Mayús+V. La investigación del ejecutable
y de los layouts identifica las fuentes nativas y el cambio necesario en el
lector. Véase [correspondencia con el HUD](estadisticas-objetivo-fidelidad.md).
Corrección implementada: captions nativos, barras compartidas con H y salida
validada por dueño. 109 comprobaciones de Mayús+V y 60 de H por idioma pasan
con frontera simulada. Pendiente confirmación con NVDA; detalles en el documento enlazado.

## Selección visual y edificios — 14 sep 2026, funcionamiento confirmado

Mayús+V solicita ahora `PlayerInterface::selectObject(object, false)`, el punto
común del clic izquierdo para personajes y edificios. El Mayús del atajo no se
transmite como selección múltiple. Se conserva el personaje propio que recibe
órdenes al inspeccionar objetivos ajenos. La selección de un personaje propio
sigue el comportamiento nativo de clic normal.

En el hilo de UI, `ForgottenGUI::selectedObjectsChanged` completa el refresco
nativo antes de leer. Se comprueba la identidad completa del objetivo aplicado
y del propietario de cada panel; no se usa `hand::operator==`. El juego puede
redirigir un edificio a su puerta: únicamente se admite esa relación nativa
resuelta antes de seleccionar. También puede abrir su inventario automáticamente.
No se simulan coordenadas ni botones del ratón, ni se escriben miembros de selección.

Los personajes conservan sus filas anteriores. Los edificios leen `StatsText`,
el panel principal compartido con salud, `StateText` y `ExtendedStatsText`,
mediante `getGUIData` del propietario real. Cada panel se ordena por geometría;
se copian captions, textos de botones y tooltips, sin retener widgets. D lee
la descripción de la fila. La lectura de un botón no ejecuta su acción.
Las categorías nativas aportan, cuando corresponde, condición, producción,
trabajadores, eficiencia, calidad del recurso, coste de cama, curación o cerradura.
No se crea una lista fija basada en nombres como Copper o Campfire.

Mayús+V/Retroceso cierran la lista conservando la selección visual. Alt+A presta
su pausa y conserva su fila. S, salud y V restablecen el HUD al personaje propio
con `objectSelected(who, true)` y el refresco nativo: se conserva el grupo de
selección múltiple. Esto evita asociar el nombre propio a la salud ajena y que V
rellene con datos propios paneles cuyo propietario todavía sea otro objetivo.

Foco perdido, objetivo desaparecido, cambio de selección visual, título, HUD
reconstruido y cargas invalidan la lista. Se cuenta la profundidad de cargas y
una generación invalida la apertura si un callback reconstruye el mundo/HUD.
Editor, colocación y pantalla de carga rechazan la consulta antes de seleccionar.
Datos ausentes se anuncian como no disponibles.

Contrato contrastado en el ejecutable instalado de Steam 1.0.65, con los símbolos
resueltos por KenshiLib y la tabla de RE_Kenshi (no las RVA históricas del SDK):

- `selectObject`: RVA 0x7f8460; llamadas desde clic de personaje 0x7fa8a3 y
  edificio 0x7fc53f.
- `objectSelected`: 0x7f7380; separa selección propia y objetivo inspeccionado.
- `processThreadMessages`: 0x785260; entrega el cambio a
  `selectedObjectsChanged`, 0x6e8a40, que propaga el propietario a ventanas/paneles.
- `DatapanelGUI::setObject`: 0x6f9c20; limpia y rellena mediante `getGUIData`.
- `MedicalDatapanel`: constructor 0x725f40, base DatapanelGUI a offset cero;
  vtable 0x1708858, slots 0x58 y 0xd8 resueltos a autoChangeSelectedObject y
  setObject de DatapanelGUI. El SDK únicamente declara esta clase por adelantado.
- Productores: Building 0x301800, DoorStuff 0x3040e0, UseableStuff 0x304e50,
  ProductionBuilding 0x2ffe70; calidad del recurso en 0x309a00.

117 comprobaciones por idioma ejecutan el TargetInfo real con una frontera
simulada de juego, UI y voz; L10n, Text y Ring son reales. Cubren selección,
conservación de grupo, redirección a puerta, orden geométrico, tooltips, botones
solo leídos, rechazo de dueño distinto, pausa prestada, cierre, generaciones,
desaparición y cargas anidadas. Los cinco nombres de edificios del ensayo
comparten widgets simulados: no prueban sus productores reales ni su visibilidad.

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1`. DLL y español coinciden por SHA-256; los 112 archivos
protegidos, incluidas partidas, preferencias y ejecutables, conservan sus hashes.

El jugador confirma el funcionamiento y autoriza el commit tras revisar el log.
Sesión NVDA 16:18:33–16:42:51: cinco selecciones solicitadas coinciden con las
aplicadas. Se abren Casa-L, Casa de Tormenta Vieja, Puerta Defensiva II (dos veces)
y Alfredin. Los edificios leen acceso público y pueblo; Alfredin lee ataque,
defensa, salud, sangre, anatomía y facción. Los cierres «Statistics unavailable»
de 16:27:32 y 16:30:22 coinciden con pérdida de foco y devolución de controles.
La consulta de 16:39:14 sobre Combustible, un objeto suelto, se rechaza como tipo
no admitido. No aparecen excepciones, fallos de apertura ni errores de voz.

La confirmación no documenta por separado neutrales/enemigos, animales, cama,
campfire, almacén, cobre, D, retorno a Alt+A, restauración con S/salud/V,
selección múltiple ni guardar/cargar. El log verifica identidades y lectura;
la confirmación visual procede del jugador. El historial inferior describe
la versión anterior.

El jugador solicita consultar enemigos con Mayús+V después de seleccionarlos en el
sonar, con poca voz por pulsación. Confirma expresamente que ataque y defensa
deben decir el valor efectivo y el modificador, por ejemplo «Attack 38,
modifier -2». La consulta también está disponible para los demás personajes,
incluidos animales: el tipo y la identidad del objetivo deciden qué se lee.

## Lectura y controles

Page Up/Down, Ctrl+Page Up/Down y los corchetes conservan sus propios objetivos.
Mayús+V usa el que tiene el foco; dentro de Alt+A usa su fila actual. En la versión
inicial no seleccionaba al enemigo en Kenshi; la revisión superior sustituye
esa limitación y añade los edificios.
Un objeto que no sea personaje o un identificador inválido no se sustituye
por otro personaje. La consulta del sonar integrado conserva el identificador
aunque el personaje haya cambiado de categoría; sigue comprobando el observador.

Al abrir se dice nombre, facción y «statistics». Arriba/abajo recorren
circularmente el título y las filas, una por pulsación, sin contadores ni ayuda
repetida. Inicio vuelve al título; Fin llega a facción; F1/numérico 5 repite.
Mayús+V o Retroceso cierra y conserva el objetivo para seguir navegando u ordenar.
No hay lecturas automáticas de cambios mientras la lista está abierta.

Actualización del 14 de septiembre: nombre y facción comparten la primera línea,
también al volver al título. La facción procede de CharacterFaction y su texto
se copia en la instantánea; la fila final de facción conserva el mismo valor.
V comienza igualmente por nombre y facción del personaje propio, antes del nombre
de sección y recuento. Se reutiliza la traducción character.details en ambos
idiomas; facción ausente se anuncia como no disponible. El jugador confirma la
revisión y autoriza todos los commits pendientes. No detalla casos adicionales
como nombres vacíos o facciones ausentes; la prueba anterior corresponde al menú previo.
Esta actualización compila Release x64 v100 /W4 /WX sin errores ni avisos y está
instalada mediante dev-install. DLL/español coinciden por SHA-256 y 115 archivos
protegidos, incluidas partidas y preferencias, conservan sus hashes.

El orden es ataque, defensa, estado, salud general, sangre, todas las partes
de la anatomía nativa y facción. La lista puede tener más o menos partes que
un humano: no se fuerza una anatomía fija. Los miembros amputados dicen
«missing», los destrozados «crushed» y las prótesis se identifican junto con
sus valores. Los datos ausentes dicen «unavailable», nunca cero inventado.

El mundo se pausa temporalmente. En Alt+A se presta la sesión modal existente:
cerrar con Mayús+V devuelve a la misma fila y mantiene el sonar pausado. Solo al cerrar
la lista exterior se restaura la pausa original. Desde el mundo, el menú
toma su propia sesión y espera a soltar la tecla de cierre para devolver
los controles. `Hud` entrega las teclas a `TargetInfo` antes que al sonar y
descarta la instantánea antes de reiniciar su posible propietario.

Por corrección explícita del jugador, el nuevo menú usa su propia asignación
`key_target_stats = shift+v`. V conserva los modificadores del personaje propio
con `key_derived = v`, incluso con un objetivo del mundo enfocado. Sin personaje
objetivo, Mayús+V anuncia que falta seleccionarlo. No se reescribe el CFG del jugador.
La consulta C y el menú de órdenes no cambian.

## Investigación y datos

Las cabeceras de KenshiLib exponen los accesores de ataque, defensa y sus
bonificaciones. Se usa la copia del SDK con la que se compila el proyecto;
su [CharStats.h público](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples_deps/blob/master/KenshiLib/Include/kenshi/CharStats.h)
documenta las mismas firmas.

| Fila | Origen |
|---|---|
| Ataque efectivo | `CharStats::getMeleeAttack()` |
| Modificador de ataque | `skillBonusAttack_melee(true)` con arma; `skillBonusAttack_unarmed(true)` sin ella |
| Defensa efectiva | `getMeleeDefence_melee(true)`, incluyendo el modo defensivo |
| Modificador de defensa | `skillBonusDefence(true)` |
| Estado | `isDead`, `MedicalSystem::isProbablyDying`, `isUnconcious`, `isDown`, `isInCombatMode(true, true)`; después la descripción de la acción corporal |
| Salud general | `MedicalSystem::getOverallHealthRating()` expresado como porcentaje |
| Sangre | `blood` y `getMaxBlood()` |
| Partes | `getPartCount`, `getPart(index)`, `getData()->name`, `flesh - fleshStun`, `maxHealth()` y estado del miembro |
| Facción | `getFaction()->getName()`, omitiendo facciones ficticias |

«Defensa» es el bloqueo cuerpo a cuerpo; esquiva es otra habilidad de Kenshi.
El modificador es el aditivo nativo y ya interviene en el valor efectivo:
el jugador no debe sumárselo de nuevo. No se interpreta como probabilidad de
impacto. Ataque corresponde al combate cuerpo a cuerpo/arma o sin arma, no a
la puntería de ballestas. Salud general es el índice del juego, no la suma de
los puntos de todos los miembros. Los números se leen sin decimales y se
conservan los signos negativos.

La [cabecera MedicalSystem.h](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples_deps/blob/master/KenshiLib/Include/kenshi/MedicalSystem.h)
declara la anatomía, los cuatro estados de miembros y los accesores de salud.
Se inspeccionó además, solo en lectura, el ejecutable instalado: la rutina
médica situada en RVA `0x88a8f0` recorre la anatomía y, en `0x88b01b`–`0x88b020`,
resta `fleshStun` de `flesh` antes de formatear los puntos actuales. La rutina
de información de combate en `0x892120` genera «Attack» y «Defense» con el valor
efectivo y la bonificación entre paréntesis. Las direcciones sirven únicamente
para documentar esa inspección: el plugin enlaza los accesores del SDK.

La fuente de la salud del objetivo no es el HUD del personaje propio. No se
rellena ese panel temporalmente con otro dueño ni se conservan widgets o
punteros a personajes. Después de abrir, `TargetInfo` retiene únicamente texto.

## Facción y estado al navegar

La misma función `DescribeCharacterDetails` se usa en Page Up/Down, selección
individual del cursor, corchetes y filas de Alt+A, y en la repetición de las
selecciones del mundo.
Solo lee el personaje anunciado; no agrega consultas de facción/actividad a
todo el barrido ni lecturas automáticas por fotograma.

Dice facción y un único estado, sin prefijos «Faction» y «Activity» repetidos.
Prioridad: muerto → muriendo → inconsciente → caído → en combate → actividad
corporal nativa. Estados críticos y actividad no se concatenan, porque las
tareas pueden quedar retenidas cuando alguien pierde el conocimiento. «En
combate» usa el modo de combate del juego, no exige una animación de golpe.
Si Kenshi no proporciona actividad, se omite; no se inventa «idle».

La selección individual del cursor quita su estado breve de una copia local
antes de agregar el detalle, para no decir dos veces «unconscious». El barrido
con flechas conserva su descripción breve anterior. La actividad nativa
«Stand at node» sigue siendo texto del juego; este cambio no la traduce ni
deduce otro estado a partir de esa frase.

## Comprobaciones y prueba con el jugador

153 comprobaciones temporales del código real pasan en inglés y otras 153
en español. Ejecutan `TargetInfo`, las funciones de facción/estado extraídas
sin cambios, `Keys`, `Ring`, `Modal`, `GameplayInput`, `Config`, `L10n` y `Text`;
solo el límite de Kenshi y la salida de voz están simulados. Cubren las 32
combinaciones de estados prioritarios, identidad inválida/tipo incorrecto,
datos ausentes, ataque con/sin arma, valores negativos, prótesis y amputación,
anatomía adicional, instantánea, navegación, repetición y vuelta al sonar o
al mundo en pausa y en marcha, incluida la tecla mantenida y fallos de lectura.
No son una ejecución de las cuatro rutas completas dentro de Kenshi.
Incluyen la separación entre V y Mayús+V y que V no cierre el menú del objetivo.
Otras seis comprobaciones verifican la reasignación del menú a Alt+V: conserva
V para los modificadores propios, permite cerrar con la misma combinación y
conserva el control y la pausa; Alt+flechas no navega la lista. Las 21 claves
nuevas y sus parámetros coinciden en ambos idiomas.

Release x64 v100 con /W4 /WX compilada sin errores ni avisos e instalada con
`tools/dev-install.ps1`, con Kenshi cerrado. DLL y español instalados coinciden
con la compilación por SHA-256. Se conservaron por hash el CFG del jugador,
los ajustes de detalle del sonar, tres archivos de favoritos y los tres
archivos externos permitidos. La DLL final tiene SHA-256
`A3623B823EB717864CDBC8C56B41BFE57AF3F2D428E84013916B60229BDB40B7`.

El jugador confirma el funcionamiento con NVDA el 9 sep y autoriza el commit
tras la revisión. Se revisó la sesión completa 08:20:00–08:21:50, conservada
como log anterior al reiniciar Kenshi durante la consulta, y la sesión nueva
desde 08:22:41 hasta 08:23:36. No aparecen excepciones, fallos de lectura del
menú ni `Tolk_Output` fallido. `HUD: blocked 23 gameplay keys` es la reserva
normal de teclas, no un error de controles.

La sesión de prueba registra:

- A las 08:20:24, 08:20:34 y 08:20:40, el favorito Slavemonger anuncia facción
  Slave Traders y estado Following leader. Conserva su identidad
  `3-949218752-11-2130248960-1`.
- A las 08:20:37, la consulta sobre Iron Resource responde No character target,
  sin abrir una ficha ajena.
- A las 08:20:45 abre la ficha de Slavemonger desde favoritos. Entre 08:20:46
  y 08:21:02 se leen sus 13 filas: ataque −8, modificador −12; defensa 25,
  modificador 0; Following leader; salud 99%; sangre 94 de 94; siete partes
  a 100 de 100; facción Slave Traders. El log refleja la lectura del plugin;
  no contiene una comparación independiente con el HUD nativo.
- A las 08:21:04 vuelve al título, a las 08:21:05 cierra y a las 08:21:06
  `GameplayInput` devuelve los controles. Los marcadores reanudan el sonido;
  después responde el ciclo del sonar y se vuelve al mismo favorito.

La confirmación general no documenta por separado todos estos casos:

1. Seleccionar un enemigo en cada una de las cuatro listas y contrastar nombre,
   facción y estado; abrir Mayús+V y recorrer todas las filas sin lectura en bloque.
2. Repetir con F1/numérico 5, cerrar con Mayús+V y con Retroceso, y comprobar que Intro
   conserva el objetivo. En Alt+A, verificar la vuelta a la misma fila.
3. Comparar ataque/defensa y salud con los valores nativos, con y sin arma,
   en combate, con un inconsciente y con uno que esté muriendo.
4. Comprobar un animal, heridas negativas, una amputación y una prótesis.
5. Abrir/cerrar en pausa y en marcha; cambiar de personaje, perder primer plano,
   cargar otra partida y consultar un objetivo desaparecido.

Las pruebas simuladas cubren casos que esta sesión auditiva no recorre.
Se conserva esa distinción al registrar la confirmación del jugador.
