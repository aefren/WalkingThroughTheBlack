# Estadísticas del objetivo — 9 sep 2026

El jugador solicita consultar enemigos con Mayús+V después de seleccionarlos en el
sonar, con poca voz por pulsación. Confirma expresamente que ataque y defensa
deben decir el valor efectivo y el modificador, por ejemplo «Attack 38,
modifier -2». La consulta también está disponible para los demás personajes,
incluidos animales: el tipo y la identidad del objetivo deciden qué se lee.

## Lectura y controles

Page Up/Down, Ctrl+Page Up/Down y los corchetes conservan sus propios objetivos.
Mayús+V usa el que tiene el foco; dentro de Alt+A usa su fila actual. No selecciona al
enemigo en Kenshi, no cambia de escuadra, no abre inventarios y no da órdenes.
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
