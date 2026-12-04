# Pasos iniciales — mod de accesibilidad para Kenshi

**Navegación: puertas cerradas con llave (1 oct 2026, funcionamiento confirmado).**
Antes de emitir una orden accesible a un interior, Navegación comprueba todas las
puertas del edificio y la ubicación de cada personaje seleccionado. Si alguno
está fuera y todas las entradas están cerradas con llave, cancela y explica el
edificio. Las órdenes aceptadas protegen a cada destinatario: el inicio nativo de
ganzuar, golpear o cortar una puerta se rechaza antes de ejecutar la acción y el
HUD cancela solo la orden de ese personaje. Una orden explícita distinta conserva
la capacidad normal de forzar puertas. Estados desconocidos se dejan al juego y
quedan cubiertos por la segunda barrera. Release x64 v100 `/W4 /WX` sin errores
ni avisos; DLL SHA-256
`76DC69ED45B4C64089BFEF0366F3FDF0EE3337010C9E6C2A3F2FFB315C4C8EB3`.
El jugador confirma el funcionamiento y autoriza el commit, sin desglosar las dos
barreras, selección múltiple, cierre durante el trayecto ni forzado explícito. El
hash instalado no se comprobó en esta sesión. Detalles: estados-nativos-sdk.md.

**[ / ] y Ctrl+Re/Av Pág: ubicación y acceso (1 oct 2026, funcionamiento confirmado).**
Al recorrer Focus o elegir individualmente un objeto del cursor, los personajes
añaden ahora exterior/interior/azotea/muralla, acceso y puertas con el mismo lector
del sonar. Se revalida en cada lectura y repetición; otros objetos no cambian.
`sonar_location_before` decide el orden. Release x64 v100 `/W4 /WX` sin errores
ni avisos; pasan 448 regresiones del sonar y doble toque. El jugador confirma
ambas navegaciones y autoriza el commit; no desglosa cada estado, repetición,
orden de frase ni objetivo no personaje. Build `473C0994...`. Detalles:
estados-nativos-sdk.md.

**Re/Av Pág: ubicación y acceso de personajes (1 oct 2026, pendiente NVDA).**
Cada fila revalida y añade exterior, muralla, azotea o el nombre del interior;
cuando corresponde dice acceso público y resume todas las puertas resolubles.
Ctrl+, Sonar permite poner el bloque antes o después mediante
`sonar_location_before`, desmarcada por defecto y aplicada al guardar. Los logs
diurno y nocturno respaldan las reglas; `publicDaytime` e `isAShop()` permanecen
solo en diagnóstico. Release x64 v100 `/W4 /WX` y diez pruebas de persistencia
pasan; DLL y español instalados coinciden con el build `8D88383C...`, y el CFG
conserva su hash anterior. Pendiente probar con NVDA. Detalles:
estados-nativos-sdk.md.

**Inventario de estados nativos del SDK (1 oct 2026, investigación).**
Queda una referencia para futuras sesiones sobre interiores, edificios públicos,
personajes, salud, máquinas, asentamientos, inventario y legalidad. `isIndoors()`
devuelve el handle del edificio; la relación entre `isPublic()`, `publicDaytime`,
la hora y Allanamiento sigue siendo una hipótesis que requiere inspección y log.
Detalles: estados-nativos-sdk.md.

**Alt+H, crimen y avisos generales: funcionamiento confirmado (1 oct 2026).**
El jugador confirma los cambios pendientes y autoriza el commit. La DLL instalada
coincide con el build `73852D79...`. El log confirma avisos generales con voz y
ping, navegación y cierre de Alt+H, mensaje con copia en diálogo, allanamiento con
voz interruptora y los descubrimientos Minas Sagradas y Base Militar Sagrada.
Tolk acepta las lecturas y el reset de mundo vacía el historial. La confirmación
general no detalla cada ajuste ni escenario límite. Detalles: historial-avisos.md.

**Alt+1/2/3 dos veces: funcionamiento confirmado (1 oct 2026).**
El jugador confirma que las últimas implementaciones de doble toque funcionan
bien y autoriza el commit: diálogo disponible, unidades caídas y unidades en
combate; Neutrales excluye caídos y combatientes. La confirmación es general,
sin validación separada de cada límite de tiempo, reasignación o transición.
Se conservan las 428 comprobaciones con frontera simulada y la compilación
Release x64 v100 `/W4 /WX` sin errores ni avisos descritas abajo.
Detalles: docs/sonar-dialogo.md.

**Alt+3 dos veces: unidades en combate; Alt+1 depurado (1 oct 2026, pendiente NVDA).**
Alt+3 conserva Recursos con una pulsación y filtra con doble toque personajes y
animales válidos, vivos y conscientes cuyo `isInCombatMode(true, true)` nativo
está activo, sin limitar facción. Incluye al personaje seguido por la cámara;
Re/Av Pág revalida y reproduce item1. Alt+1 y su filtro de diálogo excluyen ahora
muertos, inconscientes y combatientes. El detector exige repetir el mismo atajo.
Pasan 428 comprobaciones actuales en dos idiomas y con teclas personalizadas,
usando mundo, estados y audio simulados. Sin instalar ni commit; pendiente NVDA.
Release x64 v100 `/W4 /WX` sin errores ni avisos. DLL SHA-256
`73852D79F6641CF16BB1F6B0CEC0FF9B9C5D371532B56E653C11418D83E9C39D`.
Detalles: docs/sonar-dialogo.md.

**Alt+2 dos veces: unidades caídas (30 sep 2026, pendiente NVDA).**
Una pulsación conserva Hostiles; dos dentro del intervalo configurado muestran
muertos o inconscientes de cualquier facción, incluidos aliados y animales.
Re/Av Pág recorre resultados actuales con estado, dirección, distancia e item1
posicional. Alt+1 y Alt+2 no se combinan entre sí para formar doble toque.
Pasan 320 comprobaciones con frontera nativa simulada. Pendiente instalar y
probar dentro de Kenshi. Detalles: sonar-dialogo.md.

**Crimen: corrección de lectura del color (30 sep 2026, pendiente NVDA).**
El aviso visible «¡Cometiendo un Crimen! (20)» llegaba con una etiqueta de color
que el detector rechazaba. Ahora se retira antes de validar el contador para
permitir su envío a Alt+H, voz interruptora y ping. El log de las 16:39 demuestra
la omisión; el arnés reproduce el fallo y pasa 474 comprobaciones corregidas.
Pendiente instalar y volver a probar. Detalles: historial-avisos.md.

**Alt+1 dos veces: diálogo disponible (30 sep 2026, pendiente NVDA).**
Alt+1 mantiene Neutrales; dos pulsaciones dentro de 400 ms filtran los personajes
con diálogo nativo disponible. Re/Av Pág anuncia cada fila y reproduce ping1
posicional. Inicio/Fin u otra categoría quitan el filtro. Ctrl+, permite ajustar
el intervalo. Solo Alt+1 recibe doble toque por ahora. Incluye cualquier neutral
con conversación, no solo quien llama al jugador. Pasan 212 comprobaciones con
frontera nativa simulada. Pendiente instalación y prueba; detalles: sonar-dialogo.md.

**Alt+H: historial de avisos (30 sep 2026, pendiente instalar y probar).**
Abre los avisos generales y del panel de crimen, del más reciente al más antiguo.
Flechas recorren la lista, Inicio lee la guía, Fin va al más antiguo y Retroceso
o Alt+H cierran. Los avisos nuevos reproducen ping1.wav además de la voz; crimen
interrumpe la lectura. El sonido es independiente de NVDA. Guarda 100 entradas
por defecto, separadas de Alt+D, hasta volver al título o cambiar de mundo.
Ctrl+, ofrece voz automática, capacidad, filtro de repeticiones y volumen del
ping. Release x64 v100 sin errores ni avisos; 434 comprobaciones con frontera
nativa simulada. Pendiente NVDA dentro de Kenshi. Detalles: historial-avisos.md.

**Alt+D: solo diálogo nativo y sin borrado por HUD (30 sep 2026, funcionamiento confirmado).**
Alt+D conserva únicamente las líneas de `ManagementScreen::addMessage`. Los
objetivos del HUD, avisos de Watcher, resultados de Loot y descubrimientos ya no
se mezclan con la conversación. El historial tampoco se borra al reconstruirse
la barra principal: solo cambia de mundo o al volver al título. El log de las
09:17 demuestra que el antiguo `Hud::Register` borró 30 líneas y causó los
posteriores «sin mensajes». Pasan siete comprobaciones del contrato. Release x64
v100 `/W4 /WX` sin errores
ni avisos; DLL SHA-256
`C26E8C7C9B91FB3A4ACD60CB9127A1FBD8F464F6769DDE9211441BCA9D89C599`.
La DLL y el español instalados coinciden con el proyecto. Log 10:46–12:10:
Alt+D conserva 1, 21 y 17 líneas entre aperturas, todas de diálogo; los cambios
de objetivo y recogidas simultáneos quedan fuera. Las únicas limpiezas son título
y reset de mundo. Tolk acepta los anuncios. El jugador confirma el funcionamiento
y autoriza el commit; no se probó un descubrimiento nuevo. Detalles:
[historial-dialogo.md](historial-dialogo.md).

**D: tooltips de opciones avanzadas de inicio (30 sep 2026, pendiente NVDA).**
La pantalla usa ahora sus nueve `DataPanelLine` nativas: deslizadores y campos
comparten nombre, valor visible y descripción; las casillas conservan su estado.
D, o la tecla de descripción configurada, lee `tooltip_text` sin hover ni espera.
Steam 1.0.65 asigna tooltip a ocho filas; Prospección sencilla anuncia «Sin
descripción». Release x64 v100 `/W4 /WX` sin errores ni avisos. DLL SHA-256
`1DAF8C09420CB684799E73994E85739F3D5DDA0F575BA4EE53F520B570BA780C`.
Pendiente instalación y prueba con NVDA; sin commit. Detalles:
[opciones-inicio.md](opciones-inicio.md).

**D: tooltip de objetos como menú (26 sep 2026, funcionamiento confirmado en inventario).**
D deja de pronunciar el tooltip completo de corrido. Abre una lista congelada
con guía, descripción y cada pareja nativa de `getTooltipData1/2`; flechas,
Inicio, Fin y F1 recorren una parte cada vez, y Retroceso vuelve al propietario.
Comparte el mismo lector entre inventario, comercio, saqueo y objetos del mundo,
sin retener `Item*` ni almacenamiento Ogre. Los separadores decorativos se
omiten. Release x64 v100 `/W4 /WX` sin errores ni avisos e instalada mediante
dev-install; DLL y español verificados por SHA-256. DLL `C9592A749DD1528416A8B9A668498A9C3CD616798BC06570EA7803D4207DFF9E`.
Log 04:04–04:07: nueve aperturas y 130 anuncios aceptados por Tolk, sin errores.
Munición 30/30 y 4/30, consumibles y arma se recorren por partes; cinco tooltips
nativos comparados visualmente no contienen texto ausente de la lectura. El
jugador confirma el funcionamiento y autoriza commit. Sin prueba específica en
suelo, comercio ni saqueo.
Detalles: [Menú navegable del tooltip](menu-tooltip.md).

**Editor al reclutar (23 sep 2026, funcionamiento confirmado).**
El hook excluía `EDIT_MIDGAME`: tras pagar por Zan el cursor no registraba su
editor. Ahora comparte el lector del editor inicial. Release x64 v100 `/W4 /WX`
sin errores/avisos, instalada por dev-install; DLL/español verificados y 177
archivos protegidos conservados. El jugador confirma funcionamiento con NVDA y
autoriza el commit; no detalla cada control por separado.
Detalles: [Editor al reclutar](reclutar-editor.md).

**Otros / Misc (22 sep 2026, funcionamiento confirmado).**
Decimotercera categoría después de Objetos recogibles; edificios físicos sin otra
clasificación y carteles, hasta 500 resultados con límite independiente.
«Cerca» comparte categorías e incluye yacimientos; quince modelos adicionales de
escaleras. Inicio/Fin registra decisiones e IDs FCS para reclasificar los objetos
que el jugador revise. Las consultas incompletas se anuncian. Se conservan las
exclusiones explícitas, asignaciones previas, preferencias y cambios de Alt+1–8.
221 comprobaciones específicas y regresiones de teclas/acciones pasan con frontera
simulada. Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por dev-install;
DLL/español verificados y 276 archivos protegidos conservados. Log
06:55:07–06:55:17: 46 Otros y recorrido real de tiendas, alfombras, estanterías,
repisas, tanque y carteles; seis Muro Interior se clasifican en navegación. Sin
recorte, excepciones ni fallos de voz/audio. El jugador confirma y autoriza el
commit; no valida cada escalera, recorte ni configuración personalizada.
Detalles y límites: [Otros / Misc](sonar-otros.md).

**Alt+1–8: acceso directo a categorías del sonar (22 sep 2026, funcionamiento confirmado).**
Alt+1 selecciona Neutrales; Alt+2, Hostiles; Alt+3, Recursos; Alt+4, Objetos
interactuables; Alt+5, Contenedores; Alt+6, Objetos recogibles; Alt+7,
Edificios; y Alt+8, Estructuras de navegación (rampas y puertas). Cada acceso
consulta la categoría aunque esté vacía, borra el objetivo anterior y anuncia
su recuento localizado (`0 buildings`, `0 hostiles`, etc.) cuando no encuentra
filas. Re/Av Pág conserva su
recorrido circular por los elementos de la categoría elegida; Inicio/Fin conserva
su recorrido por categorías no vacías. Las ocho teclas son configurables. Los
números 1–8 sin Alt siguen perteneciendo a la selección nativa de personajes y
no se retiran del mapa global de Kenshi. Pasan 24 comprobaciones predeterminadas
y 24 personalizadas de teclado, más 171 regresiones por idioma de la acción
predeterminada. Release x64 v100 `/W4 /WX` compilada sin errores ni avisos e
instalada mediante dev-install; DLL y español coinciden por SHA-256. DLL:
`96EFB8B1BD92B9F44DE807BA716B0BEF45F434F6E1D3ED7761E4292A1FF7907E`.
Log 06:55–07:02 confirma consultas directas con categorías vacías y no vacías:
`0 hostiles`, `0 resources`, `0 neutrals`, `0 interactable objects`, `0
containers`, 2 estructuras de navegación, 3 contenedores, 5 objetos recogibles,
14 hostiles y 16 neutrales. Re/Av Pág recorre después los objetivos y solicita
item1; Tolk y los controles de audio devuelven éxito. El jugador confirma el
funcionamiento y autoriza el commit. Sin excepciones ni fallos asociados.

**Colocación: resultado/audio y edificios cercanos (22 sep 2026, funcionamiento confirmado).**
El log 22:33:59–22:34:14 alterna correctamente `building1`/sonido 14 y
`building2`/sonido 15, con controles nativos coincidentes, y muestra el resultado
antes de posición, planta, rotación y altura. El jugador confirma que funciona
bien. Mayús+D consulta ahora desde la posición real de la vista previa hasta ocho
construcciones útiles en 20 metros, ordenadas por distancia, con nombre, hora y
piso; comparte los filtros del sonar y omite la vista previa actual. Tecla, radio
y límite son configurables; seis claves bilingües. Release x64 v100 `/W4 /WX`
sin errores/avisos e instalada por dev-install; DLL/español verificados por
SHA-256 (`ABE23762...` / `3667735E...`). Log del 22 sep, 00:02:08–00:03:03:
nueve consultas con siete edificios, distancias y horas actualizadas; voz correcta.
Ambos sonidos cargan y sus controles nativos coinciden. Sin excepciones ni fallos
de voz/audio. El jugador confirma funcionamiento y autoriza el commit. La muralla
defensiva de 01:02:58 conserva la limitación documentada de paredes encadenadas.
Detalles: docs/construccion-accesibilidad.md.

**Intercambio entre compañeros conscientes (21 sep 2026, pendiente NVDA).**
El log 21:49:53 muestra Comerciar con Manko san cancelado por `loot.awake`.
El lector admite ahora personajes del jugador conscientes y permite transferir
una unidad en ambos sentidos mediante el callback nativo, incluida mochila/equipo.
Conserva las guardas del saqueo ajeno y el alcance nativo desde cada origen;
el límite propio de recogida no se aplica al intercambio. Cinco claves bilingües.
2.274 comprobaciones con frontera simulada pasan. Release x64 v100 /W4 /WX sin errores/avisos, instalada por dev-install; DLL/español verificados. Pendiente prueba real; commit autorizado el 22 sep 2026.
Detalles: docs/intercambio-personajes.md.


**Alt+Intro: robo nativo; G: movimiento (21 sep 2026, pendiente NVDA).**
Los objetos soltados conservaban a veces propietario ajeno y Kenshi convertía
Intro en tarea 29, movimiento, porque faltaba el modificador de robo. Alt+Intro
presta ahora Alt/highlight al mismo productor nativo; G sustituye a Alt+Intro
para Go to. Funciona en sonar integrado, Alt+A, explorador y favoritos. Migra
solo el antiguo valor predeterminado y conserva personalizaciones. Pendiente
prueba auditiva. 171 comprobaciones por idioma de acción y 18 predeterminadas,
21 personalizadas y 18 de migración de teclado pasan con frontera simulada.
Release x64 v100 `/W4 /WX` sin errores/avisos e instalada; DLL compilada e
instalada SHA-256
`08D3AD545F3C014400E07F4311FFEC9D70B03A7B9EAB924C3BD3F4A250D614A4`.
[Detalles](recogida-objetos-soltados.md).

**Tareas permanentes (20 sep 2026, funcionamiento confirmado).**
Mayús+J abre la lista nativa; flechas recorren, Ctrl+arriba/abajo mueve y
Suprimir elimina. J pulsa el botón Tareas y anuncia el estado resultante.
Edición del personaje principal, palabras breves y foco conservado, identidad
y resultado revalidados; pausa/configuración conservadas. 70 comprobaciones
por idioma con frontera simulada y 10 de teclas personalizadas pasan.
Jugador confirma funcionamiento y autoriza commit tras revisión del log:
lectura, dos borrados confirmados y teclado restaurado, 04:21–04:22. Sin errores
ni fallos de voz registrados; sin trazas de reordenación/J en esta sesión.
[Detalles y límites](tareas-permanentes.md).
Release x64 v100 /W4 /WX sin errores/avisos e instalada por dev-install;
DLL/español coinciden por SHA-256 y 25 archivos protegidos conservados.

**S y selección: destino breve (17 sep 2026, funcionamiento confirmado).**
Distancia actual y rumbo geográfico de la orden de movimiento; conserva nombre,
salud y etiqueta del HUD. 35 comprobaciones y 163 regresiones por idioma con
frontera simulada pasan. Log: 515 y 469 metros al sur; 206 al noroeste, sin
fallos de voz ni excepciones. Jugador confirma funcionamiento y autoriza commit.
[Detalles](estado-destino-movimiento.md).

**Prospección accesible (17 sep 2026, funcionamiento confirmado; commit autorizado).**
Apertura nativa confirmada por capturas/log. Lector en dos secciones: columnas
del resumen separadas, Ambiente unido y recursos con cifra/selección. Intro usa
el botón nativo. Cinco aperturas, cuatro cierres y cambios Cobre/Agua/Cobre sin
errores; el jugador confirma funcionamiento y solicita el commit. 19 comprobaciones
del lector y 20 de teclas con frontera simulada. Mapa aún sin descripción espacial.
[Detalles](prospeccion.md).

**Prospección: corrección de visibilidad (17 sep 2026, pendiente NVDA/visual).**
El lector entraba al cargar en una ventana oculta, sin pulsación de P. Se exige
visibilidad propia y heredada al detectar y seguir la ventana; el log distingue
ambas. Falta repetir carga, apertura, cierre y reapertura. [Detalles](prospeccion.md).

**P: primera apertura de prospección (17 sep 2026, pendiente NVDA/visual).**
Solicita el botón nativo PROSPECTAR con key_prospect=p. La ventana del juego
permanece visible y se incorpora al lector genérico; Retroceso pide su cierre
nativo. Log de árbol y controles para evaluar el contenido real. Mapa aún sin
descripción accesible. Sin hooks ni offsets nuevos. [Detalles](prospeccion.md).

**Importar personaje: archivos y carpetas accesibles (17 sep 2026, funcionamiento confirmado).**
ListFiles y ButtonUp quedaban fuera del lector por carecer de texto primario.
Etiquetas L10n limitadas al diálogo nativo permiten acceder sin selección previa;
se conservan ruta/nombre, estado vacío y recuento. Arriba/abajo recorren controles;
izquierda/derecha eligen archivo y revelan la fila, Intro acepta mediante Kenshi.
Carpeta superior y Cancelar/Retroceso usan botones originales. Seis claves bilingües
y parámetros comprobados. Sin hooks ni offsets nuevos. El jugador confirma el
funcionamiento y autoriza el commit. Log: aceptación de Nikki y retorno al editor;
15 valores corporales coinciden con el archivo. No valida cada escenario aparte.
Release x64 v100 /W4 /WX sin errores/avisos e instalada por dev-install;
DLL/español verificados y 22 archivos protegidos conservados.
Detalles: docs/importar-personaje.md.


**[ / ]: pulso espacial al recorrer marcadores (17 sep 2026, funcionamiento confirmado).**
Cada favorito seleccionado solicita item1 antes de la lectura, reutilizando
PlaySelection del sonar con posición actual y comprobación de handle/base.
Comparte SonarSelection con Re/Av Pág: la siguiente selección corta la anterior,
incluidas listas vacías y favoritos no disponibles; repetir solo habla.
Focus periódicos y radares conservados. 63 comprobaciones existentes de audio
con WAV reales y controlador simulado pasan; no validan teclado/objetos nativos.
Release x64 v100 /W4 /WX sin errores/avisos e instalada el 17 sep mediante
dev-install; DLL/español/item1 verificados y 22 archivos protegidos conservados.
El jugador confirma que funciona bien y autoriza el commit, sin detallar cada
escenario individual. Detalles: docs/sonido-seleccion-sonar.md.



**Mayús+1–0: aviso breve de selección múltiple (16 sep 2026, funcionamiento confirmado).**
Kenshi conserva su alternancia nativa; el mod observa select_0–select_9,
respeta asignaciones/máscaras y consulta el resultado en el siguiente HUD.
Nombre, seleccionado/deseleccionado y total; sin salud ni tareas. No envía
otra selección. Identidades completas/índice y guardas de mundo/carga/foco;
total nativo incluye otros escuadrones. 147 comprobaciones por idioma con
frontera simulada pasan. El jugador confirma funcionamiento y autoriza el commit, sin detallar escenarios individuales. Release x64 v100
/W4 /WX sin errores/avisos e instalada por dev-install; DLL/español verificados
y 18 archivos protegidos conservados.
Detalles y evidencia nativa: docs/squad-accesibilidad.md.

**Focus 6/7 para marcadores (16 sep 2026, pendiente NVDA).**
Alt+M ofrece siete Focus y desactivación en octava posición. Lector de favoritos
y recuperación de campañas admiten tags 1–7; 1–5 conservan significado.
Focus 6 se conserva; Focus 7 se adapta a mono con original guardado localmente.
El radar de neutrales usa unit1.wav por indicación del jugador. Instalación y
empaquetado actualizados. 63 comprobaciones de audio y 11 de almacenamiento
pasan con frontera simulada. Release x64 v100 /W4 /WX sin errores/avisos e instalada;
DLL/español/tres WAV verificados y 20 archivos protegidos conservados.
Pendiente prueba auditiva, sin commit. Detalles: docs/focus67.md.

**H: lectura de salud confirmada (16 sep 2026; commit autorizado).**
Jugador confirma mejora y comunica datos parciales. Log: LifeBar9 con valor
159/160 y dos etiquetas; captura muestra <! que el filtro anterior no excluía.
Se omiten indicadores compuestos por <, > y !, conservando etiquetas reales.
Orden hablado: sangre, hambre, partes del cuerpo. 60 comprobaciones por idioma
pasan con widgets/voz simulados; filtro previo reproduce el fallo de la captura.
Release x64 v100 /W4 /WX sin errores/avisos e instalada; DLL/español verificados
y ocho configuraciones protegidas conservadas. El 16 sep el jugador confirma
funcionamiento y autoriza el commit, sin detallar escenarios individuales.
Las notas siguientes conservan el historial. Detalles: docs/salud-hud.md.

**H: lectura de salud por fila (15 sep 2026, pendiente NVDA).**
El log/captura muestra LifeBar4Value y LifeBar7Value separados de sus nombres:
la agrupación genérica por geometría decía dos 100 sueltos. H empareja ahora
LifeBarNDatapanel con LifeBarNValue por identidad de layout, conservando captions
nativos y negativos; omite indicadores de tendencia y texto de solo color.
Cabecera Health summary / Resumen de salud y aviso de datos parciales.
43 comprobaciones por idioma con widgets/voz simulados pasan; falta prueba
auditiva del árbol real. Release x64 v100 /W4 /WX sin errores/avisos e instalada;
DLL/español coinciden por SHA-256 y ocho configuraciones protegidas conservadas.
Sin commit. Detalles: docs/salud-hud.md.

**Re/Av Pág: sonido de selección (15 sep 2026, funcionamiento confirmado).**
Pulso único item1 antes de solicitar voz, con el posicionamiento de marcadores y
radar. Canal independiente, sin cola; 48 comprobaciones de audio simuladas pasan.
Release x64 v100 sin errores/avisos e instalada; hashes de DLL/español/item1/combat1
verificados y 88 archivos protegidos conservados. combat1 adaptado a mono con
autorización y original guardado. El jugador confirma funcionamiento y autoriza
el commit. [Detalles](sonido-seleccion-sonar.md).

**Ctrl+Intro: menú contextual nativo (14 sep 2026, pendiente NVDA).**
Abre el mismo productor del clic derecho sostenido y mantiene sus paneles
visibles durante la navegación. Captions/porcentajes, orden geométrico y tareas
proceden de los botones originales; contempla segundo panel con otro objetivo.
Arriba/abajo sincronizan resaltado y voz; Intro llama una vez al callback nativo,
Retroceso cierra ambas vistas. Reconsulta al confirmar, identidades completas,
selección/grupo/dependencias, IUnlinkWidget y cargas anidadas protegen la sesión.
Se elimina BuildActions; las opciones y el despacho de grupo son los de Kenshi.
Loot conserva lector accesible tras su orden nativa; V conserva su contrato propio.
127 comprobaciones por idioma con frontera simulada pasan; no validan productores
ni skins en el juego. Release x64 v100 /W4 /WX sin errores/avisos, instalada
por dev-install; DLL/español verificados y 104 archivos protegidos conservados.
Pendiente prueba auditiva y visual; sin commit.
Ctrl sustituye a Mayús por petición del jugador, también en el Intro numérico;
la cola de órdenes queda para más adelante. El CFG instalado hereda el nuevo
valor predeterminado de key_sonar_actions.
Log 17:52–17:55: Nikki ofrece cuatro filas navegables; seis aperturas vacías
en casas/puerta de ruinas y un objeto suelto. Se corrige estado propio frente
a heredado de MyGUI: paneles ocultos figuraban visibles y botones deshabilitados
podían aceptarse. La simulación anterior combinaba incorrectamente esos estados;
corregida, reproduce el fallo previo. Nuevas trazas registran tareas del productor,
tipo/inventario/destrucción.
Log 18:09–18:11: casas y puerta tienen destroyed=1, cero tareas y paneles 0/0;
confirma ausencia de menú nativo en esas ruinas. Anton ofrece cuatro opciones
y Esclavo Débil dos; tareas, botones y navegación hablada coinciden. Sin errores
registrados. No hay solicitud de ejecución; faltan edificios intactos/yacimientos
y confirmación del jugador. Revisión documental, sin recompilar ni reinstalar.
Investigación de la wiki y Steam 1.0.65: docs/menu-contextual-nativo.md.


**Menú M, Facción e IA (14 sep 2026, funcionamiento confirmado).**
M abre la ventana original y el selector hablado; izquierda/derecha o Re/Av Pág
cambian la pestaña visible e Intro entra. Relaciones, nombre de facción y
contratos/eventos; nueve casillas nativas de IA y formación. Research/Squads
integrados con retorno al selector y accesos T/Mayús+S conservados. 92 pruebas
del coordinador por idioma, 122 de Squad por idioma y 200 de Research entre
inglés/español pasan con frontera simulada. 28 claves bilingües coinciden.
Release x64 v100 /W4 /WX sin errores/avisos e instalada por dev-install;
DLL/español verificados y 116 archivos protegidos conservados. Jugador confirma funcionamiento; log 14:17–14:23 sin errores ni fallos de voz. Controles, alcance y evidencia: [menú M](map-faccion-ia.md).

**Categorías y acciones por identidad nativa (14 sep 2026, funcionamiento confirmado).**
Recursos por BF_MINE/BF_MINE_NATURAL, sin nombres. Categorías de edificios por
función y valores predeterminados FCS; personas/enemigos por registro propio y
hostilidad nativa, objetos por tipo interno. Use consulta getDefaultTask y lo
revalida al confirmar; caminar y abrir inventario no se duplican como Use.
Open inventory admite edificios físicos con inventario nativo existente, también
vacío; reutiliza pareja, recogida, robo, espacio, distancia y recibos de Loot.
Desaparece sonar_resource_names; asignaciones personalizadas conservadas.
1.068 comprobaciones de categorías/acciones y 580 de inventarios con frontera
simulada pasan; 15 claves bilingües y parámetros coinciden. Contratos contrastados
en Steam 1.0.65, incluidos slots virtuales. Release x64 v100 /W4 /WX sin
errores/avisos e instalada por dev-install; DLL/español coinciden por SHA-256
y 140 archivos protegidos conservan sus hashes.
El jugador confirma que los recursos y demás elementos funcionan bien y autoriza
el commit. Detalles y límites: docs/identidad-nativa.md.

> Documento de arranque y de referencia. Fija los hechos verificados, la decisión de
> arquitectura, el **contrato de instalación** (qué hace exactamente el `.bat`) y el
> orden de trabajo. Escrito el **1 de septiembre de 2026** contra Kenshi **1.0.68**;
> ampliado el **2 de septiembre** con la Fase 1 (§8b) y la Fase 2 (§8c), cuyo
> primer peldaño ya está verificado de oído.
>
> Continúa la línea de *Fear & Hunger 1*, *Graveyard Keeper* y *The Unseen Banner*
> (Battle Brothers, `D:\repos\battle brothers`), de donde se portan las convenciones.
> La ficha de viabilidad previa es `D:\repos\prospections\prospect\kenshi.md`.

---

### 13 sep 2026: estados automáticos solo del seleccionado

El último log contiene 537 cambios de tarea de cinco personajes en menos de
un minuto. Watcher filtraba la voz por configuración, pero no por selección.
Ahora solo habla de `selectedCharacter`, el personaje principal del HUD,
también con selección múltiple. Tareas, estados médicos y combate de los demás
siguen en Alt+D; tampoco generan resúmenes de eventos ni consumen presupuesto.
Las referencias se actualizan para todos, sin repetir tareas antiguas al cambiar
de personaje. 520 comprobaciones con frontera simulada pasan; la versión previa
falla 206. Release x64 v100 `/W4 /WX` sin errores/avisos, instalada mediante
dev-install; DLL/español coinciden y 134 archivos protegidos conservados.
El 14 sep el jugador confirma funcionamiento normal y autoriza el commit. Evidencia y alcance en
[avisos de navegación y estados](navegacion-avisos.md).

### 13 sep 2026: menú de escuadrones con Mayús+S

Funcionamiento confirmado y commit autorizado. Log 23:07–23:15: traslado de
Jaffar y Mike a Exploradores, nueva identidad y refresco inmediato de Miembros,
cierre nativo y avisos de Tab/seleccionar todos para escuadrones de dos y tres
personajes. Sin excepciones ni fallos de voz registrados. Las notas siguientes
conservan el historial de implementación; límites en la documentación enlazada.

Tab anuncia el escuadrón activo después del cambio nativo; GRAVE anuncia la
selección real de todos sus miembros. Siguen las asignaciones nativas y se
suspenden en menús/carga/foco. 117 comprobaciones por idioma con frontera
simulada pasan; pendiente oír los avisos nuevos en Kenshi, sin commit.

SquadAccess abre también la pestaña nativa Squads. Tres secciones, edición del
nombre, creación/eliminación, reordenación, movimiento/intercambio de miembros
y confirmación nativa de despedida. Pausa, foco, barreras e identidades protegidas.
La prueba de traslado 22:00–22:01 falló antes del arrastre: la comparación virtual
de handles del SDK llamaba a la sobrecarga bool, contrastado con v100 y la tabla
nativa. Se sustituye por identidad completa y personaje resuelto. Intro sobre un
miembro abre los otros escuadrones; arriba/abajo elige e Intro ejecuta el arrastre
nativo. Un único escuadrón se anuncia sin abrir submenú. El jugador confirma
traslados y pide refrescar Miembros. La revisión usa el handle nuevo después
del arrastre para verificar/focalizar el destino y anuncia su fila actualizada.
92 comprobaciones por idioma pasan; pendiente repetir el refresco con NVDA,
sin commit. Las transferencias requieren paneles
nativos simultáneamente disponibles. [Controles y límites](squad-accesibilidad.md).

### 13 sep 2026: radar de unidades neutrales

Actualización del 13 sep: radar de neutrales con Alt+U y Alt+Mayús+U,
clasificación nativa compartida con el sonar, grupos y comportamiento de Alt+W
y sonido units.wav independiente. Funcionamiento confirmado por el jugador con NVDA;
alcance y comprobaciones en [radar de neutrales](radar-neutrales.md).

### 12 sep 2026: construcción accesible, Torch Post confirmado

B activa el modo nativo y la navegación hablada, conservando seis secciones.
Av Pág/Re Pág cambian paneles; flechas aplican categorías y edificios; variantes,
materiales y descripción vienen del juego. Intro entra en colocación y otra
pulsación solicita un plano provisional por el propietario nativo. Movimiento,
rotación, altura, inclinación, piso, deshacer y botones Confirmar/Cancelar.
Rayo y máscaras nativos, proyección compartida y barreras de teclado. Solo
PREVIEW_NORMAL; paredes encadenadas pendientes. Confirmar se anuncia como
solicitud, sin afirmar que el edificio esté terminado. La versión corregida pasa
249 comprobaciones temporales con frontera simulada. El jugador confirma que
construyó un Torch Post y autoriza el commit. Log 23:59–00:05: plano provisional,
Confirmar, controles devueltos, tarea Building, antorcha detectada por sonar y
quicksaves correctos; sin excepciones ni fallos de voz registrados. Otros edificios,
precisión del cursor en distintos terrenos y todas las rutas de cierre no quedan
validados por esta sesión.
Controles, evidencia y límites: [construcción](construccion-accesibilidad.md).

### 11 sep 2026: accesibilidad de Research

El jugador confirma el funcionamiento y autoriza commit tras revisar la sesión
13:14:59–13:17:48: categorías y planos correctos, descripción, cierre, controles
y favoritos restaurados; sin excepciones ni fallos de voz. Operaciones de cola
con banco/materiales todavía no validadas. Las notas siguientes son históricas.

Corrección posterior a la prueba parcial: el resaltado cambiaba pero los planos
seguían en Core. Arriba/abajo ejecutan ahora `researchTypeSelect` y verifican la
categoría nativa antes de leer sus planos. 192 comprobaciones con frontera corregida
pasan; la versión anterior falla 12. Pendiente repetir con NVDA.

T abre la ventana nativa y la navegación hablada juntas; T/Retroceso cierran ambas.
Tres secciones, categorías nativas, planos en orden visual, cola completa y D para
descripción/requisitos. Intro añade; Suprimir retira; Ctrl+arriba/abajo reordenan
por delegates nativos con resultado comprobado. Identidad estable, pausa y controles
compartidos, barreras y limpieza al cargar. Mayús+T se conserva. 174 comprobaciones
con frontera simulada pasan. Uso, evidencia y límites en
[Research](research-accesibilidad.md). Pendiente de prueba real con NVDA.

### 11 sep 2026: inventario visual sincronizado con I

I abre la ventana nativa junto con la lista hablada y comprueba visibilidad y
dueño antes de anunciarla. Cerrar cualquiera termina la sesión; conserva pausa
y barrera de teclas. 25 comprobaciones con frontera simulada pasan; pendiente
de prueba completa con NVDA. La nueva captura confirma la ventana visible.
Se corrige también el resumen: lee total/capacidad y clasificación del panel
nativo (20/16 y Lightweight en la captura); 17 comprobaciones con frontera
simulada pasan. Detalles: [inventario-visual.md](inventario-visual.md).

Confirmado por el jugador el 11 sep tras corregir el orden de las filas:
getLineByNum recorre claves, por lo que ahora se ordenan captions por posición
vertical. 1.461 comprobaciones simuladas pasan; el log de 11:22 confirma 20/16
y Lightweight al abrir y repetir, cierre y controles devueltos, sin fallos de
voz registrados. El jugador autoriza el commit de todos los cambios pendientes.

### 10 sep 2026: guardar y cargar partidas

Save Game y Load Game ya se abren desde la navegación del menú de pausa.
Lista de partidas, nombre editable, datos nativos, casilla de reposicionar,
botones y confirmaciones por teclado y voz. Load también desde el título.
Implementación compilada e instalada; pendiente de validación con NVDA. Fuentes, controles,
comprobaciones y límites: [guardar y cargar](guardar-cargar.md).

### 10 sep 2026: vigía de enemigos por círculos

Alt+Mayús+W activa la detección automática y Alt+W anuncia cantidades por nombre.
Greedy set cover de radio 25 metros, un sonido espacial por grupo, misma mezcla
que los favoritos; conserva los demás avisos del vigía. Compilado e instalado,
confirmado por el jugador tras la prueba con NVDA. Diseño y comprobaciones en [vigía de enemigos](vigia-enemigos.md).

### 9 sep 2026: avisos de tiempo y clima

`Environment` anuncia las cuatro fronteras de seis horas y los cambios de clima
regional del personaje seleccionado. Mayús+T conserva día/hora/dinero y añade
clima, incluso en pausa. Por petición expresa, estos avisos no van a Alt+D.
La primera instalación cerró Kenshi al consultar el clima después de Continue:
volcado de las 15:40:31, nulo en `addWeatherListener` al confundir bioma de terreno
con región meteorológica. Se retira la suscripción. La corrección consulta el
sector → grupo → región del seleccionado, con enlaces nulos protegidos y
compatibilidad limitada al ejecutable Steam 1.0.65 examinado. Otros ejecutables
conservan el reloj; el clima queda no disponible. Release x64 v100 `/W4 /WX`
instalada sin errores ni avisos; 402 comprobaciones bilingües y 28 de cabecera
con frontera de juego simulada pasan; 14 claves coinciden. DLL/español verificados;
20 archivos protegidos conservados. Pendiente repetir la carga y prueba con NVDA;
commit autorizado el 10 sep, con avisos por cambio de clima pendientes porque
el jugador aún no ha observado un cambio. Causa, corrección y límites: [`tiempo-clima.md`](tiempo-clima.md).

### 9 sep 2026: menú de Escape y Options

Navegación hablada por los seis botones del menú de pausa, con Options y
Resume operables. Options cubre las cinco pestañas nativas, valores, casillas,
descripciones, números editables y ambas asignaciones de teclas. Las otras
secciones del menú se leen pero todavía no se abren desde la navegación del mod.
El jugador confirma navegación y edición numérica y autoriza el commit.
El log de las 14:52 confirma Shadow Range de 9000 a 2000. Los demás casos
pendientes se detallan junto a las fuentes y comprobaciones:
[`opciones-pausa.md`](opciones-pausa.md).

### 9 sep 2026: avisos de navegación sin cancelar y cambios de tarea

Por petición del jugador, el bloqueo avisa con `interrupt=false` cada 20
segundos sin progreso, descontando pausas, y nunca borra órdenes ni detiene
al personaje. Watcher anuncia nombre y cada nueva tarea nativa observada
(Move order, Aimless, Operating machine, etc.), también sin interrupción.
Detalles, comprobaciones y prueba auditiva pendiente:
[`navegacion-avisos.md`](navegacion-avisos.md).

### 21 sep 2026: Inicio/Fin omiten también Aliados

Inicio/Fin conservan el orden circular y la omisión de categorías vacías, pero
ya no entran en Aliados. `{`/`}` son la ruta directa para los personajes de todos
los escuadrones. Si las otras once categorías están vacías, la voz lo limita
explícitamente a «las demás categorías» aunque existan aliados. Alt+A conserva
Aliados y sus doce categorías; Re/Av Pág conserva el filtro enfocado.
Pasan 16 comprobaciones de teclas predeterminadas, 19 personalizadas y 167 por
idioma de acción/localización. Release x64 v100 `/W4 /WX` sin errores ni avisos,
instalada mediante dev-install; DLL compilada e instalada SHA-256
`C515826AF5D16C841F9B95ACA8BABCF05F80ED7EC283028EFE7E9067B8780C9A`.

### 9 sep 2026: Inicio/Fin omiten categorías vacías

Inicio/Fin desde el mundo buscan la categoría anterior/siguiente con resultados,
con el orden circular y los filtros actuales del sonar. Se consulta cada candidata
al pulsar, sin descripciones individuales; no se guardan recuentos entre pulsaciones.
Una vuelta completa como máximo permite volver a la única categoría con elementos
o anunciar que no hay objetivos si todas están vacías. Se reinicia el objetivo para
que Av Pág/Re Pág empiecen por el primero/último. Alt+A conserva todas las categorías,
incluidas las vacías. Esta nota sustituye ese comportamiento de las notas históricas.
Release x64 v100 con /W4 /WX compilada sin errores ni avisos, instalada mediante
tools/dev-install.ps1. DLL/español coinciden por SHA-256; configuración y favoritos
conservados. 98 309 escenarios temporales de la rama real de navegación con consultas
del juego simuladas pasan; apertura y navegación de Alt+A sin cambios. Estas
comprobaciones no miden latencia ni sustituyen la prueba en Kenshi con NVDA.
Pendiente de verificar con NVDA: ambos sentidos, vuelta completa, cambios al moverse,
una sola categoría con resultados, ausencia de objetivos y categorías vacías en Alt+A.

### 9 sep 2026: favoritos conservados al reconstruir el HUD

La corrección posterior de pérdida de favoritos al reconstruir el HUD y la
persistencia compartida entre guardados de una misma partida se describen en
[`marcadores.md`](marcadores.md). Instalada con recuperación de los dos favoritos
de quicksave para sus cuatro guardados vinculados, sin modificar las partidas.
El jugador confirma haberlo probado y autoriza el commit el 9 sep. El log de
09:48–09:50 corrobora dos favoritos cargados de autosave0 y audio del recurso.

### 9 sep 2026: inventario de recursos y recogida

Ampliación posterior: la prueba 10:53 confirma una recogida a 87,301 metros.
El jugador pide un máximo provisional de 5 metros para recoger de recursos y
personajes caídos, conservando consulta remota. Compilación final conjunta con
los cambios de navegación por petición del jugador; confirma que funciona bien
y autoriza el commit el 9 sep 2026. La confirmación no detalla todos los casos.
Detalles: [distancia-inventarios.md](distancia-inventarios.md).

El jugador confirma apertura y recogida con NVDA. Mayús+Intro sobre un yacimiento
del sonar, explorador o favoritos ofrece Open inventory después de Use.
Se abre una pareja nativa de inventarios; arriba/abajo leen producto y cantidad,
Intro recoge una unidad y derecha/izquierda permiten consultar el inventario
propio. Conserva el trabajo de minería, pausa previa y controles. Reutiliza la
confirmación de recogida del saqueo y anuncia inventario vacío y rechazos.
El log de las 09:10–09:11 corrobora Iron Resource desde el explorador, descripción
con D, una unidad de Raw Iron desde out hasta Inventory con la misma identidad
y controles devueltos al cerrar. Sin excepciones ni fallos de Tolk. La captura
muestra pausa y Goal: Operating machine. Commit autorizado; la venta, otras rutas
de apertura y demás casos específicos siguen pendientes.
Investigación, límites, comprobaciones y prueba del jugador:
[`mineria-recogida.md`](mineria-recogida.md).

### 9 sep 2026: estadísticas del objetivo y estado al seleccionarlo

Mayús+V sobre un personaje del sonar, del explorador o de los favoritos abre una
instantánea de sus estadísticas, también dentro de Alt+A. Lee una fila por
pulsación; ataque y defensa incluyen valor efectivo y modificador por elección
del jugador. Facción y un estado prioritario se comparten entre las cuatro
listas. El jugador confirma que funciona y autoriza el commit tras revisar el
log del 9 sep: lectura completa de Slavemonger desde favoritos y controles
devueltos al cerrar, sin excepciones ni fallos de Tolk. Fuentes, alcance y prueba en
[`estadisticas-objetivo.md`](estadisticas-objetivo.md).

### 8 sep 2026: marcadores sonoros de favoritos

La ampliación posterior de favoritos sonoros está documentada en
[`marcadores.md`](marcadores.md): Alt+M para asignar Focus 1/2/3 o quitar un
marcador; corchetes para recorrerlos; reproducción posicional con inicios
escalonados cada medio segundo y persistencia por guardado dentro de la carpeta
del mod. El jugador confirma el paneo/pitch; el nuevo escalonado está pendiente
de verificación auditiva con NVDA. Conserva las sesiones compartidas
de entrada y pausa descritas a continuación.

### 8 sep 2026: controles bloqueados tras diálogo y comercio

El jugador informa de silencio en flechas, Alt+Inicio y Alt+Fin. La sesión de
18:49–19:21 confirma que el explorador funciona hasta las 18:54:02. A las
18:54:10 se ordena hablar con Barman y aparece la conversación inmediatamente;
a las 18:54:14 se abre el comercio, que se cierra a las 18:58:52. Desde las
19:19:19 el HUD registra repetidamente `world key ignored; query 1, control 0,
modal none`: recibe las teclas, pero `CanExplore` las rechaza por controles
desactivados. El sonar modal y las consultas de hora siguen respondiendo.
No es un fallo de Tolk ni del texto abreviado de cercanos.

`Modal` y `Cursor::GameplayControl` guardaban copias independientes de
`InputHandler::controlEnabled`. Si el diálogo aparece mientras Intro mantiene
pendiente la devolución del menú de órdenes, Cursor guarda el `false` temporal
del menú. Modal devuelve `true`, Cursor vuelve a bloquear mientras habla el
personaje y, al cerrar, restaura su `false`. El comercio hereda ese estado y lo
devuelve al salir. La coincidencia exacta entre fotogramas no estaba trazada en
el log; la secuencia se reproduce con el código anterior y Kenshi simulado.

`GameplayInput` conserva ahora una sola copia anterior al primer bloqueo y
registra dos propietarios, pantalla y lista. Tomar control varias veces desde
un mismo propietario es idempotente; liberar uno mantiene el bloqueo del otro.
Solo el último devuelve el estado original. Se conserva una habilitación que
una ventana nativa haya hecho al cerrar, y no se habilita por defecto un estado
originalmente desactivado. Cursor y Modal conservan sus esperas hasta soltar la
tecla; la pausa sigue bajo la gestión previa de Modal. No se elimina ninguna
guarda de exploración, foco, edición ni modo de juego. El log registra tomas y
devoluciones, y el rechazo del HUD añade pantalla y modo de entrada.

114 comprobaciones temporales fuera del repositorio ejecutan el `Modal.cpp`
real, la función real `Cursor::GameplayControl` extraída sin cambios y el nuevo
`GameplayInput.cpp`, con el límite de Kenshi simulado. Incluyen el paso órdenes
→ diálogo → comercio, ambos órdenes de liberación, teclas mantenidas,
reapertura, confirmación sobre comercio, reset, exclusión de listas y estados
nativos habilitado/deshabilitado, en pausa y en marcha. El código anterior
falla 11 comprobaciones; la corrección pasa las 111. Esto no verifica el orden
real de eventos de Kenshi ni sustituye la prueba del jugador con NVDA.

Release x64 v100 con /W4 /WX compilada sin errores ni avisos. Instalada mediante
`tools/dev-install.ps1` con Kenshi cerrado. DLL y español instalados coinciden
por SHA-256; CFG del jugador, preferencias del sonar, `Plugins_x64.cfg`,
`data/mods.cfg` y `RE_Kenshi.ini` conservan sus hashes anteriores.

El jugador confirma que funciona y autoriza el commit el 8 sep 2026, tras
pedirle reiniciar Kenshi, hablar con Barman, abrir y cerrar el comercio con
Retroceso y comprobar flechas, Alt+Inicio y Alt+Fin. Su confirmación valida la
recuperación de la exploración; no documenta por separado todos los casos de
cámara, Espacio, diálogo sin comercio, teclas mantenidas o pausa previa en
ambos estados.

### 8 sep 2026: cercanos del cursor sin distancia por objeto

Por petición del jugador, `Explorer::NeighbourText` omite la distancia de cada
objeto: «Stool, right, 1 metre» pasa a «Stool, right». Afecta al barrido con flechas,
a Ctrl+Re/Av Pág y a la repetición del elemento seleccionado. Conserva nombre,
dirección, indicación de coincidencia con el cursor, altura significativa y piso;
también facción/actividad al seleccionar personajes. La posición del cursor desde
el personaje conserva su distancia. No cambian radio, filtros, orden por distancia,
identidades, cantidad de resultados ni órdenes. El radio horizontal predeterminado
es 3 m y el margen vertical 2 m; ambos siguen siendo configurables.

El último log revisado, del 8 sep de 18:27:54 a 18:30:26, registra a las 18:29:26
17 objetos cercanos con distancias repetidas de 1–3 metros, y a las 18:29:36–39
las mismas distancias al seleccionarlos individualmente. No registra excepciones
ni respuestas falsas de Tolk. Esta revisión corresponde a la versión anterior;
el jugador autoriza el commit de la lectura abreviada tras ambos ajustes.
Compilación Release x64 v100 con /W4 /WX completada sin errores ni avisos.
Instalada con `tools/dev-install.ps1`: DLL y español coinciden por SHA-256;
CFG del jugador, preferencias del sonar y tres archivos externos conservados
con hashes idénticos. La autorización no documenta por separado todos los casos
de barrido, ciclo individual y repetición con NVDA.
Esta nota sustituye la lectura de distancias individuales de las notas históricas.
Por petición posterior, la navegación cíclica por los elementos del cursor y su
repetición omiten también «Nearby»: «Water Jug, right, 1 metre above. 6 of 16».
El barrido completo conserva la introducción de su lista de cercanos.

## 0. Qué es este proyecto y qué no es

Un **mod de accesibilidad** para jugadores ciegos de Kenshi. Se distribuye aparte y
se instala aparte.

**El juego original no se toca.** Ni un archivo de `data/` reescrito, ni un `.exe`
parcheado, ni un asset sustituido. Todo lo que el mod aporta vive en su propia
carpeta bajo `mods/`, y las únicas tres cosas que se escriben fuera de ella son
entradas de configuración documentadas por el propio juego y por RE_Kenshi
(§3), reversibles y registradas en un manifiesto (§4.6).

**Nombre: Walking Through the Black.** Decidido, no provisional. Como identificador
técnico (carpeta de mod, `.dll`, `.mod`, manifiesto, clave de registro) se usa
`WalkingThroughTheBlack`; para nombres de archivo cortos —copias de seguridad, prefijos
de log— el slug **`wttb`**. Estas tres formas son las únicas: no inventar variantes.

**Licencia: GPL-3.0, y no es opcional.** RE_Kenshi es GPLv3 y KenshiLib también, y
su README dice explícitamente que «KenshiLib plugins must also be released under the
GPLv3». Nuestro plugin enlaza contra KenshiLib: el repo entero nace GPL-3.0. Ventaja
colateral: podemos **redistribuir RE_Kenshi dentro de nuestra release** (§4.4)
siempre que acompañemos la oferta de fuentes.

---

## 1. Hechos verificados en esta máquina

Comprobado el 1 sep 2026, no asumido:

| Hecho | Valor |
|---|---|
| Ruta del juego | `C:\Program Files (x86)\Steam\steamapps\common\Kenshi` |
| Steam AppID | **233860** (`appmanifest_233860.acf`, `installdir = Kenshi`, buildid 13871665) |
| Versión | **1.0.68** (única cadena `1.0.6x` presente en `kenshi_x64.exe`) |
| Ejecutable | `kenshi_x64.exe`, 36,7 MB, x64 |
| Tamaño instalado | 11,47 GB en 15.516 archivos |
| `data\mods.cfg` | **0 bytes** — ningún mod activo |
| `mods\` | solo `readme.txt` — instalación limpia |
| Workshop | `steamapps\workshop\content\233860` **no existe** |
| `%LOCALAPPDATA%\kenshi` | **no existe** → el juego **nunca se ha ejecutado** aquí |
| Layouts MyGUI | **52** archivos `.layout` en `data\gui\layout`, 305 KB en total |
| `logs\` | vacío |

`Plugins_x64.cfg` está virgen. Contenido literal actual:

```
# Defines plugins to load

# Define plugin folder
PluginFolder=.\

# Define plugins
Plugin=RenderSystem_Direct3D11_x64
Plugin=Plugin_ParticleUniverse_x64
Plugin=Plugin_Terrain_x64
```

Dos consecuencias prácticas:

1. **El primer arranque del juego es un paso de trabajo, no un trámite.** Nunca se ha
   abierto: no hay `settings.cfg`, ni carpeta de guardados en `AppData`, ni idea
   empírica de cómo se comporta el *launcher*. Hay que arrancarlo **en limpio, antes
   de instalar nada**, y anotar qué lee NVDA (ver la auditoría P0-1 en §8).
2. **El menú principal del juego no tiene botón de Mods.** `Kenshi_MainMenu.layout`
   solo declara `ContinueButton`, `NewGameButton`, `LoadGameButton`,
   `ImportGameButton`, `OptionsButton`, `CreditsButton`, `ExitButton` y `VersionText`.
   Los mods se eligen en el **launcher previo** (ventana nativa Win32, no MyGUI, con
   pestañas *Video settings* / *Mods* / *Changelog*), que es el que escribe
   `data\mods.cfg`. Ese launcher está **fuera** del alcance de nuestro plugin: nuestro
   código aún no se ha cargado cuando aparece.

   > ✅ **Verificado de oído el 1 sep 2026: el launcher SÍ es accesible con NVDA**, las
   > tres pestañas incluidas. Y el instalador de RE_Kenshi también, al 100 %.
   >
   > Esto rebaja el riesgo nº 3 de «puede bloquear al jugador en el primer paso» a
   > «no es un problema». Conviene ser honesto con la consecuencia: que el instalador
   > escriba `mods.cfg` (§4.5) sigue siendo lo correcto —un paso menos, y ninguno de
   > ellos con ratón— pero **ya no es imprescindible**, como se afirmó antes de
   > comprobarlo. El jugador podría activarlo a mano perfectamente.

Ya presente en el repo: `plugin\Tolk.dll` y `plugin\nvdaControllerClient64.dll`,
ambas **x64** (verificado en la cabecera PE, `machine=0x8664`). Es la bitness correcta:
a diferencia de Battle Brothers, aquí las DLL se cargan **dentro** del proceso del
juego, que es de 64 bits.

### 1.1 Estado del toolchain en esta máquina

| Pieza | Estado |
|---|---|
| Visual Studio Community **2026** (18.2.11415.280) | ✅ instalado, `C:\Program Files\Microsoft Visual Studio\18\Community` |
| Visual Studio Build Tools 2026 | ✅ instalado |
| Workload de C++ (MSVC 14.50) | ✅ instalado |
| **Platform toolsets para x64** | `v145` (VS 2026) y **`v100`** |
| **Toolset `v100` (VC++ 2010 x64)** | ✅ **instalado** (1 sep 2026): `cl.exe` **16.00.40219.01 SP1**, x64 nativo, con Windows SDK **7.1** |
| Git 2.53 + **Git LFS 3.7.1** | ✅ instalados (LFS hace falta, ver P0-3) |
| .NET SDK 8.0.424 | ✅ (solo lo necesitaría el Plan B) |

> **Corrección (1 sep 2026).** Este cuadro decía antes «toolsets disponibles: v150,
> v160, v170, v180». Eso era leer mal la instalación: `v150`…`v180` son las carpetas
> de *MSBuild* (`MSBuild\Microsoft\VC\v180\`), la versión del sistema de compilación,
> no valores de *Platform Toolset*. El único que existe de verdad es el que aparece en
> `v180\Platforms\x64\PlatformToolsets\`, y ahí hay exactamente una entrada: **`v145`**.
> El commit del primer plugin también se equivocó, por el otro lado, al decir que «el
> catálogo se queda en v140». Dato bueno: **v145, y solo v145**, que es justo el que
> usa el `.vcxproj`.

Es decir: **el bloqueo de la Fase 1 quedó levantado**, y la Fase 1 ya lo gastó. `v100`
compila también los ejemplos de KenshiLib, MyGUI y hooks incluidos, que es la forma
exacta de lo que había que hacer.

En P1-1: el `.vcxproj` enlaza ya `KenshiLib.lib` y `MyGUIEngine_x64.lib`,
así que **`v100` es el valor por defecto de `WttbToolset`** y `v145` deja de servir —
no por capricho, sino porque a partir de ahí se comparte ABI con el juego. Con el
toolset vino además el cambio de CRT, de estática a dinámica, por el heap y no por el
ABI: ver §8b.

### 1.2 Las cuatro trampas de `v100` en esta máquina

Ninguna se anuncia con claridad, y las cuatro están ya resueltas en el `.vcxproj`
(bloque condicionado a `WttbToolset == v100`) o en `src\compat\`:

| Síntoma | Causa | Solución |
|---|---|---|
| `MSB8003: Could not find WindowsSDKDir`, y detrás una pared de `C1083` | Los `.props` de `v100` leen la ruta del SDK de la clave de registro de **v7.0A**, el SDK que venía con el IDE de 2010. Aquí solo está el **7.1** independiente | `WindowsSdkDir` se lee de la clave de v7.1 |
| `CL.exe exited with code -1073741515` (`0xC0000135`), sin imprimir nada | `v100` usa por defecto el compilador **cruzado** `bin\x86_amd64`, y con solo *«X64 Compilers and Tools»* instalado `mspdb100.dll` existe únicamente en `bin\amd64`. Cualquier `cl.exe` de 32 bits muere buscándola | `ExecutablePath` pone primero `bin\amd64`, el nativo x64 |
| `TRK0002: Failed to execute command... The handle is invalid` | El *FileTracker* del MSBuild moderno no sabe conducir estas herramientas | `TrackFileAccess=false`. Cuesta precisión en compilación incremental y nada más |
| `fatal error C1083: Cannot open include file: 'ammintrin.h'` en cuanto algo llega a `<intrin.h>` — es decir, en cuanto se toca KenshiLib | Falta esa cabecera de `VC\include`, y solo esa: es el rastro conocido de instalar el SDK 7.1 sobre VC++ 2010 SP1. El parche oficial (KB2519277) **ya no se descarga**: su URL da 404 | `src\compat\vc10\ammintrin.h`, un sustituto vacío y documentado, **el último** en la ruta de includes para que una cabecera real siempre gane |

Y una quinta que no es de `v100` sino del reparto de cabeceras de KenshiLib, aparecida
al llegar el sonar a `ZoneManager.h` (P2-2, 2 sep 2026): las cabeceras de Ogre se
incluyen entre ellas **por nombre pelado**, como se compila Ogre. `ZoneManager.h` pide
`ogre\Math\Simple\OgreAabb.h`, que pide `Array\OgreArrayConfig.h`, que pide
`"OgreConfig.h"` y solo lo encuentra si la carpeta `ogre` está ella misma en la ruta de
includes. Ninguno de los ejemplos del SDK llega tan lejos, así que a ninguno le hizo
falta. Solución: `$(WttbDeps)\KenshiLib\Include\ogre` en `IncludePath`, detrás de
`Include` para que no tape nada.

Y una corrección a lo que decía este documento: **el MSBuild de VS 2026 sí resuelve
`v100`**. No está en su catálogo (`v180\Platforms\x64\PlatformToolsets\` solo tiene
`v145`), pero cae a la ubicación clásica `MSBuild\Microsoft.Cpp\v4.0\`, donde `v100`
—y `v90`, y `Windows7.1SDK`— sí están registrados. No hace falta el MSBuild 4.8.

---

## 2. Decisión de arquitectura: plugin nativo in-process

La cadena de carga completa, de arranque a voz:

```
kenshi_x64.exe
  └─ Ogre lee Plugins_x64.cfg
       └─ RE_Kenshi.dll        (inyección + sistema de plugins)
            └─ KenshiLib.dll   (estructuras del juego + hooks multiplugin)
                 └─ WalkingThroughTheBlack.dll   ← nuestro código
                      ├─ MyGUI  (leer el árbol de widgets)          } mismo proceso,
                      ├─ hooks  (daño, diálogo, selección, ...)     } mismo hilo de UI
                      └─ Tolk.dll vía LoadLibrary → NVDA / SAPI
```

Punto de entrada de un plugin, tal cual lo define el ejemplo *Hello World*:

```cpp
#include <Debug.h>

__declspec(dllexport) void startPlugin()
{
    DebugLog("Hello world!");
}
```

### 2.1 La consecuencia que decide el instalador: **no hace falta `play.bat`**

> ✅ **CONFIRMADO de oído el 1 sep 2026.** La cadena entera funciona dentro del proceso
> del juego: RE_Kenshi carga nuestro DLL desde `mods\`, Tolk carga con él, NVDA lo
> detecta y habla. No hay app compañera y **no hay `play.bat`**. El jugador lanza
> Kenshi desde Steam y punto. El Plan B del §2.2 queda archivado, no descartado: el
> diseño condicional del §4.7 se mantiene por si algún día hiciera falta.

Es la diferencia estructural con Battle Brothers, y conviene entenderla bien porque
determina todo el §4.

| | Battle Brothers | Fear & Hunger | **Kenshi** |
|---|---|---|---|
| ¿Dónde vive la voz? | Proceso aparte (.NET) | En el juego | **En el juego** |
| ¿Por qué? | Coherent renderiza a textura; el juego es x86 y no hay vía nativa cómoda | El mod ya corre dentro | El plugin **es** código nativo x64 en proceso |
| ¿`play.bat`? | **Sí**, obligatorio: hay que arrancar dos cosas | **No** | **No** |

En Kenshi, `Tolk.dll` se carga con `LoadLibrary`/`GetProcAddress` desde nuestro propio
`.dll`, que ya está dentro del juego. No hay segundo proceso que lanzar, no hay puente
que sincronizar, no hay orden de arranque que respetar. **El jugador lanza Kenshi desde
Steam como siempre.** Ese es el caso Fear & Hunger, y es el mejor de los dos mundos:
menos piezas, menos que explicar, menos que fallar.

Usar la API **en C** de Tolk (`Tolk_Load`, `Tolk_Output`, `Tolk_Unload`) y no la de C++
no es un detalle: esquiva cualquier incompatibilidad de ABI entre nuestro binario
compilado con el toolset de 2010 y la DLL de Tolk. Es la misma razón por la que la
compañera de Battle Brothers usa P/Invoke.

### 2.2 La condición exacta que reintroduciría el `play.bat`

Un solo escenario lo trae de vuelta: que **Plan B** se active. Plan B es el fallback
de la ficha de viabilidad — si cargar Tolk dentro del proceso resulta inviable
(conflicto del toolset de 2010 con la CRT de Tolk, deadlock en el hilo de UI, o que
NVDA no acepte el cliente desde ese proceso), el plugin escribe a un *named pipe* y
una app compañera habla por Tolk desde fuera. Ahí sí hay dos procesos y sí hace falta
lanzador.

Por eso el instalador (§4.7) no decide esto por dogma: **genera `play.bat` si y solo
si encuentra una compañera en la release, y no lo genera si no la hay.** Con el diseño
in-process, no la hay, y no se genera. Si Plan B se activa, el instalador ya está
preparado y no hay que rediseñarlo.

**Esto se resuelve en el primer día de Fase 0** (P0-3, §8). Hasta entonces, ninguna
línea del instalador debe dar por hecha una de las dos formas.

---

## 3. Cómo se instala realmente un plugin de RE_Kenshi

Este es **el hecho que define el `.bat`**, y está verificado contra los READMEs de los
ejemplos oficiales (`HelloWorld`, `KillButton`), no deducido.

### 3.1 RE_Kenshi (la base, versión actual **v0.3.5**, 26 ago 2026)

Instalación *loose* (copiar el contenido de `install\` del zip a la **raíz de Kenshi**):

- `RE_Kenshi.dll`
- `KenshiLib.dll`
- `CompressToolsLib.dll`
- la carpeta `RE_Kenshi\` completa (`locale`, `RVAs`, `game_speed_tutorial.png`)

Y **una línea** en `Plugins_x64.cfg`, que su README manda poner **antes** de
`Plugin=RenderSystem_Direct3D11_x64`:

```
Plugin=RE_Kenshi
```

Para volver a vanilla sin desinstalar nada: argumento `--norekenshi`.

> ⚠️ **Verificar en P0-2 (§8):** el README describe el paquete *loose* como basado en
> **1.0.65**, y da el soporte de **1.0.68 «via installer»** (el `.exe` NSIS del zip
> estándar). Esta máquina tiene **1.0.68**. Si el *loose* no arranca aquí, el
> instalador NSIS de RE_Kenshi es obligatorio y eso cambia el §4.4 de «copiamos
> nosotros» a «encadenamos su instalador». Hay que probarlo **antes** de escribir
> una línea del `.bat`.

### 3.2 Nuestro plugin: es un mod de Kenshi normal y corriente

Un plugin de KenshiLib **no** vive en una carpeta especial. Se instala como cualquier
mod del juego:

```
[Kenshi]\mods\WalkingThroughTheBlack\
    WalkingThroughTheBlack.mod        ← cabecera FCS vacía; hace que aparezca en la pestaña Mods
    RE_Kenshi.json            ← manifiesto de RE_Kenshi: qué DLL cargar
    WalkingThroughTheBlack.dll        ← nuestro código
```

`RE_Kenshi.json` es exactamente esto (el del ejemplo *Hello World*):

```json
{
	"Plugins" : [ "HelloWorld.dll" ]
}
```

El `.mod` de un mod **solo de código** es un binario de **46 bytes**: la cabecera FCS
de un mod sin datos. Se genera una vez con el FCS (o se calca la del ejemplo) y se
versiona en el repo tal cual; no cambia nunca.

Que la superficie de instalación sea «una carpeta bajo `mods\`» tiene tres
consecuencias buenas y una mala:

- ✅ Una actualización de Steam **no** borra `mods\`.
- ✅ Desinstalar es borrar una carpeta.
- ✅ El propio juego ofrece activarlo/desactivarlo, sin desinstalar.
- ❌ Pero **activarlo pasa por el launcher**, que es la pantalla que peor pinta tiene
   para un lector. De ahí §4.5.

### 3.3 `data\mods.cfg`: la lista de mods activos

Texto plano, **un `Nombre.mod` por línea**, y el orden del archivo **es** el orden de
carga. Es editable con el bloc de notas y el launcher refleja lo que diga. Ahora mismo
está vacío (0 bytes).

Nuestro mod es solo código y no aporta datos FCS, así que el orden le da igual:
**se añade al final**.

> Advertencia documentada por la comunidad: el launcher **reescribe** `mods.cfg` al
> guardar la configuración, y descarta líneas en blanco o mods inexistentes. Nuestra
> línea sobrevive porque apunta a un `.mod` que existe; pero si el jugador desactiva
> el mod desde el launcher, el instalador **no** debe volver a activarlo a sus espaldas
> en una reinstalación silenciosa. Reinstalar es una acción explícita: ahí sí.

---

## 4. Contrato de instalación — qué hace exactamente `install.bat`

Objetivo: **un doble clic, cero decisiones, cero ratón dentro del juego, y reversible
al 100 %.** El patrón es el de `install.bat` de The Unseen Banner (`.bat` mínimo que
se auto-eleva y delega en PowerShell), porque ya está probado con jugadores reales.

### 4.1 Forma: `.bat` fino + PowerShell

`install.bat` no contiene lógica. Se auto-eleva (Kenshi vive en `Program Files`, así
que **hace falta administrador** para escribir en `mods\` y en `Plugins_x64.cfg`) y
llama a `installer\install.ps1`:

```bat
@echo off
setlocal
title Walking Through the Black - Installer

rem --- Re-launch as administrator if we are not elevated. ---
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Requesting administrator permission...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0installer\install.ps1"

echo.
echo Press any key to close this window . . .
pause >nul
```

PowerShell **5.1** (el que trae Windows), sin `pwsh`: el jugador no instala nada.
Toda la lógica vive en `installer\_lib.ps1` + `_rekenshi_ini.ps1` + `install.ps1` + `uninstall.ps1`,
igual que en Battle Brothers.

### 4.2 Localizar el juego

Idéntico al de Battle Brothers, cambiando tres constantes:

```powershell
$Script:SteamAppId  = '233860'
$Script:GameDirName = 'Kenshi'
$Script:GameExeRel  = 'kenshi_x64.exe'
```

Orden de búsqueda: `HKCU:\Software\Valve\Steam` → `SteamPath`, luego
`HKLM:\SOFTWARE\WOW6432Node\Valve\Steam` → `InstallPath`, luego todas las bibliotecas
de `steamapps\libraryfolders.vdf` (para el segundo disco), y por último los valores
por defecto. Se valida que exista `kenshi_x64.exe`. Si todo falla, se pide la ruta a
mano, tres intentos, y si no **no se toca nada**.

### 4.3 Comprobaciones previas (antes de escribir nada)

Todo lo que pueda abortar la instalación se comprueba **con la carpeta del juego
todavía intacta**:

1. La release trae todas sus piezas (nuestro `.dll`, `.mod`, `RE_Kenshi.json`).
2. Existe el juego y existen `data\` y `mods\`.
3. **La versión del juego**. Si RE_Kenshi solo cubre 1.0.65/1.0.68, instalar sobre otra
   es un cuelgue al arrancar. Aviso claro, y salida.
4. Si hubiera compañera (Plan B), que su versión **coincida** con la del mod. Fue una
   lección cara en Battle Brothers: mezclar mitades de releases distintas deja la mitad
   vieja al mando de lo que se oye, sin ningún error visible.

### 4.4 RE_Kenshi: lo instalamos nosotros

Pedirle a un jugador ciego que se descargue un GPLv3 de GitHub, elija entre dos zips,
lo extraiga y edite un `.cfg` a mano es exactamente el tipo de fricción que este mod
existe para eliminar. **RE_Kenshi va dentro de la release**, con el mismo cuidado con
el que The Unseen Banner empaqueta Modern Hooks y MSU:

- Si **no hay** RE_Kenshi instalado → lo instalamos y lo anotamos en el manifiesto
  como *nuestro*.
- Si hay **la misma versión** → no se toca.
- Si hay una versión **distinta** → **se respeta la del jugador** y se avisa. Puede
  tener otros plugins que dependan de ella; pisársela los rompe todos. Se le dice qué
  versión esperábamos y cómo forzar la actualización si el mod no carga.
- En ningún caso el desinstalador quita un RE_Kenshi que no pusimos nosotros.

> **Resuelto el 1 sep 2026, y no como esperábamos.** El `Readme.txt` de la v0.3.5 lo
> dice literalmente: «RE_Kenshi is based on Kenshi 1.0.65. **If installing to 1.0.68, a
> downgraded version of Kenshi will automatically be created during RE_Kenshi's
> installation**». Genera un ejecutable 1.0.65 mediante diff binario (entre sus
> licencias viene `courgette64`, la herramienta de diff binario de Chrome).
>
> **Y es aditivo, no destructivo** — verificado tras instalarlo el 1 sep 2026:
>
> | Archivo | Versión | Tamaño |
> |---|---|---|
> | `kenshi_x64.exe` (raíz) | **1.0.68**, intacto | 36.718.592 |
> | `RE_Kenshi\Kenshi_x64.exe` (nuevo) | **1.0.65** | 36.713.984 |
>
> El binario original **no se toca**: el downgrade vive aparte, junto a
> `RE_Kenshi\RVAs\Steam_1.0.65.br`, que son los offsets para esa build exacta. Eso hace
> la instalación mucho más reversible de lo que parecía, y explica por qué
> `--norekenshi` basta para volver a vanilla.
>
> Consecuencia que sí se mantiene: **copiar los archivos nosotros no es una opción en
> 1.0.68**, porque el paquete *loose* no trae ese ejecutable generado. El §4.4 pasa de
> «los instalamos nosotros» a **«encadenamos su instalador NSIS»**, con todo lo que eso
> arrastra:
>
> - ✅ **`/S` funciona: instala en silencio y sale con código 0.** Se encadena así:
>   `RE_Kenshi_v0.3.5.exe /S /D=<carpeta>`. Detalle que cuesta una tarde si se olvida:
>   NSIS exige que `/D=` vaya **el último y sin comillas**, y PowerShell entrecomilla
>   solo cualquier argumento con espacios — que es lo que tiene
>   `C:\Program Files (x86)\...`. Por eso se pasa como **una sola cadena**, no como
>   array.
> - ⚠️ **Pero `/D=` no manda: el destino lo decide él.** Observado el 1 sep 2026 al
>   apuntarlo a una carpeta de pruebas que no era un Kenshi de verdad: en vez de
>   instalar allí o fallar, hizo su propia detección y **reinstaló sobre la copia real
>   de Steam**, en silencio y con código 0. No es catastrófico —con una sola copia del
>   juego, su detección y la nuestra dan la misma carpeta— pero significa que el destino
>   **no está garantizado**, y que con dos copias instaladas puede acertar la que no es.
>   De ahí la comprobación posterior del instalador: si `RE_Kenshi.dll` no aparece en la
>   carpeta que el jugador eligió, se aborta y se le dice que lo ejecute a mano.
> - El asistente es legible con NVDA (riesgo nº 1c), así que la vía manual sigue siendo
>   viable, y es exactamente el plan B que el mensaje de error propone.
> - El instalador **no está firmado digitalmente** (verificado). Es normal en un
>   proyecto de aficionado, pero hay que decirlo en el README del mod: el jugador verá
>   el aviso de SmartScreen.
> - Nuestro desinstalador **nunca** debe intentar deshacer el downgrade a mano. Para
>   quitar RE_Kenshi se ejecuta su propio instalador en modo *uninstall*, que es lo que
>   su `Readme.txt` indica.
>
> Lo bueno: `Compatibility` lista explícitamente **1.0.68 Steam**, así que la versión
> de esta máquina está soportada, y `--norekenshi` permite volver a vanilla sin
> desinstalar nada.

### 4.5 Las tres ediciones de configuración

Son los únicos tres archivos del juego que se modifican. Los tres son texto, los tres
se respaldan, las tres ediciones son idempotentes, y de las tres se registra **quién**
las hizo.

**a) `Plugins_x64.cfg`** (solo si instalamos RE_Kenshi nosotros)

- Copia de seguridad a `Plugins_x64.cfg.wttb.bak` **antes** del primer cambio,
  si no existe ya.
- Si ya hay una línea `Plugin=RE_Kenshi` (comentarios y espacios aparte) → **no se
  toca nada**. Reinstalar dos veces no duplica la línea.
- Si no la hay → se inserta **inmediatamente antes** de
  `Plugin=RenderSystem_Direct3D11_x64`, como manda el README de RE_Kenshi.
- Se preserva el resto del archivo byte a byte: sin reordenar, sin reformatear, sin
  cambiar los finales de línea.
- Se anota en el manifiesto `plugins_cfg_line_added=1` solo si la añadimos nosotros.

**b) `data\mods.cfg`** (siempre)

- Copia de seguridad a `mods.cfg.wttb.bak` la primera vez.
- Si ya contiene `WalkingThroughTheBlack.mod` → nada.
- Si no → se **añade al final** (ver §3.3: el orden nos da igual, y el final es el
  sitio menos intrusivo).
- Se preservan las líneas existentes en su orden: es la lista de mods del jugador y
  el orden es semántico.

Este segundo punto es la parte con más valor de accesibilidad de todo el instalador:
**el jugador nunca tiene que entrar en la pestaña Mods del launcher.** Al terminar
`install.bat`, el mod ya está activo. Lanza Kenshi desde Steam y oye.

**c) `RE_Kenshi.ini`** (añadido el 3 sep 2026)

RE_Kenshi abre su ventana de ajustes encima del juego en cada arranque, y esa ventana
**solo se cierra con el ratón**: ninguna tecla la cierra y ninguna tecla llega a lo que
hay dentro. Para un vidente es un clic; para el jugador para el que existe este mod es
un panel que no se va nunca. Por eso es accesibilidad y no comodidad, y por eso vale
una tercera escritura fuera de `mods\`.

RE_Kenshi tiene su propio interruptor —*Open RE_Kenshi settings on startup*, que añadió
en su 0.2.6—, así que la ventana se apaga por su ajuste documentado y no rodeándolo.

- El archivo es **JSON pese a la extensión**. Se reescribe **solo** el valor de
  `OpenSettingOnStart`; todo lo demás queda byte a byte donde estaba. Medido: en el
  `.ini` real cambia exactamente una línea.
- Copia de seguridad a `RE_Kenshi.ini.wttb.bak` antes del primer cambio.
- Si ya está en `false` → nada. Si la clave no está → se avisa y no se toca.
- **Si el archivo no existe** —el caso normal justo después de instalar RE_Kenshi, que
  lo escribe en su primer arranque— se crea uno de una sola clave. RE_Kenshi rellena el
  resto con sus valores por omisión y los guarda: su log hace `Loading settings file`
  y `Saving settings` seguidos en cada arranque.
- Se anota `rekenshi_popup_disabled=1` solo si lo apagamos nosotros.

Y una trampa de la que se sale escarmentado: RE_Kenshi **reescribe el `.ini` al
arrancar**, así que la edición se hace con el juego cerrado. En caliente se la come.

`CheckUpdates` se deja como está a propósito. Apagarlo quitaría el otro diálogo que
RE_Kenshi puede dibujar, pero también dejaría al jugador sin aviso de versiones nuevas
de la pieza de la que depende todo el mod.

### 4.6 Manifiesto: la desinstalación es exacta, no aproximada

En `%LOCALAPPDATA%\WalkingThroughTheBlack\install-manifest.txt`, **fuera** de la carpeta del
juego y **fuera** de la descarga (que el jugador puede mover o borrar). Registra:

```
game=C:\Program Files (x86)\Steam\steamapps\common\Kenshi
version=<versión del mod>
dir=mods\WalkingThroughTheBlack
rekenshi=installed-by-us | preexisting
plugins_cfg_line_added=1 | 0
mods_cfg_line_added=1 | 0
rekenshi_popup_disabled=1 | 0
```

Regla, heredada de Battle Brothers: **el desinstalador quita exactamente lo que el
manifiesto dice que pusimos, y nada más.** Sin manifiesto (Windows reinstalado,
instalación manual) el fallback es conservador: borra solo `mods\WalkingThroughTheBlack\` y
nuestra línea de `mods.cfg`, y deja RE_Kenshi y `Plugins_x64.cfg` intactos avisando
de ello.

### 4.7 `play.bat`: condicional, y hoy **no se genera**

El instalador aplica esta regla y la dice en voz alta al terminar:

- **Sin compañera en la release** (diseño in-process, el caso actual) → **no se escribe
  `play.bat`**, y el mensaje final es literalmente *«enciende tu lector de pantalla y
  lanza Kenshi desde Steam como siempre»*.
- **Con compañera** (Plan B) → se escribe un `play-walking-black.bat` junto al
  instalador, con la ruta ya resuelta, que arranca la compañera y luego el juego por
  `steam://rungameid/233860` (la URL de Steam, no el `.exe`, para que el juego arranque
  igual que desde la biblioteca: Steam en marcha, overlay, guardado en la nube).

Que la decisión sea *«¿hay compañera?»* y no *«¿es Kenshi o es Battle Brothers?»*
significa que el resultado de P0-3 no obliga a reescribir el instalador.

### 4.8 Salida legible

El instalador se ejecuta en una consola que el jugador está leyendo con NVDA:
prefijos `[OK]` / `[WARNING]` / `[ERROR]`, una idea por línea, sin barras de progreso
ni arte ASCII, y un mensaje final que diga **qué hacer ahora** en una frase. Si algo
falla, decir explícitamente que **la carpeta del juego quedó como estaba**.

---

## 5. `uninstall.bat`

Simétrico, misma estructura (`.bat` que eleva + `installer\uninstall.ps1`), y guiado
por el manifiesto:

0. Guarda una copia del `.cfg` del jugador en `%LOCALAPPDATA%\WalkingThroughTheBlack\`
   antes de borrar nada. Es lo único de esa carpeta que no se puede recuperar, y quien
   afinó sus tiempos de oído no debería tener que volver a hacerlo por reinstalar.
1. Borra `mods\WalkingThroughTheBlack\` entera.
2. Quita nuestra línea de `data\mods.cfg` — solo la nuestra.
3. Si `plugins_cfg_line_added=1`, quita `Plugin=RE_Kenshi` de `Plugins_x64.cfg`.
4. Si `rekenshi_popup_disabled=1`, devuelve `OpenSettingOnStart` a `true`. El
   `RE_Kenshi.ini` que quizá creamos se borra **solo** si RE_Kenshi nunca llegó a
   escribir en él: en cuanto tiene ajustes de verdad, ese archivo es del jugador.
5. Si `rekenshi=installed-by-us`, **pregunta** y, si el jugador dice que sí, ejecuta el
   **instalador de RE_Kenshi en su modo *uninstall*** — nunca borra sus archivos a mano.
6. Borra el manifiesto.
7. Cierra con lo único que el jugador quiere oír: **los guardados no se han tocado.**

> **Corregido el 1 sep 2026.** Este apartado decía «borra las tres DLL y la carpeta
> `RE_Kenshi\`», y contradecía al §4.4, escrito después: RE_Kenshi genera un ejecutable
> 1.0.65 por *diff binario*, y desmontar eso archivo a archivo dentro de la carpeta de
> juego de alguien es justo lo que no se improvisa. Su `Readme.txt` da el procedimiento
> bueno —ejecutar su instalador y elegir *Uninstall*— y es el que se usa. También cae el
> paso del `play.bat` generado: el §4.7 ya decidió que no se genera ninguno.

Y una pregunta que el §4.4 no se hacía: **quitar RE_Kenshi no es obvio aunque lo
pusiéramos nosotros.** El jugador puede haber instalado entretanto otros mods que
dependan de él, y dejarlo no rompe nada. Por eso se pregunta en vez de decidir, con
`-RemoveREKenshi` / `-KeepREKenshi` para quien no quiera que le pregunten.

Los `.bak` se dejan donde están. Ocupan nada y son la red de seguridad si algo salió
mal.

---

## 6. Desarrollo: `dev_install.bat`

En Battle Brothers se trabaja contra una **copia local** del juego dentro del repo,
porque allí hacía falta un launcher modificado y una DLL de desarrollo de Coherent.
**Aquí no hace falta**, y copiar 11,47 GB para nada sería absurdo:

- El mod entero cabe en `mods\WalkingThroughTheBlack\`, que ninguna actualización de Steam toca.
- Las dos ediciones de config son de una línea y reversibles.
- No hay ejecutable que sustituir.

Así que se trabaja **directamente contra la copia de Steam**, con la regla de siempre
intacta:

> **La carpeta del juego no se toca a mano NUNCA.** El único camino hacia ella son
> `dev_install.bat` y `dev_uninstall.bat`.

`dev_install.bat` compila (o toma el `.dll` ya compilado de `x64\Release\`), arma
`mods\WalkingThroughTheBlack\` con el `.dll`, el `.mod` y el `RE_Kenshi.json`, y aplica las
dos ediciones de config con la misma lógica idempotente que el instalador de release.
Iterar = recompilar, `dev_install.bat`, arrancar el juego.

Lo que **sí** conviene copiar al repo, a una carpeta `reference\` **gitignorada** (es
material con copyright, igual que `decompiled/` en Battle Brothers):

- `data\gui\layout\*.layout` — 52 archivos, 305 KB. Es el inventario completo de
  pantallas y widgets nombrados, y se analiza sin abrir el juego. Es el equivalente
  aquí de tener el DOM delante.
- `data\gamedata.base` — 4,5 MB. La base de datos del FCS, materia prima del
  *gazetteer* de la Fase 3.

---

## 7. Estructura del repo

El repo está bajo git desde P0-0, y desde P0-5 el árbol de abajo existe entero.
`deps\` y `releases\` están gitignorados: el primero se rehace clonando (ver abajo), el
segundo lo genera `build-release.bat`.

**`deps\` — las herramientas de la Fase 1**, dentro del proyecto y fuera de git porque
son 500 MB de material de terceros que se reconstruye en un minuto:

```bash
git clone https://github.com/BFrizzleFoShizzle/KenshiLib_Examples.git      deps/KenshiLib_Examples
git clone https://github.com/BFrizzleFoShizzle/KenshiLib_Examples_deps.git deps/KenshiLib_Examples_deps
cd deps/KenshiLib_Examples_deps && tar -xf boost_1_60_0/boost.zip --directory boost_1_60_0/
```

Boost viaja **comprimido** dentro del repo de dependencias (`boost_1_60_0/boost.zip`,
40 MB por LFS) y hay que extraerlo; el `Setup.bat` de ese repo hace eso y además
**escribe cuatro variables de entorno de usuario** con `setx` (`KENSHILIB_DIR`,
`KENSHILIB_DEPS_DIR`, `BOOST_INCLUDE_PATH`, `BOOST_ROOT`), se auto-eleva y espera una
tecla. Aquí **no se ejecuta**: ensuciar el entorno de la máquina para compilar un
proyecto es justo lo que un repo autocontenido evita. Las mismas variables se pasan a
MSBuild como propiedades cuando se compilan los ejemplos:

```bash
msbuild deps/KenshiLib_Examples/KillButton/KillButton.vcxproj /p:Configuration=Release /p:Platform=x64 \
  /p:KENSHILIB_DIR=<deps>/KenshiLib /p:KENSHILIB_DEPS_DIR=<deps> \
  /p:BOOST_INCLUDE_PATH=<deps>/boost_1_60_0 /p:BOOST_ROOT=<deps>/boost_1_60_0 \
  /p:TrackFileAccess=false
```

Nuestro `.vcxproj` no necesita nada de eso: resuelve sus rutas solo (§1.2).

```
Kenshi accessible/
├── install.bat / uninstall.bat         # entrada del jugador (§4, §5)
├── dev_install.bat / dev_uninstall.bat # entrada del desarrollador (§6)
├── build-release.bat                   # arma releases\<nombre>-<versión>\ + .zip
├── src/                                # el plugin C++ (toolset v100, x64, Release)
│   ├── WalkingThroughTheBlack/     # sin el juego: Plugin, Speech, Text, L10n, Config,
│   │                               #   KeyValues, Log, Paths, Version
│   │                               # con el juego: Game.h, Hooks, Widgets, Cursor,
│   │                               #   Keys, Hud, Sonar
│   └── compat/vc10/                # el ammintrin.h que le falta a VC10 (§1.2)
├── tools/                              # dev-install/uninstall, map-layouts, _kenshi.ps1
├── mod/                                # lo que se copia a mods\WalkingThroughTheBlack\
│   ├── WalkingThroughTheBlack.mod      # 46 bytes, cabecera FCS vacía
│   ├── WalkingThroughTheBlack.cfg      # ajustes del jugador (P0-4)
│   ├── lang/es.lang                    # traducción de ejemplo (P0-4)
│   └── RE_Kenshi.json
├── plugin/                             # binarios de terceros, versionados
│   ├── Tolk.dll, nvdaControllerClient64.dll   (x64, ya están)
│   └── RE_Kenshi_v0.3.5/               # RE_Kenshi fijado (§4.4)
├── deps/                               # KenshiLib_Examples + _deps — GITIGNORADO
├── installer/                          # _lib.ps1, _rekenshi_ini.ps1, install.ps1, uninstall.ps1
├── packaging/                          # build-release.ps1
├── reference/                          # layouts + gamedata.base — GITIGNORADO
├── docs/                               # este documento y los que vengan
└── releases/                           # salida de build-release — GITIGNORADO
```

En la raíz viajan además `CLAUDE.md` y `AGENTS.md`, el mismo texto de orientación para
dos asistentes distintos: se editan **a la vez**, y solo difieren en tres líneas.

`docs\` en Battle Brothers está gitignorada (documentación interna). Aquí **se
publica**: no aparece en `.gitignore` y sus dos archivos viajan en el repo desde el
primer commit. Este documento sirve a cualquiera que quiera reproducir el montaje, que
es justo lo que faltaba cuando se montó este.

---

## 8. Fase 0, en orden

La regla es la de siempre: **nada está hecho hasta oírlo con NVDA dentro del juego.**
Compilar sin errores no es verificar.

**P0-0 · `git init`. ✅ HECHO.** Primer commit con lo que ya había.

**P0-1 · Auditar el juego virgen. ✅ HECHO (1 sep 2026).** El launcher es legible con
NVDA, con sus tres pestañas, y el instalador de RE_Kenshi también. Eso retira el riesgo
nº 3 y rebaja el valor de escribir `mods.cfg`: sigue siendo comodidad, ya no necesidad.
El plan era: antes de instalar nada, arrancar Kenshi con NVDA
en marcha y anotar, sin piedad: ¿lee algo el **launcher**? ¿y su pestaña *Mods*?
¿y el menú principal? Esto (a) confirma que el juego funciona en esta máquina, (b)
crea `%LOCALAPPDATA%\kenshi` y `settings.cfg` para saber qué genera, y (c) fija la
**línea base** contra la que se mide todo lo demás. Sin este paso no se sabe qué está
roto de fábrica y qué lo rompimos nosotros.

**P0-2 · RE_Kenshi en 1.0.68. ✅ HECHO (1 sep 2026).** v0.3.5 instalada con su propio
NSIS; el paquete *loose* quedó descartado y el §4.4 reescrito en consecuencia. El plan
era: instalar **a mano** RE_Kenshi v0.3.5 y comprobar que
el juego arranca y que su versión aparece en el menú principal. Probar **primero** el
paquete *loose* (es el que permite que nuestro instalador copie archivos); si no
arranca en 1.0.68, probar el `.exe` NSIS y **replantear el §4.4**. Este es el punto
donde el proyecto se valida o se complica; nada del instalador se escribe antes de
tener la respuesta.

**P0-3 · El primer mod: decir nombre y versión. ✅ HECHO (1 sep 2026).** Se oye, y
—verificado después, al desinstalar— **sin el mod no se oye nada**, que es la otra mitad
de la prueba. Con ello caen la app compañera y el `play.bat`, y el §2.1 queda
confirmado. **P0-3b cerrado el 2 sep 2026** (§8b): el saludo lo dispara el hook del
constructor de `TitleScreen`, y va en la misma frase que el anuncio de la pantalla para
que no compitan; el hilo con `announce_delay_ms` queda de respaldo por si el hook no se
instala.

El entregable era una sola frase —
*«Walking Through the Black, version 0.1.0»*— dicha por NVDA al arrancar Kenshi. Parece
poco y es el hito que más cosas cierra de golpe: prueba la cadena entera de §2
(Ogre → RE_Kenshi → KenshiLib → nuestro DLL → Tolk → lector) de punta a punta, y con
ella confirma el §2.1 y deja `play.bat` definitivamente fuera. Si no se oye, se activa
Plan B (named pipe + compañera) y `play.bat` vuelve, ya previsto en §4.7. El detalle
paso a paso está en [`primer-mod.md`](primer-mod.md).

Sobre el toolchain, una corrección importante a la ficha de viabilidad, que lo
señalaba como el riesgo nº 1: **no hay que compilar ni RE_Kenshi ni KenshiLib.**
Existen versiones precompiladas, y el repo
[`KenshiLib_Examples_deps`](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples_deps)
trae «all required KenshiLib includes + precompiled libs for KenshiLib/Ogre/Boost/Etc».
Eso elimina de un plumazo compilar Boost 1.60 y el DirectX SDK de junio de 2010.
Lo que **sí** es innegociable: el plugin **debe** compilarse con el compilador de
**Visual C++ 2010 x64** (toolset `v100`), aunque se conduzca desde un Visual Studio
moderno como IDE y **en Release** (Debug está roto, lo dicen los ejemplos).

En esta máquina eso se traduce en **una sola instalación pendiente** (§1.1): VS 2026
con C++ ya está, falta `v100`. La vía que la guía de
[`weisspure/re_kenshi-working-solution`](https://github.com/weisspure/re_kenshi-working-solution)
da por probada es instalar del ISO de **Visual Studio 2010** únicamente
`Visual C++ → X64 Compilers and Tools`, y luego abrir la solución en el VS moderno
eligiendo `v100` en *Platform Toolset*. Incógnita real: **VS 2026 (v18) puede haber
dejado de ofrecer `v100`** en el desplegable — sus toolsets son v150-v180. Si es así,
el plan de rescate es compilar por línea de órdenes con MSBuild apuntando al toolset
de 2010, o instalar un VS más antiguo como IDE de compilación. Se sabrá en cuanto
`v100` aparezca (o no) en el desplegable.

Y una trampa concreta que la misma guía documenta: **Git LFS es obligatorio.**
`KenshiLib.lib` viaja por LFS; sin `git lfs pull` lo que queda en disco es un puntero
de texto de 0 KB y el enlazador falla con un error de «librería corrupta» que no dice
nada de LFS. Aquí Git LFS 3.7.1 ya está instalado (§1.1).

**P0-4 · La capa de voz. ✅ HECHO (1 sep 2026), verificado de oído.** El anuncio se
oye pasando ya por los dos canales, la cola y `L10n`. Portado antes del primer hook,
que era la condición: después ya no se porta, se parchea. Cinco piezas, y ninguna es
opcional:

| Pieza | Dónde | Qué resuelve |
|---|---|---|
| Dos canales | `Speech::Interrupt` / `Speech::Queued` | Foco y navegación se pisan; los eventos del juego hacen cola. Tratarlo todo igual fue el peor bug de F&H1 |
| Cola FIFO propia, en un hilo | `Speech.cpp` | `Say()` no bloquea nunca: los hooks corren en los hilos de Kenshi y no pueden esperar a un lector de pantalla |
| De-duplicación | ventana `dedupe_ms`, 150 ms | Dos hooks describiendo el mismo evento en el mismo frame es el caso normal |
| `clean()` central | `Text::Clean` | Quita el marcado de color de MyGUI (`#RRGGBB`, `##`) y normaliza espacios. En un solo sitio, jamás en el hook |
| `L10n` | `L10n::T` / `Format` | Ningún string hablado vive ya en un hook. Inglés por defecto, `lang\<code>.lang` para traducir |

Y con ellas, `Config`: `WalkingThroughTheBlack.cfg` junto al DLL, texto plano, con
`announce_delay_ms`, `dedupe_ms`, `speech_queue_max` y `language`. El retardo del
anuncio era el primer número afinable del proyecto y ya no está escrito en el código.

Lo que **no** se ha comprobado de oído todavía, para que nadie lo dé por hecho: la ruta
de traducción (`language = es` y oír «versión») está probada en banco de pruebas, no en
el juego.

Tres decisiones que conviene no re-descubrir:

1. **Tolk se carga y se llama desde un único hilo, el de la voz.** `Tolk_Load` puede
   crear una voz SAPI por COM, y un objeto COM creado en un hilo y usado desde otro es
   un problema de *marshalling* esperando el peor momento posible.
2. **`Say()` ya no devuelve lo que dijo Tolk**, porque no puede: encola y vuelve. Lo
   que devuelve es si la frase fue aceptada. El valor de Tolk se sigue registrando
   **siempre**, con su etiqueta, desde el hilo de voz — la regla no cambia, cambia
   quién la cumple.
3. **Se cayeron los reintentos del anuncio.** Existían para el caso «Tolk devolvió
   `false`», que nunca ocurrió: el diagnóstico real fue el momento. Con `Say()`
   asíncrona ese bucle era además inalcanzable, porque si `Speech::Init` falla el
   plugin ya ha vuelto.

**P0-5 · El instalador. ✅ HECHO (1 sep 2026), verificado de oído.** El §4 entero, sin
condicionales, más `build-release.bat`. Con esto **la Fase 0 queda cerrada**: hay algo
instalable que habla, que era el primer entregable del proyecto. Lo que hay:

| Archivo | Qué es |
|---|---|
| `install.bat` / `uninstall.bat` | `.bat` finos que elevan y delegan; ninguna lógica |
| `installer\_lib.ps1` | Localizar el juego, versiones, copias de seguridad, las ediciones de config, manifiesto |
| `installer\_rekenshi_ini.ps1` | La tercera edición: `OpenSettingOnStart` en `RE_Kenshi.ini`. Copia única, la usan también las herramientas de `tools\` |
| `installer\install.ps1` | El §4 de punta a punta |
| `installer\uninstall.ps1` | El §5, guiado por el manifiesto |
| `packaging\build-release.ps1` | Arma `releases\WalkingThroughTheBlack-<versión>\` y su `.zip` |
| `README.md` | El del jugador: qué hace hoy, cómo se instala, SmartScreen, dónde está el log |

Cinco decisiones que el plan no tenía y conviene no re-discutir:

1. **La versión se lee del binario.** `Version.h` define tres números, un
   `Version.rc` los estampa en el DLL, y el instalador y el empaquetado los leen de
   ahí. `build-release` compara con `Version.h` y **se niega** si el DLL está viejo:
   una release que anuncia una versión que no corresponde a ningún árbol de fuentes es
   el bug caro de Battle Brothers, y aquí no puede ocurrir.
2. **El `.exe` de RE_Kenshi se verifica por SHA-256 antes de ejecutarlo.** Es software
   de terceros, sin firmar, y lo lanzamos **elevados**: «es el archivo con el que
   probamos» tiene que ser algo que se comprueba, no que se supone.
3. **Se comprueba la versión de Kenshi antes de escribir nada.** 1.0.65 o 1.0.68; con
   cualquier otra se sale y no se toca la carpeta.
4. **El manifiesto se escribe en cuanto se decide lo de RE_Kenshi**, no al final. Si
   algo falla después, el desinstalador todavía sabe que RE_Kenshi es nuestro.
5. **`Plugins_x64.cfg` solo se toca si instalamos RE_Kenshi nosotros.** Si estaba y le
   falta la línea, se avisa con la instrucción exacta y se deja en paz.

Verificado en banco: viaje de ida y vuelta completo contra una carpeta de juego
**falsa** —instalar, reinstalar (idempotente, y sin pisar un `.cfg` editado),
desinstalar— más las rutas de negativa (versión no soportada, hash que no cuadra) y la
cirugía de `Plugins_x64.cfg`. Y verificado de oído por los dos lados: instalado, el mod
dice su versión al arrancar Kenshi; desinstalado, Kenshi arranca en silencio y su
carpeta queda como estaba —`mods\` con solo su `readme.txt`, `mods.cfg` vacío— con
RE_Kenshi y su línea de `Plugins_x64.cfg` intactos, que es justo lo que el manifiesto
manda cuando RE_Kenshi no era nuestro.

Lo único que no se ha ejercitado aquí es la **auto-elevación de los `.bat`**, porque
UAC no se automatiza; son ocho líneas calcadas del instalador de Battle Brothers, que
lleva versiones instalándose así.

Y una lección que costó restaurar una instalación: **no se prueba un instalador de
terceros contra una carpeta de mentira.** RE_Kenshi hizo su propia detección, se
reinstaló sobre la copia real de Steam, y una desinstalación de prueba lanzada sin
`-GameFolder` —sin manifiesto, cayó al modo conservador y buscó el juego— se llevó el
mod del juego bueno. Todo restaurado, y de ahí salen dos cosas que ya están en el
código: la comprobación posterior de dónde acabó RE_Kenshi, y el `-GameFolder` de
ambos scripts.

**P0-6 · Inventario offline de la UI. ✅ HECHO (1 sep 2026).**
`tools\map-layouts.ps1` parsea los 52 `.layout` y escribe `reference\ui-map\`
(gitignorado: es material derivado del juego). Sin ejecutar Kenshi y sin tocar el
binario.

| | |
|---|---|
| Pantallas | 52 — 21 ventanas, 22 plantillas, 9 paneles |
| Widgets | 754 |
| **Con nombre** | **679 (90 %)** — son las direcciones para pedírselos a MyGUI |
| Interactivos | 251 |
| **Anclas de runtime** | **157** |
| Vocabulario de roles | **15 palabras**, cerrado |

Tres cosas que este mapa deja resueltas y que antes eran niebla:

1. **El trabajo tiene fondo.** 52 pantallas con tamaño conocido: `Kenshi_MainPanel`
   (el HUD, 191 widgets, **89 anclas**) es el monstruo; `Kenshi_StatsWindow`, 17.
   Contra el riesgo nº 10 —la fatiga— poder decir «18 de 52» vale más que cualquier
   optimización.
2. **Las 157 anclas dicen dónde mirar en runtime.** Es el resultado menos obvio y el
   más útil. La ficha de personaje declara **cero** de las 23 habilidades, pero nombra
   `AttributesPanel`, `Skills1Panel`…`Skills4Panel` y `StatisticsPanel`: esos son
   exactamente los subárboles que habrá que recorrer.
3. **El orden de lectura sale de los datos.** Los layouts traen `position_real`
   (relativa al padre), así que acumulando por el árbol se calcula la posición absoluta
   y de ahí una primera propuesta de orden arriba-abajo / izquierda-derecha, por
   pantalla. Es el punto de partida del cursor de teclado, que es el trabajo de diseño
   más difícil de la Fase 1. Se afina de oído.

Límites, para que el informe no engañe a nadie: **34 widgets** usan `position` en
píxeles en vez de `position_real` (casi todos en `ColourPanel` y `Fog_Editor`, restos
del editor de niveles), y su orden **no es de fiar** — van marcados `[px?]`. Y el mapa
no ve nada dinámico ni conoce semántica alguna: eso vive en C++.

> **Sobre publicar el mapa:** se queda en `reference\`, fuera de git. Contiene 304
> cadenas literales del juego. Y el mod tampoco debe **enviarlas** nunca: en runtime se
> lee el `Caption` que MyGUI ya ha renderizado, que es la regla de siempre (§9).

Al terminar P0-5 hay algo instalable que habla. Ese es el primer entregable.

---

## 8b. Fase 1 — que las pantallas se lean

**P1-1 · El flujo previo a la partida. ✅ HECHO (2 sep 2026), verificado de oído.**
Del menú principal al botón CONFIRM que arranca una campaña: menú, elección de
comienzo, opciones avanzadas, creación de personaje, los diálogos de importar y
exportar, y los cuadros de mensaje. Lo que hay **después** de CONFIRM no está tocado.

Cuatro piezas, con una responsabilidad cada una, y ninguna sabe de la siguiente:

| Pieza | Qué hace | Qué NO sabe |
|---|---|---|
| `Hooks` | Engancha constructores y registra la raíz MyGUI de cada pantalla con una prioridad | Nada de widgets ni de teclas |
| `Widgets` | Recorre el árbol: rol, etiqueta, valor, estado, orden de lectura, secciones | Qué pantalla es |
| `Cursor` | Dónde está el jugador; se queda el foco de teclado; pulsa | Qué tecla lo pidió |
| `Keys` | Tecla → intención, todo configurable | Qué hay en pantalla |

Es lo que hace que una pantalla nueva cueste **unas líneas en `Hooks`** y nada más.
Contra el riesgo nº 10 —la fatiga— eso vale más que cualquier optimización.

### Lo que costó una sesión cada uno

**El montón, no el ABI.** Enlazar `KenshiLib.lib` y `MyGUIEngine_x64.lib` obliga a
`v100`, eso ya se sabía. Lo que no: obliga también a pasar la CRT de **estática a
dinámica**. La CRT estática de VC++ 2010 crea su propio heap con `HeapCreate`, así que
un `std::string` o un delegado de MyGUI reservado aquí y liberado dentro de
`MyGUIEngine_x64.dll` se libera en el heap equivocado. Eso no falla en la llamada:
falla después, en otro sitio, con la partida sin guardar. `kenshi_x64.exe`,
`MyGUIEngine_x64.dll`, `KenshiLib.dll` y `RE_Kenshi.dll` importan las tres
`msvcr100.dll` y `msvcp100.dll` —comprobado, no supuesto—, así que enlazar igual pone
todos los módulos en el mismo heap y no añade ninguna dependencia que un jugador de
Kenshi no tenga ya.

**Kenshi lee el teclado dos veces.** MyGUI lo recibe por `injectKeyPress`; el juego lo
recibe aparte, de OIS, por su `InputHandler`. El mod solo puede hablar por el primero.
Escape se atiende por el segundo, así que atar «volver» a Escape disparaba las dos
cosas: el mod cerraba las opciones avanzadas y Kenshi cerraba toda la pantalla de nueva
partida detrás, y un paso atrás acababa en el menú principal. Por eso `key_back` es
**retroceso**. Regla general: antes de atar una tecla, mirar si el juego ya la usa por
su cuenta.

**La estructura se mide de la geometría, nunca del contenido.** Una pantalla grande se
lee panel a panel —el editor de personaje es el personaje a la izquierda y treinta
deslizadores a la derecha, y ordenar por filas de píxeles entrelaza las dos columnas—,
pero decidir *qué* panel merece ser sección **contando sus elementos** parecía
equivalente y no lo era: Kenshi reconstruye las estadísticas de raza y los deslizadores
para cada raza, así que un panel tenía nueve cosas con un Greenlander y seis con un
Skeleton, cruzaba el umbral en un sentido y no en el otro, y las secciones se movían
bajo un jugador que acababa de aprendérselas. Ahora un panel es sección si ocupa al
menos el 30 % de la altura de la pantalla (`section_panel_percent`), y una pantalla
solo se divide si tiene dos de esos. El layout no se mueve; el contenido sí.

**MyGUI repite las teclas por su cuenta.** `InputManager` guarda la tecla pulsada y la
vuelve a inyectar desde su propio manejador de frame hasta que llega la suelta. Alt+Tab
no la entrega nunca —la ventana ya está en segundo plano—, así que el mod le leía la
pantalla entera a una habitación vacía. El cursor ignora todo mientras Kenshi no está
delante, y suelta la tecla retenida al salir.

**El mod escribe lo que ve.** Al llegar a una pantalla vuelca al log la lista entera:
tipo de widget, nombre del layout sin el prefijo de dirección, rol, etiqueta, valor y
sección (`log_screens`). Lo que un jugador ciego puede contar es lo que **oye**; lo que
nadie puede contar es el árbol de widgets de detrás, y ahí ha vivido cada uno de estos
fallos. Es la pieza que convierte «se anuncia difficulty y para» en algo legible.

### Lo siguiente, sin orden fijado

- **Texto largo.** Discutido el 2 sep 2026 y **decidido a medias**: ver más abajo.
- **`LOAD GAME` e `IMPORT GAME`.** Estas dos del menú inicial siguen sin
  registrar: al pulsarlas el cursor se queda navegando el menú de debajo, con `EXIT` a
  un Intro de distancia.
  `OPTIONS` se registra desde el 9 sep 2026; ver `opciones-pausa.md`.
- **Después de CONFIRM.** La partida. `Kenshi_MainPanel` son 191 widgets y 89 anclas
  de runtime; es la Fase 2 entera.

Descartado a propósito: saltar al siguiente control **por tipo** (siguiente botón,
siguiente deslizador). Se propuso para las pestañas de aspecto y no compensa.

### El texto largo — el planteamiento, para no rehacerlo

**El problema.** La descripción de raza y la de cada comienzo llegan como **una sola
frase hablada** de unos veinte segundos. Se puede cortar con cualquier tecla, porque el
cursor habla por el canal *interrupt*. Lo que no se puede es **ojearla ni releer un
trozo**: si se escapa la mitad, la única salida es oírla entera otra vez.

Y no es un detalle de esa pantalla. Es la misma pieza que hará falta para los
**diálogos** (§8c, P2-5), los créditos, las descripciones de objeto y los tutoriales.
Lo que se decida aquí es lo que leerá las conversaciones, que es el caso de verdad.

**Las tres formas que se plantearon:**

1. **Entrar en el texto y recorrerlo por frases.** Intro sobre un texto largo lo «abre»;
   dentro, arriba y abajo se mueven frase a frase y retroceso sale. **No inventa
   teclas**: reutiliza el modelo que ya existe para los cuadros de edición, donde se
   activa para escribir y se sale con Intro o tabulador. Al llegar se sigue diciendo
   entero, que es lo que se quiere la primera vez; lo que se gana es poder volver.
2. **Cortar y ofrecer el resto.** Leer la primera frase y decir «cuatro frases más,
   Intro para leerlas». Más barato, pero la segunda pulsación devuelve la parrafada
   entera: no se gana navegación, solo un aviso.
3. **Partirlo en varios elementos al escanear.** Cada frase pasa a ser un elemento de la
   lista. Funciona con las teclas actuales sin tocar nada, pero ensucia la lista: en una
   pantalla de diez cosas, cinco serían trozos del mismo párrafo, y el «4 de 14» deja de
   significar nada.

**Recomendación: la primera.** Sin decidir por el usuario; queda para la sesión que lo
implemente.

**Los dos detalles que van con ella, decida lo que se decida:**

- **Qué cuenta como «largo».** En caracteres, unos 200, y al `.cfg` como todo lo
  afinable.
- **Cómo se parte.** Cortar por punto seguido de mayúscula va bien para prosa, pero
  Kenshi escribe `c.1,000` y `x64`; hace falta además partir por **saltos de línea** —
  los créditos no tienen frases, tienen líneas— y un recurso final **por número de
  palabras** cuando no hay ni lo uno ni lo otro.

---

## 8c. Fase 2 — la partida, y por qué su orden no es negociable

**Saqueo de personajes caídos (8 sep 2026, apertura y recogida probadas por el jugador).**
Loot desde las órdenes del sonar/cursor solicita `TW_LOOTING` y espera a verificar
la pareja nativa antes de abrir la lista hablada. Incluye equipo y mochila equipada;
izquierda/derecha alternan objetivo e inventario propio de consulta. Intro recoge
una unidad mediante `RClickAutoTrade`, con reglas nativas de robo y espacio.
La confirmación exige pérdida en origen y llegada compatible en destino, también
al dividir/fusionar pilas; lee la sección real y deja el resultado en Alt+D.
Los fallos se anuncian, incluso cuando el robo cierra las ventanas. Se conservan
identidades, prioridad de diálogos, pausa previa y liberación de controles.
`loot_wait_ms` limita la apertura a 3000 ms activos por defecto. Distancia
insuficiente pide Go to y repetir Loot. No se reintentan transferencias.
Release x64 con v100 compilada con /W4 /WX, sin avisos ni errores.
132 comprobaciones temporales del código real con Kenshi simulado, sin fallos.
18 claves de saqueo y sus parámetros comprobados en inglés y español.
El jugador confirma apertura y recogida y autoriza el commit. El log de las
15:58–16:01 confirma la pareja nativa y la transferencia de Wooden Sandals del
Hungry bandit leader a Skins: desaparecen del origen y llegan con la misma identidad
a Boots, equipadas. I y D corroboran ubicación y procedencia robada. Cierre sin
excepciones ni fallos de Tolk registrados. Siguen pendientes Alt+D, pilas, mochila,
inventario lleno, detección de robo, distancia y restauración de pausa en ambos estados.
Diseño, límites y prueba detallada: `docs/saqueo.md`.

**Exploración: facción y actividad al seleccionar (8 sep 2026, probada por el jugador).**
La selección con Ctrl+Re/Av Pág añade la facción y la descripción nativa de la
acción corporal actual. F1/numérico 5 repite los detalles del elemento seleccionado.
Solo `AnnounceItem` llama a `SonarCategories::DescribeCharacterDetails`; las
flechas conservan nombre, relación y un estado como máximo. No hay avisos
automáticos de cambios de actividad. Se omiten datos ausentes, facciones ficticias
y actividad de muertos/inconscientes; no se inventa «inactivo».
La lectura usa `getFaction()->getName()` y
`getBody()->getCurrentAction()->getDescription()`, sin órdenes ni cambios en la
selección del juego. No confunde el objetivo de la IA con la acción corporal.
`Game.h` mantiene Tasker y AITaskSystem en unidades de compilación separadas:
el SDK declara `taskPriority` en ambos. No se modifica el SDK.
Release x64 v100 compilada correctamente. 22 comprobaciones temporales del
helper real con límites del juego simulados cubren objetos no válidos, datos
ausentes, facciones ficticias y actividad de muertos, inconscientes y caídos
conscientes. Otras 8 del formateador real verifican inglés/español: sin fallos.
El jugador probó la ampliación con NVDA y autoriza el commit. El log 14:16–14:35
corrobora facciones Mercenary Guild, Trade Ninjas y Starving Bandits, actividad
Moving, y omisión de actividad del líder bandido inconsciente. No aparecen esos
detalles en el barrido con flechas ni excepciones/fallos de Tolk. Quedan pendientes
mejorar el texto nativo «Stand at node» y revisar cinco avisos de ruta bloqueada
sin indicadores de fallo de Kenshi; el log no demuestra que sean falsos.

Revisión del log 13:47–13:51: sin excepciones ni fallos de Tolk registrados.
Hay una omisión confirmada: «Pick up» sobre Water Jug a las 13:50:17 provoca
alarma y «Sneaky thief!» sin que selección/menú avisen de propiedad o riesgo
de robo. No se deduce del log la facción propietaria ni el resultado de inventario.
Otro punto pendiente: a las 13:51:15 se cancela la ruta por falta de acercamiento
con `pathFailed=no` y `probablyStuck=no`, en torno a un combate. Podría ser un
falso bloqueo al rodear o pelear; falta trayectoria para afirmarlo. Estos dos
hallazgos se documentan y no se corrigen en la ampliación de descripciones.

**Exploración: selección individual y personajes (8 sep 2026, funcionamiento confirmado por el jugador).**
Cada lectura explícita del cursor conserva una lista temporal: primero el objeto
enfocado, después todos los cercanos en el orden anunciado, incluidos objetos
distintos con el mismo nombre. Ctrl+Av Pág avanza y Ctrl+Re Pág retrocede de forma
circular; la primera pulsación escoge el primero o el último, respectivamente.
Intro camina al elegido y Mayús+Intro abre sus órdenes por las mismas funciones
del sonar. El menú pausa temporalmente; retroceso devuelve la selección y la pausa
previa. F1/numérico 5 repite posición y estado actuales; D pide la descripción nativa.

Una flecha, recentrado o cambio de planta descarta la lista y devuelve Intro al
punto de terreno hasta elegir otro elemento. Si se pulsa Ctrl+Re/Av Pág durante
los reintentos del rayo, la petición se aplica a la lista resultante. La lista no
se vuelve a barrer automáticamente: conserva sus identidades hasta la siguiente
lectura del cursor y comprueba la validez al consultar u ordenar. Un desaparecido
se anuncia como no disponible sin sustituirlo. Cambiar de personaje seleccionado
exige una nueva lectura del cursor. Navegar por el sonar le transfiere el foco.
Las escaleras siguen sin acceso validado y conservan el aviso del sonar.

`SonarCategories::DescribeCharacter` comparte el juicio de aliado, neutral y hostil
con el sonar, también para animales. Añade al nombre solo la relación y como máximo
un estado: muerto, inconsciente o caído, en ese orden de prioridad. Se omiten
salud normal y nombre largo de facción al barrer con flechas. Inglés en `L10n`,
español en `es.lang`. Compilación Release x64 con v100 correcta. Comprobaciones
temporales: 104 de teclas/configuración reales y 31 de selección/control con
límites del juego simulados, sin fallos. El jugador confirma que funciona.
El log 13:47–13:51 corrobora ambos sentidos, dos Stool con identidades distintas,
llegada al Weapon Cabinet y retorno/reapertura del menú de Water Jug conservando
la selección. `path=no(advisory)` en la orden al armario no impidió la llegada.
No se dan por probados todos los casos de desaparición, cambio de personaje o pausa.
El jugador autoriza el commit de esta ampliación.

**Recursos en categoría propia (8 sep 2026, funcionamiento confirmado por el jugador).**
Alt+A, Inicio/Fin y Alt+Fin separan los yacimientos de objetos interactuables:
Recursos va inmediatamente después, para un total de doce categorías.
Se conserva la detección por `sonar_resource_names`, la prioridad de asignaciones
explícitas, las exclusiones, el requisito físico y las órdenes existentes.
Alt+Mayús+A incorpora Recursos con su propia casilla y clave persistente
`sonar.category.resources`; las preferencias anteriores conservan su identidad.
La nueva casilla comienza desmarcada, como las demás. Textos en inglés y español.
Release x64 con v100 compilada sin errores ni avisos; las tres claves nuevas y
sus parámetros coinciden en ambos idiomas. Instalada con tools/dev-install.ps1;
DLL y traducción instalada coinciden por SHA-256. El instalador conserva el CFG.
El jugador confirma que funciona y autoriza el commit tras revisar el log.
La sesión de 16:19–16:27 confirma 0 interactuables, 1 recurso y selección de
Small Copper Resource a las 16:25:59; Alt+Fin también lo cuenta como recurso.
Sin excepciones ni fallos de Tolk registrados. Esta sesión no registra apertura
ni cambios en ajustes; no demuestra por sí sola su persistencia o las órdenes.
A las 16:21:34 reaparece el aviso de ruta bloqueada con pathFailed=no y
probablyStuck=no, hallazgo previo ajeno a esta separación que sigue pendiente.
Esta separación sustituye la fusión descrita en las notas históricas siguientes.

**Ajustes de detalle del sonar (8 sep 2026, pendiente de prueba auditiva).**
Alt+Mayús+A abre la nueva lista modal (`key_sonar_settings`); Mayús+A conserva
comportamiento y Alt+A el sonar. La lista recorre las once categorías del sonar
y los asentamientos. Arriba/abajo navegan; Espacio o Intro alternan una casilla;
retroceso cierra y restaura la pausa previa. Las categorías parten desmarcadas.
Alt+Fin usa la selección en la siguiente consulta: las marcadas sustituyen el
recuento de categoría por recuentos de nombres nativos iguales; las demás
conservan su número y categoría. No se inventan plurales de nombres del juego.
Se conserva el orden de categorías y sectores, los asentamientos al final,
los filtros, la deduplicación de puertas, las escaleras y el aviso de barrido parcial.
La selección persiste por claves estables en `sonar-settings.cfg`, junto a la DLL;
se escribe un temporal y se reemplaza el archivo al completar la escritura.
Un fallo de guardado se anuncia como cambio válido solo en esta sesión.
Reabrir el menú, cambiar de partida y reinstalar no reinician las preferencias.
Compilación Release x64 con v100 correcta. Comprobaciones temporales fuera del
repositorio sobre el código real: marcado con Espacio/Intro, guía circular,
recuentos mixtos y nombres repetidos/sin nombre, guardado, lectura en otro
proceso, fallo de escritura anunciado, cierre/reapertura y traducción española.
El mapa real de teclas también se comprobó con los objetos compilados del plugin:
Alt+Mayús+A para ajustes, Mayús+A para comportamiento y Alt+A para sonar.
Instalado mediante tools/dev-install.ps1; DLL y traducción española coinciden
con la compilación y el CFG del jugador conserva su SHA-256.
Esto no verifica el teclado de Kenshi ni sustituye la prueba auditiva.
Pendiente: comprobar con NVDA el marcado/desmarcado, el recuento mixto en Alt+Fin,
los nombres repetidos, navegación y asentamientos, reinicio y restauración de pausa.

**Alt+Fin: recuentos por categoría del sonar (8 sep 2026, pendiente de prueba auditiva).**
Cada sector de pantalla cuenta las once categorías del sonar en su mismo orden,
omitiendo las vacías: por ejemplo, «centre, 1 neutral, 2 buildings and 2 navigation
structures». Los asentamientos descubiertos siguen al final de cada sector.
Personas y animales se clasifican como aliados, neutrales u hostiles según la lista
real del jugador y el juicio de enemistad de Kenshi. Puertas, portones, rampas y
escaleras reconocidas suman en estructuras de navegación. Las hojas pertenecientes
a edificios se consultan también, con su propio radio, piso y visibilidad, y se
deduplican frente a las encontradas directamente por el barrido.
`SonarCategories` comparte orden, reglas configurables, exclusiones y claves de voz
entre ambas interfaces del sonar y Alt+Fin. Comercio y objetos recogibles dicen
primero el número; los recuentos usan comas y una conjunción antes del último grupo.
Se mantienen los seis sectores, radios, filtro de piso/visibilidad, aviso de recuento
parcial y cola de voz. El cursor individual conserva su comportamiento.
Compilación Release x64 con v100 correcta; claves de recuento comprobadas en inglés
y español. La DLL instalada coincide por SHA-256 con la compilada. El log de la
sesión de las 09:37-09:39 del 8 sep registra los nuevos recuentos por categoría;
el anuncio de las 09:39:50 sitúa dos rampas y Stack al fondo a la izquierda,
y un portón y Lone Shack al fondo en el centro. Los asentamientos se cuentan por
su centro proyectado, sin prueba de oclusión, con radio propio de 2 km por defecto.
El usuario solicita el commit el 8 sep 2026. La validación auditiva completa con
NVDA de los casos siguientes continúa pendiente.
Comprobar un sector mixto, singular/plural, aliados/neutrales/hostiles (incluidos
animales), puertas y escaleras sin duplicados, cambios de piso, sectores vacíos y
asentamientos al final. Contrastar las categorías con Alt+A e Inicio/Fin.

**Reestructuración de categorías del sonar (7 sep 2026, pendiente de prueba auditiva).**
Alt+A e Inicio/Fin comparten once categorías: aliados → neutrales → hostiles →
edificios → estructuras de navegación → objetos del entorno → objetos
interactuables → contenedores → comercio → armas fijas → objetos recogibles.
La antigua categoría Otros pasa a navegación: portones y rampas se unen a todas
las hojas de puerta, cualquiera que sea su estado, y a las escaleras reconocidas.
Recursos desaparece del ciclo y sus yacimientos pasan a objetos interactuables;
`sonar_resource_names` sigue vigente para conservar la configuración existente.
Los objetos enumerados por el usuario se asignan por nombre exacto o id FCS,
sin distinguir mayúsculas ni espacios, con listas configurables `sonar_*`.
Se incluyen las grafías medidas Small Shack, Rum Barrels y Mounted Crossbow mkII,
y las variantes indicadas por el usuario. Una identidad solo tiene una categoría,
incluso con `sonar_buildings_interactable_only` apagado; los edificios no asignados
conservan el filtro previo y los marcadores invisibles/carteles quedan excluidos.
Se conservan radio, límites, identidad de objetivos, estados y órdenes existentes.
El explorador mantiene su filtro compartido; esta reorganización es del sonar.
Verificar con NVDA el ciclo completo en ambos sentidos y en ambas interfaces,
una categoría vacía, los objetos reasignados, recursos junto a camas, puertas
abiertas/cerradas en navegación y ausencia de duplicados en edificios. Comprobar
Intro/Mayús+Intro y repetición tras caminar. Compilación Release x64 con v100 correcta.
El usuario autoriza el commit el 8 sep 2026; la instalación y la prueba auditiva siguen pendientes.
Esta distribución sustituye a las categorías descritas en las notas históricas siguientes.

**Corrección de identidad del sonar integrado (7 sep 2026, pendiente de oír).**
La prueba de las 15:11-15:12 mantuvo 88 edificios y 37 personajes, pero rechazó
Mounted Crossbow mkII y Dust Bandit como desaparecidos; varias páginas repetían
el mismo puesto. `FindLiveEntry` usaba el `operator==` virtual sobrecargado de
`hand`, cuyo fallo con copias del mismo identificador ya estaba medido en
`Pack::SameOwner`. Se aplica esa misma solución: conservar el `hand`, comprobar
su validez y comparar los objetos resueltos únicamente durante la llamada,
rechazando siempre una resolución nula. El observador se compara por el personaje
resuelto, como `Trade::SameSession`, en lugar de `hand::operator!=`. Las escaleras
mantienen su identidad geométrica. El log anota el identificador y el puesto elegido,
y detalla una desaparición real. Recompilar no sustituye la nueva prueba con NVDA.

**Categoría Otros del sonar (7 sep 2026, pendiente de prueba auditiva).**
Por petición del usuario, el ciclo pasa a aliados → edificios → otros → objetos →
recursos → hostiles → neutrales, tanto en Alt+A como con Inicio/Fin. Otros es una
lista explícita de tipos elegidos por el usuario: por ahora `isGate()` y
`isAWallRamp()`. No recoge automáticamente todos los edificios descartados.
Estos tipos se excluyen de Edificios incluso al desactivar su filtro de uso, y de
Recursos; las hojas de puerta independientes y las escaleras reconocidas siguen
en Edificios. Se conservan identidad, distancias, radio, límite y órdenes según las
capacidades reales del objetivo, incluido reparar cuando corresponda.
Esta distribución sustituye la ubicación de gates en Edificios descrita abajo;
no cambia el filtro compartido del explorador. Verificar con NVDA las siete
categorías en ambos sentidos, un gate y una rampa en Otros, ausencia de duplicados
en Edificios, repetición tras caminar e Intro/Mayús+Intro en ambos sonares.

**Portones en el sonar (7 sep 2026, pendiente de prueba auditiva).**
El usuario señala una entrada visible que falta en Edificios. El log de las
15:52:49-15:53:00 identifica `Defensive Gate IV` mediante el rayo del explorador,
mientras el sonar solo describe como puertas las de Bar y Residential Small.
El filtro común reconocía `doorStuff()`/`isDoor()` y después exigía física y alguna
capacidad de uso, interior o tienda, sin aceptar explícitamente `isGate()`.
Un `GatewayBuilding` representa el paso de la muralla y puede carecer de hoja
`DoorStuff`; su acceso no depende de que tenga mobiliario utilizable.
Ahora `IsInteractableBuilding` acepta esa identidad antes del filtro genérico y
registra `World: accepted gateway`, identificador, número de hojas y estado físico.
Se conserva su nombre nativo; reconocer el paso no permite inventar un estado
abierto/cerrado ni ofrecer órdenes de hoja cuando no existe una puerta operable.
La consulta común sirve al sonar y a los resúmenes del explorador. Radio, límites
y reglas de piso/proyección siguen aplicándose. Hace falta volver a consultar
Edificios frente al portón y contrastar esa línea del log con la prueba con NVDA.

**7 sep 2026: sonar integrado, implementado y pendiente de prueba auditiva.**
Inicio/Fin recorren la categoría anterior/siguiente sin abrir Alt+A; Re Pág/Av Pág
recorren los objetivos de esa categoría. Ambos ejes son circulares. Cada petición
consulta de nuevo los mismos filtros, radio y límites del sonar; las categorías
vacías también se anuncian y las páginas no incluyen la fila de guía.
La categoría inicial es aliados. Al cambiarla, Av Pág empieza por el primer objetivo
y Re Pág por el último. Se conserva la identidad por `hand`; las escaleras, sin
`hand`, por su centro mundial y nombre. Un cambio de personaje reinicia el objetivo
en la siguiente consulta, conservando la categoría. No hay barridos ni voz automáticos.
Intro ordena hacia el objetivo leído sin cambiar la pausa; Mayús+Intro abre sus
órdenes con pausa temporal, y retroceso devuelve al sonar integrado. D describe y
F1/numérico 5 repite con datos actuales. Las flechas y las teclas Alt del explorador
devuelven el foco a su cursor, por lo que Intro vuelve a ordenar sobre el terreno.
La cámara sigue disponible. Un objetivo desaparecido no se sustituye al ordenar o
repetir. Alt+A conserva su lista independiente y su pausa. Las cuatro teclas nuevas
son configurables (`key_sonar_category_previous/next`, `key_sonar_item_previous/next`)
y se reservan en memoria por el mapa del mundo. Ventanas, diálogo, edición, pérdida
de primer plano y modo editor suspenden estos atajos, como los del explorador.

Para la prueba auditiva: recorrer las siete categorías en ambos sentidos; comprobar
una categoría vacía y una con un solo objetivo; dar la vuelta a una lista; caminar o
girar la cámara y repetir con F1; dar una orden con Intro, usar una flecha y comprobar
que Intro vuelve al terreno; abrir/cerrar órdenes con Mayús+Intro/retroceso tanto en
pausa como en marcha. Comprobar también Alt+A, inventario, conversación y cambio de
personaje. No se ha dado por verificado de oído ni se ha hecho commit.

**7 sep 2026: exploración integrada, implementada y pendiente de prueba auditiva.**
El cursor del mundo está disponible sin Alt+E. Flechas, Alt+Inicio, Alt+Fin, repetición y Z
son peticiones explícitas: caminar, cambiar de personaje o dejar pasar fotogramas
no mueve el cursor ni provoca descripciones. Tab sale del mapa del explorador y
conserva el cambio de escuadra de Kenshi. Alt+Re Pág sube y Alt+Av Pág baja, como el juego.
Los preajustes de cámara usan Alt+Mayús+1/2/3.
Las teclas del mundo se reservan en memoria con un mapa propio, sin tocar
`controls.cfg`. Espacio controla la pausa; Alt+A, Alt+D, C, I y las demás consultas
siguen disponibles. Las listas conservan su pausa temporal y devuelven el mismo
cursor. Intro ordena sin cerrar nada ni cambiar la pausa elegida. El puntero nativo
solo se presta durante el rayo síncrono y se restaura antes de devolver el control.
Menús, diálogos, campos de edición, modo editor y pérdida de primer plano suspenden
las lecturas pendientes. Las teclas de cámara ya no disparan descripciones del
cursor. Por decisión explícita del jugador, una petición del cursor interrumpe
la voz, incluidos los avisos; se conserva el comportamiento de Speech::Interrupt.
Este comportamiento sustituye al modo modal descrito en las notas históricas.

Tras pulsar CONFIRM el problema **cambia de naturaleza**. Toda la Fase 1 fue una sola
cosa —recorrer el árbol de MyGUI— y por eso `Widgets` + `Cursor` sirvieron para todo.
En la partida hay dos mitades distintas:

- **El HUD sí tiene widgets.** `Kenshi_MainPanel`, 191 de ellos con 89 anclas: barras de
  vida por parte del cuerpo, dinero, día y hora, pestaña de escuadra, órdenes, piso,
  velocidad del juego. La maquinaria de la Fase 1 lo lee tal cual.
- **El mundo no tiene ninguno.** El bandido que se acerca, la puerta, el cadáver, el
  edificio: nada de eso es un widget. No hay árbol que recorrer, y el cursor actual no
  sirve — no porque esté mal hecho, sino porque no hay nada sobre lo que ponerlo.

### El orden lo dicta la accesibilidad, no el esfuerzo

Este mod lo dirige y lo verifica un jugador ciego, así que **no se puede alcanzar nada
que el mod no haya hecho alcanzable antes**. Esa restricción ordena la fase entera y
descarta el orden «por valor por esfuerzo», que fue la primera propuesta y era errónea:
proponía el diálogo primero por ser autocontenido y enganchable, ignorando que en Kenshi
una conversación **se abre con clic derecho sobre un personaje**. Sin ratón, el diálogo
no es el primer eslabón sino el último.

La cadena es **percibir → desplazarse → apuntar → interactuar**, y cada paso solo se
puede probar cuando el anterior existe.

### Lo que ya da KenshiLib (verificado en las cabeceras, 2 sep 2026)

Esto es lo que convierte la fase de «imposible» en «trabajo». Nada de esto hay que
inventarlo:

| Para qué | Dónde |
|---|---|
| **Enumerar el entorno, filtrado por tipo** | `GameWorld::getObjectsWithinSphere(out, pos, radio, itemType, max, skip)` |
| Lo mismo, personajes con anillo cercano y lejano | `GameWorld::getCharactersWithinSphere(out, pos, radioLejos, radioCerca, always, maxFar, maxNear, skip)` |
| Lo mismo dentro de una caja orientada («qué tengo delante») | `GameWorld::getObjectsWithinBox(...)` |
| Qué es cada cosa hallada | `RootObjectBase`: `getName()`, `getDataType()` → `itemType`, `getPosition()`, `getMovementDirection()`, `getFaction()`, `getFloor()`, `isUnconcious()`, `getCurrentTownLocation()` |
| **A dónde caminar para alcanzarla** | `RootObjectBase::getPositionForWaypoint(desde)` |
| Amigo o enemigo | `PlayerInterface::isEnemy(Character*)` |
| Elegir a quién mandas, sin ratón | `PlayerInterface::cycleCharacter(int)`, `cycleSquad()`, `selectPlayerCharacter(i, mod, track)` |
| **Dar una orden sobre un objetivo** | `PlayerInterface::addOrderSelectedCharacters(dentroDe, TaskType, objetivo, shift, add, posición)` |
| Ir a una posición | `PlayerInterface::newPlayerTaskSelectedCharacters(TaskType, objetivoH, dentroDe, posClic, add)` |
| **Saber si una acción es posible sobre un objetivo** | `PlayerInterface::getPlayerTaskProbability(TaskType, objetivo, probabilidad&)` |
| La lista de órdenes válidas, ya calculada por el juego | `ContextMenuGUI::show(const lektor<int>& ordersList, nombre, offset)`, con `contextMenuTarget` |
| Llevar la cámara al objetivo | `PlayerInterface::focusCamera(pos)`, `startTrackCharacter(obj)` |
| Congelar el mundo mientras se explora | `GameWorld::userPause(bool)`, `isPaused()`, `setGameSpeed(v, click)` |
| Diálogo: leerlo y **contestarlo** | `DialogueWindow::setNPCText()`, `setResponses()`, `activateResponse(int)` |
| El embudo del daño | `MedicalSystem::HealthPartStatus::applyDamage(const Damages&)` |
| Etiquetas flotantes que el juego ya dibuja sobre objetos cercanos | `ScreenLabel`, `Kenshi_ItemDropLabel.layout` |

`itemType` (`kenshi/Enums.h`) es el vocabulario del sonar: `CHARACTER`, `BUILDING`,
`ITEM`, `WEAPON`, `ARMOUR`, `CONTAINER`, `TOWN`, `LOCATION`, `ROAD`… El sonar no
adivina categorías: las pide.

### Una consecuencia de diseño, antes de escribir código

El cursor de la Fase 1 **se queda el foco de teclado de MyGUI mientras la pantalla está
visible**. En un menú es correcto; dentro de la partida es intolerable, porque el
jugador necesita el teclado para la cámara, las velocidades y los atajos del propio
Kenshi. Dentro del juego el modelo tiene que ser otro:

- El HUD **no se navega, se consulta**: teclas que responden «salud», «dinero y hora»,
  «quién está seleccionado», sin robar el foco a nadie.
- El cursor de widgets se enciende **solo** con una ventana abierta —inventario, mapa,
  diálogo— y se apaga al cerrarla.
- El mundo lleva un cursor **propio**, que no es de widgets sino de objetos.

### El orden

**P2-1 · Saber cómo estás — HECHO y verificado de oído (2 sep 2026).** Salud por
miembro, hambre, estado, nombre, dinero y hora, bajo demanda. Son widgets del HUD y no
dependen de nada. Es lo que te avisa de que te estás desangrando, y es lo único que se
puede hacer el primer día sin nada más. También quedaron accesibles pausa y las tres
velocidades, porque controlan si el mundo sigue corriendo mientras se consulta.

La implementación engancha el constructor y `update` de `MainBarGUI`. No toma el foco
de MyGUI: lee OIS por flanco de pulsación únicamente cuando la barra principal está
visible, Kenshi está en primer plano y no hay un modal ni un campo de edición activo.
Las teclas, todas configurables, son:

- **S:** nombre y estado visible del personaje seleccionado.
- **H:** hambre, sangre y salud por miembro desde `MedicalPanel`.
- **Mayús+T:** día, hora y dinero tal como aparecen en la barra.
- **Espacio:** deja actuar a Kenshi y anuncia un frame después el valor real de
  `GameWorld::isPaused()`: pausa o reanudado.
- **F2, F3 y F4:** velocidad normal, rápida y máxima. Kenshi conserva sus acciones.

Al crearse el HUD, Q, W, E, A, S, D y H se retiran de `InputHandler::GLOBAL` **solo en
memoria**. Las seis primeras eran la cámara, que aquí no aporta información al jugador;
H movía el gizmo del editor. Ni `controls.cfg` ni ninguna preferencia del jugador se
reescriben. Alt y Control invalidan una consulta: así Alt+F4 cierra el juego sin decir
«velocidad máxima». NVDA confirmó S, H, Mayús+T, Espacio, F2, F3, F4 y la ausencia de
ese falso anuncio con Alt+F4.

**P2-2 · Saber dónde estás y qué hay — COMPLETO y filtrado, pendiente de verificación
de oído (2 sep 2026).** Alt+A abre una instantánea ordenada por distancia sobre
`getObjectsWithinSphere`, `getCharactersWithinSphere` y `getAllPlayerCharacters`. La
lista abre siempre en **aliados** e **izquierda y derecha** la cambian: aliados →
edificios → objetos → hostiles → neutrales. Los neutrales son todo el que no es tuyo ni
te ataca —tenderos, aldeanos, caminantes—, y son la lista que hace falta para P2-5:
hablar con alguien empieza por encontrarlo. El orden los deja pegados a hostiles por un
lado y a aliados por el otro al dar la vuelta, así que las tres listas de personas
quedan juntas en el ciclo y las dos de cosas en medio. La guía cuenta la lista —«tres aliados», «ningún
hostil»—, que es también como dice cuál de las cuatro es, y después dice **dónde
estás**: rumbo en la rosa de ocho vientos, ciudad, región del bioma y piso cuando no es
el bajo. Cada fila dice nombre, posición de reloj, distancia y **a cuántos pisos** está
cuando no es el tuyo. Arriba y Abajo recorren la lista, Inicio y Fin saltan a sus
extremos y Escape la cierra. El juego queda pausado mientras se consulta —salvo que ya
lo estuviera— y recupera después exactamente su pausa y control anteriores.

**Por qué el filtro es una corrección y no una comodidad.** Kenshi archiva cada lámpara,
alfombra, barril, estantería y cartel como `BUILDING`. El log del 2 sep lo dejó por
escrito: la guía anunciaba «200 elementos cercanos, 0 hostiles, 173 edificios, 12
personajes» y las 34 filas recorridas eran todas mobiliario a tres metros o menos. Con
el tope de 200 y el orden por distancia, la lista **se acababa a tres metros**, así que
los doce personajes podían quedar fuera y aquel «0 hostiles» no hablaba de los cien
metros que el jugador creía haber pedido, sino de una habitación. Filtrando, cada
barrido le pregunta al juego por un solo tipo —que es justo lo que `itemType` en
`getObjectsWithinSphere` sirve para hacer— y el tope se aplica **dentro** de una
categoría en vez de entre todas. Los aliados no se barren: se piden por su nombre a
`PlayerInterface::getAllPlayerCharacters()`, y son la única lista que el radio no corta,
porque un compañero a trescientos metros es precisamente lo que se quiere saber.

**Y los edificios necesitan tres juicios más, porque el tipo no basta.** Kenshi archiva
una puerta, una alfombra, un cartel colgado, un yacimiento de cobre y un marcador
invisible bajo el mismo `BUILDING`. El tipo no distingue nada de eso; el propio edificio
sí, y el juego lo sabe:

1. **Sirve para algo:** `getUseableStuff()` (camas, almacenes, bancos, torretas,
   máquinas), `isDoor()`, `hasInterior()` o `isAShop()`. Los carteles (`isSign()`) se
   caen aunque respondan que sí a otra cosa, porque un cartel es justamente el edificio
   cuyo propósito entero es que alguien lo lea con los ojos.
2. **No es un yacimiento:** los nodos de mineral van a su propia lista (§ el filtro de
   recursos). Un barrido del Hub dio 96 de ellos entre 196 edificios, y en un sitio de
   minería son a lo que has ido, así que ni se ocultan ni se mezclan.
3. **Existe de verdad:** Kenshi planta marcadores invisibles para que sus personajes
   sepan dónde sentarse, dormir o hacer guardia —`Sitting spot (invisible)` y familia—.
   Son edificios, dicen que se pueden usar porque un personaje de verdad los usa, y son
   el único edificio al que un jugador ciego no puede ser enviado jamás, porque **ahí no
   hay nada**.

El tercero costó dos intentos y **una lección sobre qué cuenta como prueba**. El primero
fue `isPhysical()`, y el log siguiente pareció darle la razón porque no aparecía
ninguno; pero esa partida estaba en otro sitio, así que era una **ausencia, no una
prueba**. Al volver al Hub salieron 58. `isPhysical()` dice que sí, y `getVisible()`
también. Lo que funciona es excluirlos **por identidad**, con `sonar_excluded_buildings`
en el `.cfg`, comparada contra el nombre **y** contra el `stringID` del FCS: las dos
formas a propósito, porque fallan distinto —el nombre se lee pero se traduce, el id no
se lee pero no cambia nunca—. Y `getVisible()` **no** se usa para descartar, aunque lo
parezca: Kenshi oculta el interior de un edificio hasta que entras, así que rechazar lo
invisible habría borrado en silencio cada banco de trabajo y cada almacén bajo techo.
Solo se anota en el log, y el log demostró que habría sido un desastre.

Dos detalles que no son adorno. El barrido pide al juego **diez veces** el tope antes de
juzgar, porque el corte del motor se aplica antes de que podamos opinar y quedarse en
doscientos significaría descartar la puerta a cincuenta metros para conservar una
alfombra a tres. Y el mod **escribe en el log lo que decidió**, contado por nombre y con
el `stringID` al lado: `kept 58 x Sitting spot (invisible) [16851-gamedata.base]
(usable)`. Ese recuento es lo único que convirtió «veo invisibles» en una línea de
configuración, y de ahí salieron los tres juicios de arriba.

El rumbo va **primero** porque todas las horas de la lista se miden desde él, y un
jugador ciego no tiene ninguna otra forma de saber hacia dónde mira. Kenshi no documenta
ningún eje del mundo, así que el sonar llama norte a +Z y este a +X, que es la misma
lateralidad que ya usaban los relojes y que se verificó de oído; el rumbo es coherente
consigo mismo sea cual sea la verdad —girar a la derecha lo sube, y lo que esté a las 3
está a un cuarto de vuelta a su derecha— y `sonar_north_offset_degrees` gira las ocho
etiquetas de golpe el día que alguien pueda confirmar dónde cae el norte de verdad. Si
el juego no da rumbo, se dice que no está disponible: no se inventa uno. La ciudad se
lee con `getKnownName()`, no con `getName()`, para no revelar lo que el jugador todavía
no ha descubierto. Lo que no tiene piso propio —una ciudad, un camino, una ubicación del
mapa— responde cero, así que desde un piso alto se oyen como si estuvieran abajo: es la
lectura honesta de lo que el juego sabe, porque son cosas de exterior.

Cada fila guarda además el **`hand`** del objeto, que es lo que P2-3 y P2-4 entregarán
al juego. No un `RootObject*`: el mundo puede descargar un objeto con la lista abierta y
aquí no existe el `IUnlinkWidget` que salva al cursor de la Fase 1, mientras que `hand`
trae su propio `isValid()` y es exactamente el tipo que pide
`newPlayerTaskSelectedCharacters`.

**Lo que quedaba pendiente de P2-2 se cerró decidiendo, no haciéndolo todo** (2 sep
2026). De las tres cosas anotadas sobrevive una: **la lista se cierra con retroceso**,
como manda la convención de la Fase 1, y Escape vuelve a ser de Kenshi. Eso no era una
comodidad pendiente sino una infracción: la Fase 1 aprendió a base de una sesión perdida
que Kenshi lee el teclado dos veces y que Escape se atiende por el camino que el mod no
controla, y la lista lo tenía atado igual.

El reescaneo sin cerrar y el volcado de la instantánea al log **se descartan**. El
primero se lo come el propio P2-3: dar una orden cierra la lista, así que volver a mirar
es abrirla otra vez, y una lista que se refresca sola bajo el cursor es justo lo que la
Fase 1 prohibió cuando las secciones se movían bajo un jugador que acababa de
aprendérselas. El segundo ya no hace falta: el log escribe cada fila aceptada y cada una
descartada con su motivo, que era la información que se quería, y volcar además la lista
entera al abrirla duplicaría en cada Alt+A el archivo que existe para poder leerse.

**El log se renueva en cada arranque** (2 sep 2026). Antes crecía sin fin, y este
archivo anota cada pantalla que el mod lee y cada línea que dice: en una tarde deja de
poder leerlo la persona para la que está escrito, y sobre todo deja de poder citarse,
que es lo que hace falta para reportar un fallo. `Log::Init` renombra el anterior a
`WalkingThroughTheBlack.prev.log` y empieza uno limpio. Se conserva **una** ejecución
anterior a propósito: un log que se borra al reiniciar es un log que nunca sobrevive al
cuelgue que tenía que explicar, y reiniciar es lo primero que se hace tras un cuelgue.

**P2-3 · Elegir a quién mandas y desplazarte — HECHO y verificado de oído (3 sep
2026).** Un objetivo que estaba a seis metros se oyó «justo a tu lado» después de
ordenar ir hacia él, que es la primera vez en este proyecto que el mundo cambia porque
un jugador ciego lo ha mandado. Y hablar funciona: el log dice
`gave the order Talk to against Mercenary [task 12]` y la ficha del personaje pasó a
`Goal: Talking`. La primera mitad estaba verificada desde antes: 1–9 seleccionan esos
personajes y 0 el décimo, anunciando en cada pulsación el mismo nombre y estado que S,
y Kenshi conserva su comportamiento nativo —una segunda pulsación lleva la cámara al
personaje—. La segunda mitad es la que convierte la lista en un mando, y son **dos
teclas sobre una fila del sonar, que son los dos clics que Kenshi le da a un ratón**:

- **Intro** manda a los seleccionados hacia esa fila. Es el clic derecho.
- **Mayús+Intro** dice qué más se puede hacer con ella y lee la lista de órdenes.

Se planteó como «el clic derecho con mayúsculas» y **eso era un error de premisa**, que
la propia pantalla del juego desmiente: en Kenshi, mantener mayúsculas al dar una orden
**la añade a la cola de trabajos** —«to add jobs, hold shift key when giving an order»,
lo dice el panel de órdenes—. No abre ningún menú. Así que Mayús+Intro no imita nada:
es la tecla que le faltaba a este mod para preguntar, y encolar órdenes sigue libre,
con el `addDontClear` de `addOrderSelectedCharacters` esperando a quien lo quiera.

**Adónde caminar no se calcula aquí, se le pregunta al objetivo.**
`RootObjectBase::getPositionForWaypoint(desde)` es como Kenshi responde a «alguien
quiere llegar hasta ti»: una puerta contesta con su umbral y un edificio con su entrada,
y ninguna de las dos cosas es el punto central que devuelve `getPosition`. La orden sale
por `newPlayerTaskSelectedCharacters(MOVE_CUS_ORDERED, hand, NULL, destino, false)`, con
el `hand` que cada fila guarda desde P2-2 y que es exactamente el tipo que esa llamada
pide.

**La orden se da en un mundo congelado, y eso es el diseño y no una limitación.** La
lista pausa Kenshi para poder leerse, la orden entra en la cola mientras todo está
quieto, y empieza a cumplirse en cuanto el mundo vuelve a correr: al cerrarse la lista,
o más tarde si el jugador ya tenía pausado el juego por su cuenta. Por eso dar una orden
**cierra la lista**: era el recado, y dejarla abierta sería dejar el mundo detenido con
una orden esperando dentro.

**Lo que se dice al ordenar lo dice el mod, y tiene que decirlo.** «X va hacia Y» no
aparece en ningún sitio del juego —se comprobó dónde podría estar y no está—, así que la
frase es nuestra: quién, adónde, y con qué acción cuando la orden viene del menú. Quién
va primero porque es lo único que el jugador no puede ver y lo único que cambia lo que
la orden hace.

### El menú de Kenshi es un callejón sin salida, y esto es lo que costó averiguarlo

El primer intento leía el menú contextual del propio juego. Era lo correcto según el
§9 —leer lo ya renderizado, no reconstruirlo— y **no funciona**, así que queda escrito
para que nadie gaste otra tarde en ello.

`ContextMenu::showContextMenu(true, objetivo)` **sí monta el menú**: crea el widget, lo
hace visible y le pone el nombre del objetivo. Lo que no hace es llenar
`ContextMenu::orders`. Esa lista la llena el juego por el camino del ratón, dentro de
`playerControl`, que es privado y necesita el puntero encima del objeto. El log del 3
sep lo dice seis veces con distintos objetivos —un aliado, un libro, un yacimiento, una
caja fuerte— y siempre igual:

```
Sonar: order menu state: menuGUI built, menuGUI2 absent, root visible,
       the game lists 0 orders for "Ancient Safe".
```

Y **llenar esa lista nosotros tampoco es una opción**, que es la parte que importa:
`lektor` es el vector propio de Kenshi y **no tiene `push_back`**. Es un contador, una
capacidad y un puntero crudo que pertenece al asignador `nedpooling` de Ogre
(`OGRE_MEMORY_ALLOCATOR 4`). Memoria reservada en nuestra DLL y liberada dentro de la
del juego es exactamente el error de montón que este proyecto ya pagó una vez al elegir
CRT dinámica, y no falla en la llamada: falla después, en otro sitio, con la partida sin
guardar. Un menú de órdenes no vale eso.

Se descartan con él dos cosas que ya estaban escritas y funcionaban: el
`reinterpret_cast` a `wraps::BaseLayout` para alcanzar `ContextMenuGUI` —KenshiLib
declara `ContextMenu` dos veces, en `PlayerInterface.h` y en `ContextMenu.h`, así que la
cabecera que completa el tipo no puede incluirse junto a la que llega al menú— y la
espera de tres fotogramas por los widgets. Ninguna de las dos era el problema.

### `getPlayerTaskProbability` tampoco significa lo que su nombre dice

Segundo callejón, y este se cerró con una medición en vez de con una suposición, que es
la diferencia que importa. Se leyó como «¿es posible esta orden contra este objetivo?» y
se usó para filtrar la lista. Resultado: lista vacía contra absolutamente todo, que es
lo que el jugador oyó dos veces.

El barrido de las 291 tareas contra seis objetivos distintos —un aliado, un tabernero,
un mercenario, un libro, un yacimiento y una caja fuerte— devolvió **siempre las mismas
dos**: la 228 `STEALTH_KNOCKOUT` y la 246 `KIDNAP_ORDER`. Que son, exactamente, las dos
órdenes de Kenshi que le enseñan un porcentaje al jugador.

Así que lo que responde es **«¿tiene esta tarea una probabilidad de éxito, y cuál es?»**.
Un `false` significa «no hay número que enseñar», no «no se puede» — y filtrar por él era
por tanto quedarse con las dos únicas órdenes que nadie había puesto en la tabla. El
número **ya viene en tanto por ciento** (48,33 para noquear a un aliado, no 0,4833) y
**puede venir negativo**, que es el juego diciendo que no hay ninguna posibilidad. Eso sí
es información y ahora se usa: una orden con probabilidad negativa no se ofrece.

### La ruta que sí: la lista sale de lo que el objetivo ES

Lo que responde con fiabilidad qué se le puede hacer a algo es su propia naturaleza, y
son los mismos accesos en los que ya se apoya el filtro de edificios de P2-2:
`isDoor()`, `hasDoorLock()`, `hasInterior()`, `isAShop()`, `getUseableStuff()`,
`canDismantle()`, `isDamaged()`; y en un personaje, `isDead()`, `isDown()`,
`isUnconcious()`. La orden se emite con
`addOrderSelectedCharacters(NULL, tarea, objetivo, false, false, destino)`, por número de
tarea. Ni un widget, ni un puntero que sobreviva a un fotograma, ni una reserva de
memoria en el montón del juego.

La tabla se mantiene **corta a propósito**. Una orden ofrecida que no hace nada es peor
que una orden que falta, porque desde aquí las dos suenan igual. Por eso un edificio con
`getUseableStuff()` ofrece «Usar» y no adivina si es una cama, un horno o un banco de
trabajo: Kenshi los separa por clase de C++ y entre estas DLL no hay RTTI que valga.

El segundo oráculo también se midió, y también se cae: **`isOrderValidForSelection`
respondió que sí a 290 de 290 tareas**. No filtra nada. Con eso quedan agotadas las dos
preguntas que el juego sabe contestar sobre órdenes, y por eso la lista se construye del
objetivo y no de una consulta. El barrido queda **apagado por defecto**: ya contestó
para lo que estaba.

Una lección de instrumento, que es de las que se repiten si no se anotan: el log
escribió `228=18446744073709551498` porque `Text::Number` solo formatea sin signo y la
probabilidad venía en −118. Un número que hay que descifrar no es un dato, y el log es
el único ojo que este proyecto tiene. De ahí `Text::Signed`.

**Intro funciona** (3 sep 2026): el log dice `Sonar: ordered a move to Zill` y
`ordered a move to Mercenary`, así que la mitad de P2-3 que de verdad importaba —salir
andando hacia algo que solo se ha oído— está emitida. Falta oír que el personaje llega.

Lo que se pierde son **las palabras de Kenshi**. Los nombres de las órdenes pasan a
`L10n` —«Ir hasta», «Hablar», «Forzar la cerradura»—, que es inventar texto donde el
juego ya tiene el suyo. La convención del §9 lo permite en un solo caso, y este es ese
caso: *ir a los datos cuando el dato no esté en pantalla*. Kenshi tiene esas palabras y
**no las dibuja jamás sin un ratón encima del objeto**, así que no hay nada renderizado
que leer. Queda anotado como deuda, no como decisión cómoda.

**Cuáles de las 291 tareas se ofrecen es una lectura nuestra, y por eso se mide.** La
mayoría del enum `TaskType` es la IA del juego hablando consigo misma —irse a casa,
hacer guardia, vagar por una ciudad— y solo un puñado son órdenes de una persona. La
tabla de candidatas va en el código con su clave de `L10n`, y junto a ella
`sonar_probe_all_orders` barre **las 291** en cada apertura y escribe en el log cuáles
aceptó el juego con qué probabilidad. Así la tabla se corrige contra el juego y no
contra nosotros, que es como se corrigió el filtro de edificios en P2-2. Está encendido
por defecto y no dice nada en voz alta.

Y una precaución que no es paranoia: el log se abre y se cierra **por línea**, así que si
alguna tarea tumbara el juego al preguntar por ella, la última línea escrita dice por
dónde iba. Por eso el barrido anota además su avance cada 32 tareas.

Dos cosas más de este paso que conviene no reaprender:

1. **Las teclas del sonar van en el mapa de juego, no en el de menús.** `return` ya es
   «activar» para el cursor de la Fase 1, y en el mapa de menús gana la última
   asociación: ponerlas juntas le quitaría Intro a todas las pantallas anteriores a la
   partida.
2. **Nada de lo que la lista de órdenes guarda es un puntero al juego.** El objetivo se
   guarda como `hand`, que trae su `isValid()`, y las órdenes como números. Ahí fuera no
   hay `IUnlinkWidget` que avise de una muerte, así que no se guarda nada que pueda
   morir.

**P2-3b · El registro del juego — HECHO y verificado de oído (3 sep 2026).** Se oyó al
barman hablar sin abrir ninguna ventana, y Alt+D volvió a leer lo dicho. La pestaña
DIALOGUE de la ventana de M —`Kenshi_OverviewWindow.layout`, clase `ManagementScreen`—
guarda las conversaciones y los avisos del juego. La confirmación de una orden no está
ahí, pero **la llegada sí puede estarlo**, y con ella todo lo que hoy le ocurre a un
jugador ciego sin que se entere.

Tiene embudo, que es lo que lo hace barato:
`ManagementScreen::addMessage(owner, message, MessageLogColor)`. Toda línea que llega a
ese registro pasa por ahí y trae quién habla en el primer parámetro, con
`ML_NORMAL` / `ML_PLAYER` / `ML_SYSTEM` separando a un NPC, a los tuyos y al propio
juego. Enganchado ahí, el registro **se dice según ocurre, sin abrir ninguna ventana**.

Dos advertencias que vienen regaladas en la cabecera. Junto al cuadro de texto hay un
`boost::shared_mutex messagesMutex` y un `messagesUpdated`: un mutex ahí significa que
`addMessage` se llama desde hilos que no son el de UI, así que el hook **no puede tocar
MyGUI** —y no lo necesita, porque `Speech::Say` solo encola y vuelve, que es la
convención de P0-4 sin excepción—. Y el historial entero vive en un solo
`MyGUI::EditBox`, así que **releerlo es el caso del texto largo** que quedó pendiente de
la Fase 1 (§8b): oírlo según llega es barato, poder volver sobre él es el otro trabajo.

Lo demás está servido: `ManagementScreen::getSingleton()` es estático, así que se llega
sin enganchar constructor; `setVisible(bool, int tab)` abre la ventana directamente en
una pestaña, y en el orden del `.layout` DIALOGUE es la 5 —inferencia del XML, a
confirmar en ejecución con `getCurrentTab()`—. Los códigos de color del texto ya los
quita `Text::Clean`.

### Lo que se escribió (3 sep 2026)

`Journal`, un módulo nuevo, y un hook más en `Hooks`. El hook llama **primero al
original** —un fallo nuestro no le puede costar al juego su propia línea de registro— y
después le pasa la línea a `Journal::Record`, que la limpia, la guarda y la encola. En
ese camino no hay ni una llamada a MyGUI, que es lo que exige el `shared_mutex` de la
cabecera.

**Se dice según llega**, por el canal en cola: lo que el registro cuenta ya ocurrió, y lo
que ocurrió no se descarta porque el jugador esté moviendo un cursor. `journal_speak` lo
apaga para quien encuentre que una ciudad concurrida habla de más.

**Y se puede volver sobre ello**, que era la otra mitad y que aquí sale barata por un
rodeo: el mod **guarda su propia copia** de las últimas `journal_history` líneas (cien
por defecto) en lugar de releer el `EditBox`. El caso del texto largo de la Fase 1 sigue
pendiente y sin tocar; lo que este paso necesitaba no era ese texto, era lo que pasó.
Alt+D abre la lista —la más reciente primero, que es a lo que se abre un registro—,
arriba y abajo la recorren, inicio y fin van a los extremos, y retroceso o el propio
Alt+D la cierran. Mientras está abierta el mundo queda en pausa y las líneas que llegan
se guardan sin decirse: el repaso habla por el canal de interrupción y una línea nueva
encima sería hablar sobre lo que el jugador acaba de pedir.

Tres decisiones que conviene no reaprender:

1. **La copia se borra al registrar la barra principal**, o sea al cargar una partida o
   al volver al título. Una campaña no hereda las conversaciones de otra.
2. **El candado es nuestro.** `Record` corre en los hilos del juego y la lista corre en
   el de la UI, así que el historial va bajo una `CRITICAL_SECTION` creada en
   `Journal::Init()`, que `Hooks::Install` llama **antes** de aceptar el hook.
3. **Se limpia al guardar, no al hablar.** `Text::Clean` corre en `Compose` porque esta
   línea también se almacena: dejarlo para `Speech::Say` habría dejado los códigos de
   color de Kenshi dentro del historial el resto de la sesión.

Verificado de oído el 3 sep 2026, que es lo único que lo da por hecho: el barman se oyó
al hablar, sin ninguna ventana abierta, y Alt+D lo repitió después.

El *message roller* no expone su clase completa en KenshiLib, pero desde el 27 de
septiembre de 2026 sí es alcanzable por su embudo público:
`GameWorld::showPlayerAMessage`. El descubrimiento de asentamientos marca por hilo
la llamada síncrona a `TownList::updateTownsDiscovery`; solo los avisos producidos
dentro de esa llamada pasan también a `Journal` y a la voz. El texto sigue siendo
el que Kenshi ya localizó y mostró. Véase
[Descubrimiento de asentamientos](descubrimiento-asentamientos.md).

Mayús+Z añade después una sección de **Asentamientos** junto a **Regiones**.
Re Pág/Av Pág cambian de sección; cada lugar descubierto dice su posición con
respecto a la cámara y reproduce audio espacial. D no reconstruye el tooltip:
lo solicita al `ToolTip` de Kenshi y presenta sus filas nativas como submenú,
incluidas facción, relación, población, residentes y ocupantes. Véase
[Regiones y asentamientos](regiones.md).

**P2-3c · El explorador del mundo — ESCRITO, verificado en parte de oído
(3-4 sep 2026).** Lo escrito aquí es el paso original; sigue cambiando después, y
**P2-3c bis** más abajo recoge la caja alrededor del cursor, el orden de lo que se
dice y las dos correcciones que salieron de probarlo. Un cursor que se mueve por el mundo como lo haría el ratón y va
diciendo sobre qué está. No es un capricho de
navegación: es la única forma de que **Kenshi conteste por sí mismo** las dos preguntas
que hoy contesta el mod inventando.

**Qué compra, y por qué merece una fase.** Después de P2-3 el jugador ya manda, pero con
dos costuras que están anotadas ahí arriba y que ninguna cantidad de trabajo sobre la
lista arregla:

1. **Los nombres de las órdenes son nuestros.** «Forzar la cerradura» lo escribimos
   nosotros en `L10n`; Kenshi tiene su propia palabra y no la dibuja jamás sin un ratón
   encima del objeto.
2. **Qué órdenes existen es nuestra lectura.** La tabla de `Sonar.cpp` es corta a
   propósito y se construye de `isDoor`, `hasInterior` y compañía. El juego tiene la
   lista de verdad —`ContextMenu::orders`— y la calcula en `playerControl`, en el camino
   del ratón.

Con el puntero encima del objetivo las dos se resuelven solas y gratis: el juego llena
su lista, monta `Kenshi_ContextMenu.layout` con un botón por orden y un `Value` de «100
%» al lado, y ahí ya no hay nada que inventar — se lee lo renderizado con
`Widgets::Scan`, que es lo que manda el §9 y lo que este paso no ha podido cumplir
todavía. El código que leía ese menú **se escribió y funcionaba**; lo que faltaba era
que la lista llegara llena.

Y compra una tercera cosa que no es de órdenes: **apuntar de verdad**. El sonar es una
lista ordenada por distancia, no un sitio al que mirar. Un cursor espacial es el eslabón
*apuntar* de la cadena, y hasta ahora se ha ido salvando con una lista porque era lo que
se podía.

**No bloquea nada.** Dar órdenes ya funciona sin él (P2-3, verificado de oído el 3 sep).
Esto es mejora, y por eso va detrás.

### Lo que ya existe para construirlo, verificado en las cabeceras (3 sep 2026)

La pieza que lo vuelve plausible y no una aventura es esta: **`InputHandler` expone el
ratón entero como miembros públicos corrientes**, igual que el `controlEnabled` que el
mod ya escribe desde P2-1.

| Para qué | Dónde |
|---|---|
| **Mover el puntero** | `InputHandler::mPos`, `mPosAbs` (`Ogre::Vector2`), `mWheel` |
| **Pulsar** | `mLeft`, `mRight`, `mLDown`, `mRDown`, `mLUp`, `mRUp`, y `swapMouseButtons` para respetar al zurdo |
| **De mundo a pantalla** | `PlayerInterface::getCamera()` → `CameraClass::camera` (`Ogre::Camera*`) → `getViewMatrix()` y `getProjectionMatrix()` |
| **De pantalla a mundo** | `Ogre::Camera::getCameraToViewportRay(x, y)` |
| **¿Está en pantalla?** | `CameraClass::isVisible(pos)` y `isVisible(pos, radio)` |
| **Traerlo a pantalla** | `CameraClass::focusCameraOnObject(objeto, offset, nearZoom)`, `followObject(hand)`, `teleport(pos)` |
| **Hacia dónde girar para verlo** | `CameraClass::intersectScreenEdge(a, b, padding, out&)` |
| **En qué piso está la cámara** | `CameraClass::currentFloor`, `PlayerInterface::getCurrentFloor()` / `setCurrentFloor(int)` |
| Qué hay debajo del puntero | `UtilityT::mouseTrace(physHit&, const Ogre::Vector2& mouse, unsigned group)` — la intersección física del motor, y la fuente real del explorador |
| Lo que devuelve | `physHit` (en `CharMovement.h`): `hit`, `position`, `normal`, `distance`, `hitObject` (`hand`), `_group`, `_traceWasAborted` |
| Qué hay debajo del puntero, **no** | `PlayerInterface::selectedObject` (`hand`, 0x248): medido vacío en todos los casos por este camino |
| Quién consume todo eso | `PlayerInterface::mouseScan()` y `playerControl(InputHandler&)`; el explorador repite `mouseScan()` sin pulsar botones, ya solo como comparación |

O sea que **no hace falta mover el cursor del sistema ni inyectar en OIS**. Se escribe
el estado en memoria y se vuelve a llamar al lector nativo del ratón; es el mismo trato
que el mod ya tiene con `controlEnabled` y con `unbind`: tocar el estado vivo y no la
configuración del jugador.

### Los límites que no se pueden programar

Van aquí para que nadie los descubra a mitad de la implementación y crea que ha hecho
algo mal:

- **Kenshi resuelve el clic con un rayo desde el puntero.** Lo que esté detrás de una
  pared no se puede apuntar aunque el sonar lo oiga perfectamente. **El sonar alcanza
  cosas que el ratón no**, y por eso el explorador *complementa* la lista y no la
  sustituye. Esa es la decisión de diseño de la que cuelga el resto.
- **El objetivo tiene que estar encuadrado.** Habrá que mover la cámara antes, y mover
  la cámara es una acción visible que un jugador ciego no pidió: hace falta decidir si
  se anuncia, si se restaura después, y qué pasa si el objetivo no puede encuadrarse.
- **Los interiores están ocultos hasta que entras**
  (`PlayerInterface::getInteriorsVisible(Building*)`), y el rayo solo toca el piso
  visible. Un cursor que recorre el mundo tendrá que decir en qué piso está mirando.
- **La lista de órdenes del menú se calcula para la selección actual**, así que apuntar
  y seleccionar interactúan: el menú que se lea será el de quien estuviera seleccionado.

### Lo que se decidió al escribirlo (3 sep 2026)

Las cuatro preguntas que este apartado dejaba abiertas a propósito ya tienen
respuesta, y ninguna se decidió por comodidad:

- **Cómo se mueve: por la pantalla, con la cámara encima.** La prueba de juego
  corrigió la primera decisión: decir «norte» desde la orientación del personaje
  mientras el jugador había girado la cámara hacía que el reloj y las flechas
  contradijeran lo que estaba explorando. Ahora arriba sigue la dirección horizontal
  de `CameraClass::getFacingDirection`, abajo vuelve y los lados son el giro de un
  cuarto de vuelta. El sonar mide sus horas desde ese mismo rumbo de cámara. Así la
  orientación elegida por el jugador es un solo marco en los dos instrumentos.
  Mayúsculas es un paso largo, no otro verbo.

- **Qué dice al moverse: lo que el rayo físico encuentra, o el terreno.** Si
  `UtilityT::mouseTrace` devuelve un objeto y ese impacto cae **sobre el punto
  apuntado**, se dice su nombre; si no toca nada, o toca algo interpuesto, se
  dice la elevación del terreno. Ambas respuestas llevan hora de reloj, distancia
  y pisos, medidos desde el personaje y su rumbo. Las palabras salen de `Bearings`,
  que es código compartido y no una copia: dos relojes acabarían contando al revés
  el uno del otro. Fin conserva `World` para que su enumeración de la vista y el sonar
  juzguen igual los edificios.

- **El sonar conserva los objetivos; el explorador conserva el terreno.** Lo que
  el explorador tiene y la lista no es **mandar a un sitio**: Intro envía siempre
  a los seleccionados a suelo raso, con `hand` nulo y la posición exacta del
  cursor. Andar hasta un punto cualquiera es la mayor parte de lo que es moverse
  por Kenshi, y hasta hoy un jugador ciego solo podía viajar de objeto con nombre
  a objeto con nombre. Elegir ese objeto sigue siendo trabajo de la lista.

- **Si el menú contextual real sustituye a la tabla: todavía no se sabe, y por
  eso se mide.** La primera medición negó que bastara con escribir el centro: la
  cámara todavía puede estar acercándose y el punto 3D no tiene por qué caer
  exactamente ahí. El explorador transforma el cursor con las matrices de vista
  y proyección de Ogre y escribe el píxel resultante en `mPosAbs`. No escribe
  `mPos`: el log mostró `0,0` con un ratón quieto cuyo `mPosAbs` era `960,540`,
  así que aquel campo es movimiento, no posición normalizada. Dos fotogramas
  después repite explícitamente `PlayerInterface::mouseScan()`, porque el tick
  del HUD llega después del `playerControl` normal y el control está desactivado
  durante la exploración. El log guarda píxel, foco anterior, foco recalculado y
  órdenes. **Botones no se tocan jamás**: un clic que el jugador no pidió es una
  orden dada en su nombre.

  Ese escaneo nativo **no llegó a contestar nunca** —lo mide el apartado
  siguiente— y ha dejado de ser la fuente de lo que se dice. Sigue ahí como
  comparación, porque es el único camino por el que el juego entregaría algún
  día sus propios nombres de órdenes. Escribir `mPosAbs` sigue siendo, sin
  embargo, la condición de la que depende nombrar un objeto: la medición
  posterior encontró que el rayo físico no sigue la coordenada que se le pasa
  como argumento, sino el puntero real de Kenshi, que es exactamente lo que
  esto escribe. `explorer_mouse_pointer` apagado deja al explorador hablando
  solo de terreno, igual que antes de que existiera el rayo.

  Y hay una conversión más antes de las matrices: Kenshi guarda la posición del
  juego en mundo absoluto, pero Ogre renderiza alrededor de un origen flotante.
  Se resta `Renderer::getSceneRelativeOrigin()` al cursor; sin ello, la primera
  medición situó al propio personaje unas veinticinco pantallas fuera del encuadre.

### Corrección: proximidad no es foco (3 sep 2026)

La primera captura que permitió comparar lo oído con la pantalla encontró una mentira
concreta: tras un solo paso hacia suelo visiblemente vacío el explorador dijo «Camp
Bed». El código no estaba leyendo el puntero; buscaba el objeto cuyo **pivote X/Z**
quedara más cerca dentro de cuatro metros del cursor, sin juzgar Y, piso, geometría,
visibilidad ni oclusión. El log cerró la cuestión dos fotogramas después: mientras el
mod decía la cama, Kenshi contestaba `pointer is over nothing and lists 0 orders`.

Se retira la aproximación entera, incluido `explorer_pick_radius_metres`. Cada paso
anuncia exclusivamente el terreno y su elevación, e Intro manda siempre a esa
coordenada con un `hand` nulo. Esto no renuncia a los objetos: Alt+A ya es la vía que
los elige por nombre. Hasta que exista una intersección 3D verdadera, el explorador no
llama foco a una cercanía.

La reparación siguiente usa precisamente la intersección 3D del juego, no otro radio:
proyecta la coordenada espacial sobre la pantalla actual y fuerza un `mouseScan()`
nativo sobre ese píxel. La prueba confirmó el punto inicial exactamente en `960,540`
y los pasos siguientes alrededor del centro; el suelo vacío devolvió `nothing` sin
errores. Los dos fotogramas del escaneo se esperan antes de hablar para no decir
terreno y cortarlo inmediatamente con el objeto. Intro continúa yendo al terreno
aunque el rayo encuentre uno.

### Corrección: el escaneo nativo no contesta por este camino (4 sep 2026)

La medición siguiente cerró la pregunta que quedaba abierta, y la respuesta fue que no:
`mouseScan()` devolvió `nothing` **en todos los casos**, también sobre cosas que
estaban a la vista. `selectedObject` no lo llena el escaneo por sí solo —lo llena el
manejo de ratón del juego, que es exactamente el código que no corre mientras el
explorador tiene el control de juego desactivado—, así que la inclusión de objetos
construida sobre él no podía funcionar. Es el mismo tipo de hallazgo que el del menú
contextual: el widget se monta, la función se ejecuta, y el dato que hace falta lo
rellena otro por otra vía.

La fuente pasa a ser **`UtilityT::mouseTrace(physHit&, const Ogre::Vector2&, unsigned)`**,
que no necesita nada de eso: recibe la coordenada de pantalla como argumento y devuelve
la intersección física del motor, con `hitObject` como `hand` del objeto atravesado.
Altura, colisión y oclusión deciden el resultado, y sigue sin haber ninguna búsqueda por
proximidad en ninguna parte. `mouseScan()` se conserva solo como comparación en el log.

Y con el rayo llega **la comprobación que la proximidad nunca tuvo**: el rayo se dispara
*hacia* el cursor, así que un impacto que pertenezca al cursor cae **sobre** él —un barril
se toca por su cara cercana, una persona por el pecho—. El explorador mide la distancia
entre el punto de impacto y el punto apuntado, y solo nombra el objeto si esa distancia
cabe en `explorer_focus_tolerance_metres` (tres metros por defecto). Un impacto que se
queda corto es una pared entre la cámara y el punto, y nombrarla sería la mentira del
«Camp Bed» por otra ruta.

La cabecera recuperada llama `mouse` al argumento y no dice si va en píxeles o en
fracción de pantalla, así que la primera versión probaba las dos por turno para dejar
que el desvío decidiera cuál usaba Kenshi. Sobró: un fotograma que disparó las dos
tentativas a la vez, con coordenadas que no podían coincidir por azar, devolvió el
mismo impacto byte a byte en las dos. El argumento **no dirige el rayo**. Lo que sí lo
dirige es `::key->mPosAbs` —el puntero real del juego—, que es precisamente lo que
`PointMouse` escribe justo antes de disparar la traza, y que es lo que
`explorer_mouse_pointer` gobierna. La segunda tentativa se retira; queda una sola
traza, con la coordenada de píxel conservada solo como constancia honesta de a qué se
apuntaba, no como explicación de por qué acertó.

Dos decisiones menores, anotadas porque tienen coste si se cambian: el `physHit` se
construye con `doNotAbort = false`, porque una traza que se rinde deja un registro y una
que se niega a rendirse estaría esperando la escena de física desde el hilo de UI —y un
cuelgue aquí es la partida sin guardar de alguien—; y la máscara de grupos es
`0xFFFFFFFF`, porque Kenshi mete el piso dentro del grupo de colisión
(`UtilityT::getFloorNumber(int)` es su inversa) y dejar un bit fuera sería dejar de ver
una planta.

Al compilarlo apareció un choque de declaraciones dentro de las propias cabeceras del
SDK —`struct NxShape` en `UtilityT.h` frente a `class NxShape` en `PhysicsActual.h`—,
que es C4099 y no un error del mod. Se aísla igual que en `Navigation.cpp`: el
`#include <kenshi/util/UtilityT.h>` va entre `#pragma warning(push)` /
`disable: 4099` / `pop`, sin bajar el nivel de aviso de nada más.

### Corrección: una traza que no contesta no es «terreno despejado» (4 sep 2026)

La primera sesión de juego con el rayo dejó dos agujeros que el log solo delató al
contarlos: veinte fotogramas donde la proyección cayó fuera del encuadre —incluidos
doce con el punto detrás de la propia cámara, `w` negativa— y siete trazas que Kenshi
abortó (`_traceWasAborted`). Los dos casos compartían el mismo desenlace silencioso:
`ReportPointer` devolvía un puntero nulo, y un puntero nulo es justo lo que también
significa «el rayo contestó y no encontró nada». El jugador oía «terreno despejado» en
los dos, y solo uno de ellos era cierto.

La corrección separa las dos respuestas por tipo, no por convención de nulo. Un
resultado ahora es uno de tres: **objeto**, **terreno** —el rayo corrió limpio y no
encontró nada dentro de la tolerancia— o **desconocido** —la proyección falló, o la
traza se abortó, y no hay medición que sostenga ninguna de las otras dos afirmaciones—.
Un fotograma «desconocido» no se anuncia: pide otro intento la siguiente pasada del
HUD, hasta tres veces, que es el margen que cubrió las ráfagas de flechas rápidas de la
prueba sin convertir cada pulsación en una pausa larga. Solo si los tres reintentos
siguen sin contestar se dice explícitamente que no se sabe —`explorer.unknown`, «Can't
tell what's here» / «No se sabe qué hay aquí»—, con el rumbo, la distancia y el piso
del cursor de todas formas, porque esos datos no dependían del rayo y seguían siendo
ciertos.

Y una respuesta que no estaba en la lista de preguntas: **End dice lo que la
cámara ve**, con `CameraClass::isVisible`. Es la única pregunta que un jugador
ciego no había podido hacer nunca —un jugador vidente la contesta mirando la
pantalla— y es también la que separa al explorador del sonar por el otro lado:
la lista alcanza cosas detrás de una pared que la vista no.

### Fin: demora, cola por sectores y pisos (7 sep 2026)

La sesión de las 06:04:30 mide el problema: el barrido empieza a las 30.385 y Tolk
recibe la frase a las 31.139. Entre ambos se escriben unas noventa líneas, separadas
habitualmente por ocho milisegundos. `Log::Write` abre y cierra el archivo en cada
llamada. El detalle se acumula ahora en memoria y se vuelca de una vez, después de
encolar el primer sector. El log añade los milisegundos hasta ese primer envío.

Fin toma los conteos de una sola instantánea y envía un sector por llamada a voz,
por `Speech::Queued` (`Tolk_Output` con `interrupt=false`). El primero se envía al
terminar el recuento y los siguientes desde `Tick`. Fondo y primer plano se dicen
solo en el primer sector ocupado de cada mitad. Se guardan frases, nunca punteros
al juego. Mover el cursor, cambiar de piso, releer o cerrar cancela los sectores que
todavía no se enviaron; un anuncio de cursor pendiente tampoco puede pisar al Fin
recién solicitado. Se mantienen los dos canales de voz existentes.

Los pisos sí alteraban la altura del cursor, pero «Cerca» y Fin no filtraban por
`getFloor()`: ahora las entidades deben compartir el piso del cursor. Los
asentamientos siguen exentos porque no representan una planta. El rayo solicita
además el grupo de colisión (`needsGroup=true`) para registrar el piso físico; un
objeto de otra planta no se anuncia como foco. El suelo anónimo exige también
coincidencia del piso físico. Un fallo de consulta de altura al cambiar de piso
restaura el anterior; se registran piso y altura antes/después.

La prueba también registra Inicio entre subir a la planta 1 y pulsar Fin: Inicio
vuelve al personaje **y a su piso**, por lo que ese Fin ya era de planta baja.
Probar Av/Re Pág seguido directamente de Fin, sin Inicio, para contrastar el filtro.

El aviso repetido era `View obstructed`, no un fallo de proyección: el rayo tocaba
el Bar antes del cursor. Pasa a «Foco oculto», referido al punto, y se anuncia solo
cuando cambia el estado o al releer/recentrar/cambiar cámara o piso. Se siguen
diciendo los vecinos y la posición en cada paso. La distancia cero de un vecino
dice «junto al cursor», no «junto a ti». Pendiente de verificar de oído y de medir
la latencia nueva; no se afirma haber resuelto la diferencia entre geometría visible
y colisión del edificio.

### Direcciones: inversión lateral corregida (8 sep 2026)

Implementado e instalado, pendiente de prueba auditiva. El jugador compara
«Foreground: left, 1 resource» con «Small Copper Resource. 2 o'clock. 83 metres».
El log de las 16:30:38–16:30:45 confirma la misma identidad
`7-71289064-2134-11111-0` en ambas consultas. Alt+Fin proyecta las posiciones con
las matrices de Ogre; el reloj construía el eje lateral con el signo contrario.
Ogre usa coordenadas de mano derecha con +Y arriba: la derecha de una dirección
horizontal `(fx, fz)` es `(-fz, fx)`. La fórmula anterior reflejaba las horas
y las direcciones laterales; coincidir con las flechas no lo validaba porque
estas repetían el mismo error.

`Bearings::CameraRight` comparte ese eje entre `Clock`, `RelativeDirection` y
`Explorer::MoveCursor`. Esto corrige Alt+A, el sonar integrado, los avisos de
hostiles de `Watcher`, objetos y escaleras, las lecturas/órdenes del cursor y los
cercanos. Las distancias, alturas y posiciones de destino se siguen midiendo
igual; los pasos laterales del cursor pasan al lado correcto.

También estaban reflejados la brújula y los giros. `HeadingDegrees` mide ahora
el ángulo horario con `atan2(-x, z)` para brújula y cámara. +Z conserva su papel de
referencia de norte y -X pasa a este; `sonar_north_offset_degrees` conserva su valor
y sigue rotando las etiquetas. Esto fija la orientación de los ejes, sin afirmar
que el norte de referencia esté calibrado contra el mapa de Kenshi.
El signo inicial de la escala de guiñado se invierte con la medida, para que
la primera calibración siga la dirección solicitada. El controlador conserva
el límite de intentos, su calibración y el rechazo de cambios posteriores de signo.
Los giros normales y finos usan la misma medida; inclinación y zoom no cambian.

Alt+Fin conserva sus seis sectores: su proyección era correcta. Sus palabras
izquierda/derecha se refieren a la pantalla completa; el reloj parte del personaje
y los cercanos, del cursor. Si la cámara está desplazada, esos orígenes pueden
producir diferencias legítimas de sector. La inversión corregida existía además
de esa distinción.

Verificación técnica: Release x64 v100 con /W4 /WX sin avisos ni errores.
6.307 comprobaciones temporales fuera del repositorio compilan `Bearings.cpp`
y los cuerpos reales de movimiento del cursor y control de giro. Se enlaza la
biblioteca Ogre del juego: sus cuaterniones y matrices de vista proporcionan
ejes independientes para 24 rumbos y seis inclinaciones, doce horas, ocho
direcciones, pasos normales/largos y el caso sintético del cobre a las 10/83 m.
Se comprueban límites de sector, coincidencia, rumbo desconocido, brújula y
offset de norte, giros normales/finos y signo de calibración con la frontera de
Kenshi simulada, y el formateador real con inglés/español. No se ha ejecutado
el motor completo ni validado su teclado o su voz en esta comprobación.

Instalado con `tools/dev-install.ps1`. DLL instalada y compilada idénticas por
SHA-256; traducción española comprobada. Configuración personal, preferencias
del sonar, `Plugins_x64.cfg`, `data/mods.cfg` y `RE_Kenshi.ini` conservan sus hashes.
Pendiente con NVDA, antes de darlo por validado o hacer commit: repetir Alt+Fin
y la fila del cobre sin cambiar personaje/cámara (esperado: las 10 en aquella
posición), comparar Alt+A, probar izquierda/derecha del cursor, girar con Alt
y flechas en ambos sentidos, repetir con Mayús para paso fino y consultar Alt+Z.
Comprobar de nuevo el objetivo con F1 después de girar y las direcciones de cercanos.

La sesión posterior del jugador (17:06–17:07 del 8 sep) corrobora la corrección
para el recurso: a las 17:07:05 Alt+Fin dice «Foreground: left, 1 resource»;
a las 17:07:11 el sonar dice «Small Copper Resource. 10 o'clock. 83 metres».
Las dos lecturas registran la identidad `7-1228759808-2134-11111-0`. La captura
no permite identificar con certeza la roca concreta. El log muestra además
calibración de guiñado negativa y giros en ambos sentidos; eso no sustituye
la validación auditiva de todos los controles. El jugador autoriza el commit
tras esta revisión. El resto de los casos de prueba sigue pendiente.

### Alt+Fin: bandas de distancia (8 sep 2026)

Implementado por petición del jugador y confirmado por él tras probarlo. Sustituye
la división fondo/primer plano de la nota siguiente. El log de 17:22:30 registra
seis Dust Bandit en la mitad superior y Holy Military Base/Waystation en la inferior.
Esas mitades se llamaban «Background»/«Foreground», pero solo medían altura en
pantalla. No permitían distinguir atacantes cercanos de asentamientos lejanos.

Alt+Fin conserva izquierda/centro/derecha proyectados y agrupa en cinco bandas
desde el personaje seleccionado: **Very near 0–20 m, inclusive; Near 21–49;
Medium 50–299; Far 300–499;
Very far ≥500**. Se usan los mismos metros horizontales redondeados del sonar
para clasificar y hablar: una distancia que se anuncia como 50 ya es Medium.
Inclinación, zoom y altura del punto en pantalla no definen la banda. La altura
no se suma a la distancia; el filtro de piso del cursor sigue vigente.

El orden es banda cercana a lejana y, dentro, izquierda/centro/derecha. Se conservan
el orden de categorías y los asentamientos al final de cada sector. Las preferencias
de Alt+Mayús+A siguen decidiendo si cada grupo es una categoría o un nombre nativo.
Cada grupo mantiene solo cantidades y nombres; nombres iguales en bandas distintas
son grupos distintos. Por corrección del jugador después de probarlo, **no se dicen
metros ni intervalos individuales**: Very near/Near/Medium/Far/Very far ya expresan el rango.
La primera versión los decía y resultó demasiado verbosa en un sector con mobiliario.
Las distancias individuales siguen disponibles en el sonar y en la auditoría del log.

Ejemplo de formato:
«Very near: left, 1 Ninja Guard, 3 environmental objects, 1 Bench and 1 Outhouse.
Medium: right, 1 resource. Far: left, 1 Holy Military Base».
No hay cabecera de instrucciones, lista de bandas vacías ni ayuda añadida.
Cada banda se nombra solo en su primera columna ocupada. Se mantiene la instantánea
única, primera frase por interrupción y las demás en cola; al cancelar se descartan
las frases pendientes. Solo sobreviven textos/números, nunca punteros al juego.

Los asentamientos miden hasta su centro mundial, no su entrada o frontera; las
escaleras, hasta el punto más cercano de su volumen. No se calcula longitud de ruta
ni se promete visibilidad sin obstáculos. El barrido conserva los **100 m alrededor
del cursor** y los **2 km desde el personaje para asentamientos**, configurables como
antes. Los anillos clasifican los resultados existentes: no amplían su alcance.
Se conservan exclusiones, categorías, hojas de puerta deduplicadas y pisos. Un dato
de distancia no finito o no representable se omite y provoca «Partial count».

Los límites superiores exclusivos son `explorer_view_near_metres` (50),
`explorer_view_medium_metres` (300) y `explorer_view_far_metres` (500). El lector
admite 1–20000 m y exige que aumenten; si se cruzan o coinciden recupera los tres
valores por defecto y lo explica en el log. El CFG existente no necesita cambios.
Cada auditoría de Alt+Fin añade origen de distancia, umbrales y metros individuales;
la descarga al log sigue siendo única, después de encolar la primera frase.

Por petición posterior del jugador se añade **Very near**, para no más de 20 metros
en la misma medida redondeada del sonar. Su límite inclusivo es configurable con
`explorer_view_very_near_metres` (20): 20 entra en Very near y 21 ya en Near.
El nuevo límite admite 0–20000 m; si alcanza o supera el de Near, se reduce a Near
menos uno y se registra, sin modificar los umbrales personalizados que ya existían.
Son cinco bandas por tres columnas; las vacías siguen sin voz. Se mantiene el
formato breve y se añade «Muy cerca» en español.

La primera versión pasó **128 comprobaciones temporales sin fallos** fuera del
repositorio, antes de retirar la voz de metros por petición del jugador. Compilan los
cuerpos reales de agrupación, lectura y cola de `Explorer.cpp` y las implementaciones
reales de Config, Bearings, L10n, Text y KeyValues con VC++ 2010. Simulan las fronteras
de Kenshi y la proyección para comprobar límites, redondeo, independencia de la mitad
vertical, columnas, origen, singular/plural, nombres repetidos, categorías mixtas,
puertas, escaleras, filtros, recuentos parciales, cancelación y configuración válida/
inválida. Se usan cinco claves de bandas, con parámetros coincidentes en inglés/
español; se eliminan las tres claves del formato de distancia individual.
Esto no ejecuta Kenshi ni verifica NVDA, la proyección del motor o su teclado.

La revisión breve pasó **81 comprobaciones actualizadas sin fallos**, conservando
la clasificación en bandas, filtros, cola y auditoría, y verificando las nuevas
frases sin metros en inglés/español, antes de añadir Very near. Las claves de bandas son únicas y sus
parámetros coinciden en ambos idiomas.

La ampliación a Very near pasó **134 comprobaciones sin fallos**: 89 del resumen
y 45 de configuración con las mismas implementaciones reales y las fronteras del
juego simuladas. Incluyen 20 dentro/21 fuera, las quince combinaciones de banda y
columna, omisión de bandas vacías, textos breves bilingües y conservación de límites
anteriores incluso si Near ya era 20 m o menos. Las cinco claves de banda son únicas
y conservan los mismos parámetros en inglés/español.

Compilación Release x64 v100 con /W4 /WX, sin errores ni avisos. Instalada mediante
`tools/dev-install.ps1`; DLL y traducción española idénticas por SHA-256. El CFG del
jugador, `sonar-settings.cfg`, `Plugins_x64.cfg`, `data/mods.cfg` y `RE_Kenshi.ini`
conservan sus hashes anteriores a la instalación.

El jugador confirma que funciona bien con los cinco rangos y solicita el commit.
Esta validación general no documenta por separado todos los casos de la lista de
prueba: cobre contra sonar, atacantes y asentamientos, giro/inclinación/zoom,
categorías detalladas/no detalladas, límites, pisos y cancelación. No se atribuyen
esas comprobaciones específicas a su confirmación.

### Fin: resumen de seis sectores de pantalla (7 sep 2026)

Implementado, pendiente de verificación auditiva. Fin cuenta personas, objetos y
asentamientos descubiertos en seis zonas iguales: mitad superior («Fondo») e inferior
(«Primer plano»), cada una dividida en izquierda, centro y derecha. Se proyecta la
posición de cada entidad con las mismas matrices y origen flotante que el cursor;
no se leen las posiciones de las etiquetas. Los límites pertenecen al centro/derecha
y al primer plano, respectivamente, para que cada entidad tenga una sola casilla.

Una única intervención, sin nombres ni distancias individuales y sin sectores vacíos.
Los animales cuentan aparte cuando `Character::isAnimal` los identifica, para no
anunciar una cabra como persona.
El seleccionado se excluye. Dos personas del mismo nombre cuentan como dos; la
deduplicación es por identidad durante la consulta. Además de personajes y edificios
filtrados, se consultan objetos sueltos, armas, armaduras y contenedores. Se excluyen
entidades cercanas que el juego marca ocultas. Los asentamientos se cuentan por su
centro sobre el suelo, solo si tienen nombre descubierto, sin enumerar ese nombre.

Se conservan los radios: sonar alrededor del cursor y asentamientos alrededor del
personaje. Si una consulta alcanza su tope o faltan datos de asentamientos, se avisa
«Recuento parcial». Los antiguos topes de nombres `explorer_view_max` y
`explorer_landmark_max` dejan de limitar esta respuesta. Las zonas son posiciones en
pantalla, no direcciones respecto al cuerpo del personaje. No se promete oclusión:
estar en el frustum y no estar marcado oculto no prueba que no haya una pared delante.
El log conserva identidad legible, categoría, sector y frase final para contrastarlo
con capturas. Probar el bar con cambios de cámara, una zona vacía, varias personas del
mismo nombre y un exterior con asentamientos antes de darlo por verificado.

### Corrección: impacto, oclusión y punto desconocido (7 sep 2026)

Implementado, pendiente de verificación auditiva. El explorador deja de convertir
un impacto fuera de la tolerancia en «terreno despejado». Conserva cuatro resultados:
objeto junto al cursor, suelo detectado, vista tapada y punto desconocido. Un impacto
fuera de tolerancia y hacia la cámara dice «Vista tapada»; uno más allá del cursor,
una traza sin impacto, abortada o inválida dice «Punto desconocido», tras los reintentos
existentes. Sin apuntado de ratón tampoco se afirma suelo. La proyección rechaza
explícitamente los puntos detrás de la cámara (`clipW` negativa).

El suelo exige un impacto dentro de tolerancia, sin objeto asociado y con normal
hacia arriba; un objeto que no se resuelve no se convierte en suelo. Se dice el
material y el nivel, o «Suelo, nivel…» si falta el material, sin afirmar espacio libre
ni ruta transitable. «Cerca» y la posición conservan su sitio en la misma intervención;
no se añaden mensajes separados. La oclusión no nombra su objeto como foco del cursor.

La diferencia de profundidad se obtiene de la tercera fila de la matriz de vista,
aplicada al vector impacto menos cursor: no necesita trasladar el origen flotante.
El log registra esa diferencia, distancia al cursor, normal vertical y resultado.
Queda por contrastar en juego suelo, objeto, pared/techo interpuesto, impacto más allá
del punto y fallo de traza; en particular, comprobar la normal física y el signo de
profundidad contra las capturas antes de dar este cambio por verificado.

### Lo que se escribió

`Explorer`, módulo nuevo, y dos módulos extraídos del sonar sin cambiarles una
coma de comportamiento: `Bearings` —reloj, rosa de los vientos, distancia en
metros y la coletilla hablada de una fila— y `World` —el juicio sobre edificios
y los nombres de yacimientos—. El cursor son **tres floats y un piso**, no un
`Ogre::Vector3`, y esta vez el motivo se midió desde el otro lado: `Vector3` está
declarado `dllimport` en estas cabeceras y `OgreMain` no está entre las
bibliotecas que enlaza el plugin, así que **ni siquiera su constructor inline de
tres floats resuelve**. El que sí vale es pedirle uno al juego y sobrescribirle
los tres campos, que es lo que hace `Cursor()`.

Las teclas van al mapa de juego por su propia tecla (`alt+e`) y reutilizan las
del menú para lo demás —flechas, inicio, fin, páginas, retroceso—, con una
salvedad que hay que recordar: se leen con `Keys::Of(code, false)` y las
mayúsculas se miran aparte, porque `Of` convierte un «siguiente» con mayúsculas
en «anterior» y aquí mayúsculas es solo un paso más largo.

La cámara **se devuelve como se encontró**: se guardan su centro y a quién estaba
siguiendo, se para el seguimiento mientras dura y se restaura al cerrar. Mover la
cámara es una acción visible que el jugador no pidió, y dejársela movida sería
cambiarle el juego a espaldas suyas. El mundo queda en pausa mientras está
abierto, como las otras dos listas, y los pisos se cambian con página arriba y
abajo: se le pide el piso al juego con `setCurrentFloor` y se **relee** con
`getCurrentFloor` antes de decirlo, porque un piso anunciado que el juego no
aceptó es una mentira que el jugador no puede comprobar.

La cámara se lleva con `CameraClass::teleport`, no con
`PlayerInterface::focusCamera`: este último solo fija el destino de una transición
suave, y la prueba mostró que esa transición no avanza con el mundo pausado. La misma
operación inmediata devuelve el centro guardado al cerrar; no cambia orientación ni
zoom.

### Correcciones de navegación tras la primera prueba (3 sep 2026)

La prueba descubrió que `Goal: Move order` podía quedarse activo a ocho metros de un
objeto suelto. También descubrió un fallo independiente: mover el cursor cambiaba X y
Z, pero conservaba la Y del personaje, y cambiar de piso solo cambiaba el número que
se decía. Las dos cosas quedan corregidas en un módulo compartido, `Navigation`:

- cada paso y cada cambio de piso recalculan Y con `UtilityT::getFloorHeight`;
- cada posición del cursor dice además el nivel de elevación del terreno,
  redondeado a metros desde la Y que acaba de devolver el juego;
- cada destino lleva el edificio interior que Kenshi espera y se consulta con
  `Character::pathExists` antes de emitirlo;
- para un objeto suelto se conserva su `getPositionForWaypoint`, pero `MOVE` recibe
  un `hand` nulo para que no vuelva a perseguir la coordenada física del objeto, que
  puede quedar sobre una mesa o dentro de su colisión;
- al cerrar la lista continúa un monitor ligero: anuncia llegada dentro del margen
  configurable y anuncia bloqueo si Kenshi marca `pathFailed`, o si el objetivo actual
  sigue siendo `MOVE_CUS_ORDERED` pero no hay progreso tras la espera. Otros objetivos
  urgentes, como combate o curación, suspenden ese reloj en vez de producir un falso
  bloqueo; `isProbablyStuck` se registra como diagnóstico adicional;
- R llama al stop de movimiento del juego y dice que lo ha cancelado.

Tras probarlo de oído, un metro resultó demasiado corto y el punto de equilibrio quedó
en **cuatro metros** para el paso normal y **doce** para el largo: conservaba precisión
en una pendiente sin hacer laborioso cruzar terreno despejado.

Eso valía mientras el cursor solo sabía decir terreno, donde un paso que no cambiaba
nada audible era una pulsación desperdiciada. Con el rayo nombrando lo que hay en el
punto, la medida cambia de criterio: un paso tiene que poder **caer encima** de algo, y
una persona o un barril miden alrededor de un metro. Vuelven a **un metro** el paso
normal y **cuatro** el largo, y el par anterior se queda a una línea del `.cfg` para
quien cruce más campo del que registra.

No se usa `NavMesh::getClosestPoint`: la cabecera pública `NavMesh.h` distribuida por
KenshiLib contiene nombres dependientes sin `typename` y no compila con el toolset
v100 obligatorio. La comprobación se queda deliberadamente en la API de `Character`,
sin parchear una dependencia ni enlazar contra una implementación privada.

La proyección, el centro inmediato de cámara, el terreno vacío y ahora también el
caso positivo están verificados en juego: la sesión que midió el argumento ignorado
también registró `Camp Bed` a dos unidades del punto apuntado —dos centímetros—, y
ciento cincuenta aciertos más entre `Defensive Wall IV`, `Bughouse`, `Market Stall A`
y otros, sin ningún rechazo de tolerancia en esa sesión. **Falta oír la respuesta
«desconocido»**, que es código nuevo sin estrenar de oído: forzar una traza abortada o
una proyección fuera de encuadre —con una ráfaga de flechas rápida cerca del borde de
la pantalla se consiguió antes sin buscarlo— y confirmar que el reintento calla los
fotogramas que sí contestan y que el aviso explícito solo llega tras agotarlos. Que
`contextMenu.orders` siga vacío decidirá aparte si la tabla de órdenes de
`Sonar.cpp` puede empezar a jubilarse.


**P2-3c bis · La caja alrededor del cursor — ESCRITA, pendiente de verificar de oído
(4 sep 2026).** El rayo tiene un límite que no es de puntería y no se arregla afinando
nada: **se para en lo primero sólido** entre la cámara y el punto. Una viga caída
atravesada en una chabola tapa a todos los que hay detrás, y una prueba de juego con
cinco personas parcialmente visibles no anunció a ninguna.

Así que el explorador pregunta además **qué ocupa una caja** alrededor del cursor, con
`getCharactersWithinSphere` y `getObjectsWithinSphere` —los mismos del sonar, con otro
centro—. Una consulta de volumen no sabe nada de línea de visión, que es la misma
propiedad por la que el sonar oye a través de las paredes.

Es una **caja y no la esfera** que acepta la consulta, porque ancho y alto responden a
preguntas distintas: tres metros a lo ancho es «qué pisa este sitio», los dos de alto
son los que alcanzan a quien está sobre la viga, la pasarela o la tarima. Se pide una
esfera que contenga la caja y las esquinas se descartan en el mod.

Esto ya existió una vez y se retiró en desgracia —la proximidad de cuatro metros que
decía «Camp Bed» sobre suelo vacío—, y las tres diferencias son las que lo hacen
defendible ahora. Era **plana**, y por eso cazaba algo del suelo con el cursor en otro
plano vertical. Eran **cuatro metros**. Y sobre todo **afirmaba en singular**: decía
«aquí hay un Camp Bed» a partir de una prueba que solo sostenía «cerca hay un Camp
Bed». Ahora va en **cláusula propia** —«Cerca: …»—, con la distancia y la altura de cada
cosa, que es lo que convierte la afirmación en un informe. Y esas distancias son además
lo que la hace útil: barrer hacia alguien lee tres metros, dos, uno, que es un rumbo que
se puede seguir.

Dos correcciones de la primera prueba. La consulta **no excluye al personaje
seleccionado** aunque el argumento lo parezca —el sonar lo descarta a mano por su
cuenta—, y el mod se anunció a sí mismo diez veces. Y los «duplicados» no lo eran:
Kenshi le da **un solo nombre a todos sus genéricos**, así que dos matones distintos
suenan igual; inicialmente se decía el más cercano de cada nombre y se contaban
los demás.

**8 sep 2026: lectura completa de Cerca, aceptada por el jugador.** A petición
del jugador, cada objeto detectado se anuncia por separado, por distancia, aunque
comparta nombre con otros. Se retiran la agrupación por nombre, «and N more» y el
tope de frases. Si una consulta de personajes u objetos llena su capacidad, se
repite con más capacidad antes de filtrar, para no perder candidatos. El ajuste
antiguo `explorer_nearby_max = 0` sigue apagando Cerca; cualquier valor positivo
permite la lista completa. Se mantienen radio, altura, piso, filtros e identidad:
el personaje seleccionado y lo ya nombrado por el rayo no se repiten.
Comprobar con NVDA varios personajes y taburetes del mismo nombre, más de tres
nombres distintos, distancias y alturas individuales, un lugar vacío y repetición
con F1. Confirmar también una zona densa que llene la consulta inicial.
Compilación Release x64 con v100 correcta: cero errores y cero advertencias.
Instalado mediante `tools/dev-install.ps1`; la DLL instalada coincide por SHA-256
con la compilada. El jugador da por bueno el cambio y autoriza el commit.

De la misma prueba salió el orden: **las cosas antes que el suelo**. La línea abría con
«terreno despejado, nivel N» y gastaba sus primeras palabras en lo menos útil que sabía.
Ahora va cámara → lo que el rayo tocó → lo que hay cerca → el terreno, el nivel, el
reloj y la distancia. El contexto no se pierde, se mueve.

**P2-3d · La cámara como instrumento — ESCRITA, pendiente de verificar de oído
(4 sep 2026).** Alt y las flechas giran e inclinan, Alt con más o menos acerca y aleja,
**Alt+Z** dice rumbo, elevación y distancia, y Alt+1/2/3 son preajustes con nombre.

No es una vista para quien no ve. Es que **todas las horas del reloj se miden desde el
rumbo de la cámara** —`Navigation::ReadView` lo saca de `getFacingDirection` y el sonar
y el explorador contestan con él—, y ese rumbo lo fijaba lo último que hubiera movido la
cámara, sin forma de leerlo ni de cambiarlo. Y pesa dos veces dentro del explorador,
porque el rayo sale **de la cámara** a través del cursor: la cámara decide la oclusión,
la puntería y el encuadre. Alt+Z es la tecla que convierte el marco de referencia en algo
comprobable.

El giro salta **de viento en viento**: el mod lee el teclado por flancos y no hay
autorrepetición, pero sobre todo un rumbo que siempre cae sobre un viento es un rumbo
que `Bearings` nombra exacto. Los preajustes son **tres instrumentos**: cenital no tiene
nada entre la cámara y el suelo, así que el rayo es fiable; rasante se para a la altura
de la cabeza, que es «qué me tapa el paso».

**Y `CameraClass` mintió en casi todo lo que su cabecera sugería**, medido el 4 sep:

- `getFacingDirection()` devuelve la dirección **aplanada** —`y` salió 0 en 105 medidas
  de una cámara visiblemente picada—, así que la elevación se lee de la tercera fila de
  `getViewMatrix()`.
- `yaw` y `pitch` leen 0 antes y después de `rotate()`.
- El **guiñado** va por `rotate()` + `rotationUpdate()` y es **síncrono**: 15,17 unidades
  de campo por grado, ni radianes ni grados.
- El **pitch** va por `rotate()` + `update()` y es **asíncrono**: `rotate()` solo acumula.

Esa asimetría costó un accidente que explica la forma del código. Un bucle que empuja y
mide dentro de la misma llamada leía «no se movió» mientras apilaba deuda invisible;
veintiséis pulsaciones se apilaron, un `update()` las descargó juntas, la cámara voló de
−30° a **+12°** contra el techo de Kenshi, y el bucle **midió su escala durante esa
carrera** y le salió el signo cambiado. Las 107 pulsaciones siguientes empujaron contra
el techo sin poder bajar. De ahí las tres reglas: el pitch es un **controlador por
fotogramas** y no un bucle, amortiguado y topado **en grados y no en unidades de campo**;
**guarda de signo** en los dos ejes, porque una magnitud mala cuesta fotogramas y un
signo malo cuesta el mando; y **nada se anuncia de lo pedido, solo de lo medido**, y
nunca antes de que la cámara pare. El rango real de Kenshi resultó ser de unos **−68° a
+12°**, así que el escalón cenital está en −66 y no en −85.

**La escala del mundo estaba diez veces mal (4 sep 2026).** `sonar_units_per_metre`
valía **100** desde el primer día y su propio comentario lo declaraba una convención
adivinada. Vale **10**. Todo lo que el mod decía sobre distancias era una décima parte de
la verdad, y el síntoma fue un jugador que no encontraba nunca a alguien situado «a un
metro al frente».

El ancla es `Character::getRadius()`, la única longitud de un barrido cuyo tamaño real se
conoce: **4 unidades** para un humano, que mide unos cuatro décimos de metro de hombro a
hombro. Tres lecturas del mismo barrido coinciden: el vecino de «un metro» estaba a 75
unidades; alguien «medio metro» por encima estaba 59 arriba, dos plantas, en un pueblo
que es ruinas con gente en los tejados; y las cabras y esclavistas que llenaban la lista
a «86 metros» estaban a 8600 unidades, el asentamiento de al lado, colados porque un
radio de cien metros pedía un kilómetro.

El arreglo es una línea y **cambia el significado de todos los ajustes en metros**, casi
siempre para bien: la tolerancia del foco del explorador eran 30 metros reales y ahora
son 3, que es lo que su comentario decía; el radio del sonar deja de ser un kilómetro; y
el tope de zoom sube a los 200 metros que Kenshi permite de verdad. La lección: **una
constante marcada como convención adivinada es una constante sin medir**, y las que
multiplican a todas las demás se miden primero.

**P2-3e · El sitio y el suelo — HECHO y verificado de oído (5 sep 2026).**
El explorador ya decía qué hay en un punto y a qué distancia; le faltaban las dos
preguntas que un punto responde por sí solo, sin que nada tenga que estar encima de él:
**de qué es el suelo** y **en qué sitio del mundo está**.

El suelo sale de `ZoneManager::getGroundType`, que **recibe la posición** —igual que
`getBiome`, y por eso las dos se pueden preguntar del cursor y no del jugador—. Es la
misma clasificación con la que Kenshi decide qué sonido hace una bota, y son nueve:
arena, hierba, hormigón, madera, metal, agua, lodo, nieve y tierra. El caso que lo
justifica es **el agua**: las otras ocho matizan «terreno despejado» y el agua lo
**contradice**. Y llega justo donde el explorador era más pobre, porque el rayo informa
de lo que *hay encima* y el suelo desnudo es precisamente el caso en el que no informa de
nada: la línea menos útil era también la más frecuente. Un valor fuera del enum no se
traduce por el que le toque al lado, sino que se calla y se dice `explorer.empty` de
antes: un suelo que no se supo leer no puede sonar como uno que sí.

Queda **una medida abierta y anotada en el log**: `getGroundType` lleva tres sesiones
contestando «dirt» y solo «dirt», dentro del Hub, fuera de sus murallas y sobre la roca
de Swampfeeder Canyon. Puede ser honesto —la Border Zone es tierra casi entera, y esto es
una clasificación de pisadas y no una descripción del paisaje—, pero «puede ser honesto»
es exactamente lo que se dijo de `sonar_units_per_metre`. Así que cada lectura escribe
tipo, **índice de material crudo** y **nombre del sonido**: si el índice se mueve y el
tipo no, el detalle muere en el agrupamiento; si no se mueve ninguno, el suelo de verdad
es todo lo mismo.

El sitio son **el asentamiento y la región**, dichos con las palabras del sonar
(`sonar.in_town`, `sonar.region`) y en su orden, porque a alguien que ha aprendido «En
The Hub. Región Swampfeeder Canyon.» con Alt+A, una segunda forma de decir lo mismo solo
puede significar que las dos discrepan. Tres hallazgos, los tres del log del 5 sep:

- **La primera versión preguntaba al objeto que el rayo había tocado**, con el argumento
  razonable de que algo a dos metros del cursor avala un sitio de cientos. El razonamiento
  se sostiene y el resultado era inservible: el pueblo **parpadeaba con el rayo**. Un
  barrido de veinte a noventa metros dentro del Hub, sin salir nunca de él, dijo «The Hub»
  solo en los fotogramas en que el rayo cayó sobre una rampa de muralla, y calló en cada
  fotograma de tierra de por medio. La pregunta del jugador es «en qué pueblo está este
  sitio», y una respuesta que depende de si había algo plantado ahí contesta a otra.
  Ahora se le pregunta **al punto**, con `TownList::getNearestWithinItsRadius`; la vía del
  objeto se conserva como respaldo y como segunda opinión en el log.
- **Kenshi contesta «ningún asentamiento» con un asentamiento.** `TownList` guarda un
  pueblo nulo —volvió llamado «Nowhere», radio 125 metros, a cuatro kilómetros y medio del
  cursor— y lo entrega en vez de un puntero nulo. Tomarle el nombre en serio hizo decir
  «En Nowhere» treinta y seis veces en una sesión. Se descarta **por identidad**, contra
  `getNullTown()` y no contra ese nombre, que es texto del FCS y en otro idioma será otro.
- **El radio de un pueblo es todo lo que reclama, no lo que ocupa.** El del Hub son 2500
  unidades, doscientos cincuenta metros, y por eso el cursor se creía dentro del Hub a
  doscientos treinta y cuatro metros, muy pasadas unas murallas que el mismo barrido
  acababa de nombrar. La llamada no mentía: la pregunta era demasiado ancha.
  `withinBordersRange` resultó ser **ese mismo radio con un dial**: a x0,5 basculó entre
  125 y 129 metros, la mitad exacta. El cuarto por defecto está **medido**, no elegido —las
  once murallas que el rayo tocó estaban entre 370 y 544 unidades del centro, y un cuarto
  de 2500 son 625—, pero es un pueblo y once muestras, y por eso es
  `explorer_town_borders_percent` y no una constante.

Y el sitio **se dice solo cuando cambia**, que es el ajuste que convierte el mismo dato en
otra cosa. Un paso es un metro y un pueblo mide cientos, así que repetirlo en cada línea lo
volvería la parte que nadie oye, y encima empujaría hacia el final el reloj y la distancia.
Dicho al cambiar, el silencio significa «sigues donde estabas» y oír una región significa
**acabas de cruzar una frontera**, que es un dato que un jugador ciego no tenía forma
alguna de conocer. Salir de un pueblo se dice también, y con nombre propio
(`explorer.out_of_town`, «Fuera de The Hub»), porque callar es lo que ya suena cuando nada
ha cambiado. `explorer_repeat_location` apaga el ahorro.

De ahí sale la tecla: **Z suelta**, junto a la Alt+Z de la cámara, y el par es la
mnemotecnia —Alt+Z dice dónde está la **cámara**, Z dice dónde estás en el **mundo**—. Un
ahorro está bien para un barrido y mal para una pregunta, y sin esta tecla la única forma
de preguntar era cerrar el explorador y volver a abrirlo, que devuelve el cursor al
personaje y tira el sitio que se estaba examinando. No dispara rayo ni mueve nada, contesta
en corto —el sitio y solo el sitio— y sobre terreno abierto donde no consta pueblo **no se
inventa uno**: no cae al del jugador, que sería afirmar algo de un punto que no se ha
medido. Fuera del explorador es inerte, y `Hud` la deja pasar sin escribir en el log por lo
mismo que las dos del sonar, con más motivo por ser una letra suelta.

Dos detalles de estado que costaron su cuidado. Lo **dicho** y lo **sabido** se guardan
aparte: el ahorro es sobre palabras y la tecla necesita hechos. Y ni el pueblo ni la región
se apuntan como «vacíos» cuando no se han podido leer, porque «aquí no hay pueblo» y «no se
pudo preguntar» son cosas distintas —la misma distinción que `explorer.unknown` hace con el
rayo—: confundirlas haría anunciar la región siguiente como una frontera que nadie cruzó.
El pueblo se guarda por su **nombre** y no por el objeto que lo avaló, porque un
`RootObject*` guardado entre fotogramas es un puntero a un mundo que sigue vivo y aquí
fuera no hay `IUnlinkWidget` que avise de una muerte.

**Y `pathExists` no soporta el peso que se le puso (5 sep 2026).** La comprobación previa
de ruta pasa a ser **advertencia y no rechazo** —`movement_check_path`, apagado—. El log de
una sesión: la primera orden contestó ruta sí, el personaje anduvo y llegó, y **todas** las
posteriores contestaron ruta no, incluida una a **tres metros** y otra a seis, sobre tierra
abierta y sin nada de por medio. Una comprobación que acierta una vez por sesión y luego lo
rechaza todo no es una comprobación: es una puerta que se cierra por dentro. El porqué no
está establecido; la sospecha —escrita como tal en el código— es la pausa, que el navmesh
corre en su hilo y que `NavMesh::pathExists` devuelve un `int` donde
`Character::pathExists` devuelve un `bool`, que es la forma de una respuesta de tres
estados aplastada a dos con el «aún no sé» cayendo del lado del no. No se pierde nada:
`Navigation::Tick` ya vigila al personaje y anuncia el bloqueo desde lo que **hace**, que es
una medida y no una predicción. Y de los dos fallos posibles, el falso «no hay ruta» es el
peor, porque rechaza una orden que el juego habría cumplido y lo dice con voz de certeza.

**Avisos de avance escritos, pendientes de verificar de oído (6 sep 2026).** Las órdenes
de caminar del sonar y del explorador dicen los metros restantes al quedar el 75 %, el
50 % y el 25 % de la distancia horizontal inicial al destino. Cada umbral se consume una
vez por orden, aunque el camino se aleje y vuelva a acercarse. Si un fotograma cruza
varios, solo se dice una medida actual; llegada y bloqueo tienen prioridad. Cancelar,
cargar partida o dar otra orden reinicia el seguimiento. La voz usa la cola de eventos
y `L10n`: «50 metres left» / «Quedan 50 metros». No estima la longitud de la ruta.

**Controles de escuadra escritos, con revisión auditiva parcial (6 sep 2026).**
W y Mayús+W pulsan las flechas de velocidad de `OrdersPanel`; E pulsa su botón de
sigilo. Mayús+A abre una lista `Modal`/`Ring` con pasivo, mantener posición, a distancia,
bloquear, trabajos y provocar. Intro pulsa el botón correspondiente y vuelve a leer el
estado del HUD; retroceso restaura la pausa anterior. No se guarda ningún widget entre
fotogramas. El SDK llama `chaseCheckBox` al botón que `Kenshi_MainPanel.layout` etiqueta
JOBS: las palabras se leen del botón y no se deducen de ese nombre. Los cambios afectan
a la selección mediante los callbacks del juego; el estado leído es el del personaje
principal seleccionado. Las cuatro teclas nuevas tienen ajustes `key_*` y valores por
defecto internos, por lo que no hay que sobrescribir la configuración instalada.

El sonar ofrece Seguir (`FOLLOW_PLAYER_ORDER`) y Guardaespaldas (`BODYGUARD`) en aliados
y neutrales en pie; al emitir una orden contextual descarta el seguimiento del antiguo
destino. D lee también edificios, recursos y personajes desde su campo FCS `description`
si existe. Para objetos, `Descriptions` comparte con el inventario los constructores
virtuales de tooltip del juego. La ausencia se anuncia sin inventar una descripción.

La sesión de las 19:29–19:35 y la confirmación del jugador corroboran los cuatro modos
de velocidad —ocho cambios, coincidiendo el estado con el icono—, activar y desactivar
sigilo, las descripciones de objetos y la navegación y cierre del menú de comportamientos.
Seguir y Guardaespaldas aparecen y se leen. El log no registra alternancias de los seis
comportamientos, ejecución de esas dos órdenes ni desplazamientos para verificar los
umbrales de distancia; esos casos quedan pendientes. No se observaron errores del mod.

**Corrección: Fin no veía las ciudades, y el motivo no era la visibilidad (6 sep 2026).**
Con The Hub en pantalla a doscientos metros, la tecla contestaba «2 cosas a la vista:
Leaf, Iron Resource». El log tiene las dos mitades de la prueba a veintitrés segundos de
distancia:

- **09:06:19**, cursor a **80 metros** del personaje empujado hacia el pueblo: *29 cosas a
  la vista*, con Longhouse a 131 metros, Camp Bed a 134, Outhouse a 134, Jakku a 138,
  Campfire a 139 y Small Shack a 140. Eso **es** The Hub.
- **09:06:42**, cursor a **60 metros** en dirección contraria: *2 cosas a la vista*.

La causa está en `SpeakView`: la esfera se centra en **el cursor** con radio
`sonar_radius_metres` (cien metros). La Longhouse está a 131 metros del personaje; con el
cursor a 80 metros en esa dirección queda a unos 51 del cursor —dentro—, y con el cursor a
60 en dirección contraria queda a unos 191 —fuera—. Pulsar Fin «desde el personaje» centra
la esfera en el personaje, y el pueblo a 130-240 metros **nunca fue candidato**.

Tres defectos, no uno. **La esfera sigue al cursor mientras las distancias se dicen desde
el personaje**, así que la respuesta se mueve y nada de lo hablado lo delata —de ahí un
«131 metros» salido de un barrido de cien, que parece imposible y no lo es—. **El radio es
el del vecindario para una pregunta sobre el horizonte.** Y **solo se nombran edificios
interactuables**, así que las murallas y las torres se caen: oyes el retrete de dentro y
nunca la muralla, que es justo lo que se ve desde doscientos metros. El filtro estaba del
revés para encontrar una ciudad.

El arreglo son los **hitos**, exentos del radio del vecindario —la misma regla que el
sonar aplica a la escuadra propia—: `TownList::getAllTowns`, filtrados por el frustum de la
cámara y por `explorer_landmark_radius_metres`, y **al final**, detrás de la lista
cercana. Ese orden se decidió oyéndolo del revés: con el hito delante, el pueblo —que es
justo lo que **no** cambia entre dos pulsaciones— obliga a repetir quince sílabas antes
de llegar a lo que se movió. El fondo va al final, donde se puede pisar. Y **el personaje
seleccionado se cae de la lista**, como en el sonar: todos los rumbos se miden desde él,
así que nombrarlo gastaba la primera cláusula en decir que estás donde estás. Solo lo
descubierto (`getKnownName`), el pueblo nulo fuera por identidad, y los pisos a cero
porque una ciudad contesta planta cero y la resta pondría «dos pisos abajo» sobre un
pueblo entero. El barrido cercano escribe ahora su centro y su radio en el log.

**Y queda una medición abierta con instrumento puesto (6 sep 2026): el punto que se
pregunta por un pueblo.** `isVisible` prueba **un punto** contra el frustum, así que la
respuesta depende entera de cuál se le pase, y un pueblo no es una cosa con altura: es un
sitio. La primera versión pasó la posición cruda y se calló justo en el caso para el que
se escribió —a ciento treinta metros del Hub, con la cámara encima, el barrido cercano
nombró su Longhouse, su Outhouse y su Small Shack, **las tres pasando esa misma prueba**,
mientras el pueblo contestaba «no está a la vista»—. Que unos edificios treinta metros más
cerca se vean y el sitio donde están no, no es algo que un frustum pueda decir: el punto
estaba mal, no la prueba. Ahora se pregunta por **el suelo bajo el centro** con
`Navigation::PutOnFloor`, que es correcto sea cual sea la altura cruda —si ya era la del
terreno no cambia nada—, y el log escribe las dos alturas para que la próxima sesión diga
cuál era.

Y queda escrito lo que `isVisible` **no** es: frustum, no oclusión. Un edificio detrás de
una colina la pasa, así que la cabecera prometía más de lo que entrega.

**El paso corto del explorador sube de uno a tres metros**, por uso: a un metro, cruzar el
suelo vacío entre dos cosas que merecen mirarse cuesta decenas de pulsaciones, y cada una
gasta una frase hablada.

**P2-7a · El vigía — escrito y sin verificar de oído (5 sep 2026).** Todo lo anterior
del mod es *pull*: el sonar, el explorador, las consultas del HUD, la cámara. El jugador
pregunta y el mod contesta. **Kenshi es un juego push** —un bandido se acerca, te muerde,
te desangras y te caes— y hasta este módulo nada de eso llegaba en el momento en que
ocurría. La única excepción era `Journal`, que solo lleva lo que Kenshi decide escribir en
su propio registro, y Kenshi casi nada de esto lo escribe ahí.

El módulo `Watcher` mira a los tuyos en cada fotograma del HUD y dice los **cambios**. Un
evento tiene **tres destinos**, y separarlos es lo que lo hace usable:

- **La voz**, canal en cola, solo lo que pasa los filtros.
- **El historial de `Journal`**, siempre y entero, que es lo que Alt+D repasa. Va al
  **mismo** historial que las líneas de Kenshi, no a uno nuevo: las dos cosas contestan
  «qué acaba de pasar», se intercalan en el tiempo, y dos listas obligarían a adivinar en
  cuál está lo que uno se perdió. De ahí `Journal::Note`, que registra y **no** habla: la
  decisión de hablar es del que vigila, porque vigilar una escuadra entera significa poder
  registrar diez cosas y decir tres.
- **El log del mod**, con los números crudos detrás de cada frase.

Apagar la voz cuesta la interrupción, nunca la información. Por eso son dos ajustes.

**Las cuatro reglas, y cada una es el fallo que tendría la versión obvia:**

- **Flancos, nunca estados.** Hablar de una condición en vez de una transición es decir
  «sangrando» sesenta veces por segundo.
- **La primera lectura de alguien es la línea base.** Cargar una partida con un compañero
  ya inconsciente no puede anunciarlo como si acabara de ocurrir, y quien entra en la
  escuadra a mitad de campaña está como esté.
- **Un cambio tiene que sostenerse antes de contar** (`watch_settle_ms`, segundo y medio).
  El modo combate de Kenshi parpadea alrededor de una pelea, y un vigía sin reposo
  convierte ese parpadeo en voz. **La muerte es la excepción** y se dice al instante: no
  puede parpadear y es lo único que no puede esperar.
- **La voz tiene presupuesto; el registro no.** Diez personas entrando en combate son diez
  frases y veinte segundos durante los cuales la pelea sigue sin el jugador. Se dicen las
  más graves, se registra todo, y la tanda **acaba diciendo cuántas se guardaron**: el
  silencio sobre un aviso retenido no se distingue de que no haya pasado nada, que es
  justo lo que este módulo existe para arreglar.

**Los juicios los pone el juego, no el mod.** `isInCombatMode`, `isUnconcious`, `isDown`,
`isProbablyDying`, `isInBloodlossTrauma`, `isReallyHungry`, `isCrippled` e `isDead` son
opiniones de Kenshi, y usarlas significa que el mod no puede discrepar con el juego sobre
si alguien está en apuros. `isDown` se lee como «en el suelo pero consciente», restando
`isUnconcious`, o un solo derribo daría dos frases sobre el mismo cuerpo.

**Lo único numérico es la sangre, y va como porcentaje de `getMaxBlood()`.** Una razón, no
un valor crudo: `getMaxBlood` es la escala del propio juego para ese personaje, así que el
porcentaje no descansa sobre ninguna unidad que alguien tuviera que adivinar. Es la
lección de `sonar_units_per_metre` aplicada **antes** y no después. Solo se dicen los
cruces hacia abajo; curarse libera la banda en silencio para que volver a sangrar vuelva a
ser noticia.

**Y el hambre es la medición que queda a medias, con la mitad ya cerrada (6 sep 2026).**
`MedicalSystem::hunger` es un float público cuya unidad no documenta nada, así que el
hambre se anuncia con `isReallyHungry()` —el juicio del juego— y el valor crudo va al log
cada medio minuto, solo del personaje seleccionado (`watch_vitals_log_seconds`).

**La escala está medida: el número del HUD es `hunger × 100`.** Dos sesiones de lecturas
contra dos capturas de pantalla: `2.999` con 299 en pantalla, y `2.990` con 298 un rato
después. **El umbral no.** `isReallyHungry` sigue en `no` a 2,99 y el ritmo dice por qué
no se va a ver por casualidad: cayó 0,009 en 37 minutos de juego, que son unos **35 puntos
de HUD por día**, y desde 299 son ocho días hasta el fondo. Cazar ese flanco exige dejar
correr el mundo a velocidad máxima varios días de juego, a propósito.

**Y esa primera traza falló por el instrumento, que es la lección que vale más que el
dato.** La línea castaba los floats a `long long` y escribió `hunger 2, overall health 0`
sobre un personaje que la pantalla mostraba a 299 de hambre y sano entero: un valor por
debajo de uno se trunca a nada y una escala de centésimas se trunca a su primera cifra, y
las dos vuelven con aspecto de lectura y no de destrozo. De ahí `Text::Decimal`. Una traza
que solo sobrevive cuando el número es grande no es una medición, y este proyecto decide
umbrales midiendo.

**La sangre confirmó de paso por qué va como razón**: `blood 75.750 of 75.750`. El «Blood
75» del HUD es el valor crudo, `floor(75,75)`, con el personaje **lleno**. Un umbral del
75 % puesto contra ese número habría anunciado «al 75 por ciento de sangre» desde el
primer segundo de cada partida, para siempre.

**Los hostiles se barren en un temporizador**, no cada fotograma, porque es una consulta al
mundo y no la lectura de un campo. Una tanda es **una frase** —«tres hostiles acercándose,
Dust Bandit, a las 2, 30 metros»— y no una por bandido, con Alt+A a una tecla para el
resto. Quien ya fue anunciado conserva su sitio hasta estar **vez y media** el radio de
distancia, que es lo que impide que una patrulla paseando el borde se anuncie sin parar.
Los caídos no cuentan como llegada: están en el sonar para quien los quiera, y anunciarlos
convertiría cada paseo por un campo de batalla en un goteo de avisos. **La limitación está
escrita**: se barre alrededor del personaje **seleccionado** y los rumbos se dan desde él,
así que una base a la que se acercan mientras el jugador está en otro sitio **no está
cubierta** todavía.

**Y un guardia de una línea hace de puerta para todo:** con el mundo en pausa el vigía
calla. Eso cubre de una vez el sonar, el explorador y el registro abiertos —que pausan— y
la pausa del propio jugador, sin que ninguno de los tres tenga que saber que el vigía
existe. Los estados recordados se dejan intactos, así que lo que cambió con el mundo
parado sigue siendo noticia cuando vuelve a correr.

Quien desaparece de `getAllPlayerCharacters` se suelta **sin decir nada**: pudo morir, pero
también ser despedido, esclavizado o descargado con su trozo de mundo, y el mod no sabe
cuál de las cuatro. Adivinar en voz alta es peor que callar.

**P2-4 · Ampliar lo que se puede mandar.** El escalón que separaba *oír* el juego de
*jugarlo* lo subió P2-3: recoger, abrir, atacar y hablar ya se emiten con
`addOrderSelectedCharacters`. Lo que queda aquí es todo lo que se le fue quedando fuera,
y ninguna de las dos vías que este apartado proponía sirve —ambas medidas y anotadas
arriba—, así que crece de otra manera:

- **Encolar órdenes.** Kenshi lo da manteniendo mayúsculas al dar una orden —«to add
  jobs, hold shift key when giving an order», lo dice su panel—, y aquí está sin
  reclamar: es el `addDontClear` de `addOrderSelectedCharacters`. Un jugador vidente lo
  tiene y uno ciego no.
- **Más órdenes en la tabla**, según se vayan echando en falta de oído. Se mantiene
  corta a propósito, no por falta de ganas.
- **Y el sitio donde deja de hacer falta la tabla es P2-3c**, porque con el puntero
  encima el juego entrega su propia lista y sus propias palabras.

**Filtro de «Talk to» (6 sep 2026), verificado de oído.**
El sonar ofrecía hablar a cualquier personaje consciente. Ahora exige además
`Character::hasDialogue()`, y vuelve a comprobarlo antes de enviar la orden.
El log registra si se ofrece o se omite. Esto filtra la disponibilidad de conversación;
no garantiza que la orden llegue a abrir una ventana ni implementa sus respuestas.

La consulta se eligió leyendo el ejecutable Steam 1.0.65 que trae RE_Kenshi, con su
tabla `RE_Kenshi/RVAs/Steam_1.0.65.br`: los RVA de las cabeceras corresponden a otra
build y no sirven para desensamblar esta directamente. En esa build, el manejo del
ratón llama a `Character::hasDialogue` en `0x7FACE4` antes de ofrecer la tarea 12.
El método (`0x67A170`) delega en `Dialogue::hasDialogue_Accurate` (`0x679FC0`),
que evalúa el evento 1, `EV_PLAYER_TALK_TO_ME`, sus condiciones y el caso de
`playerInterruptionDialog`. `hasDialogueEvent` solo comprueba que exista la lista:
no es el mismo juicio. El mod llama por KenshiLib, sin incorporar esos offsets.

El usuario confirmó el filtro el 6 sep. El log de las 11:08:32 muestra a Ninja Guard
con solo Go to y Attack, y la captura del barman muestra una conversación abierta.
Los nombres no son criterios del filtro.

**P2-5 · Diálogo: lectura y respuestas escritas, pendientes de verificar de oído
(6 sep 2026).** `Conversation` registra el constructor de `DialogueWindow` en el
cursor de MyGUI, con callbacks específicos de lectura y teclado. El cursor conserva
la prioridad de los cuadros de mensaje y su protección `IUnlinkWidget`.

Lee los captions del interlocutor, del mensaje y de `replyTexts`. Al abrir o cambiar
el contenido dice el mensaje y la primera respuesta en una sola emisión. Arriba y
abajo recorren respuestas; Intro llama a `activateResponse` con el índice original
(base cero, comprobado en el ejecutable). Inicio/Fin van a los extremos; F1 o 5 del
teclado numérico repiten el mensaje y la respuesta enfocada. No se sintetizan clics.

Los hooks de `setNPCText` y `setResponses` solo marcan una revisión: la lectura se
hace en el frame de UI, cuando el juego ya ha construido el contenido. Fuera de ese
frame se conservan copias de texto e índices, sin punteros a respuestas. Antes de
contestar se vuelve a leer; si cambió la pregunta, se anuncia y no se contesta por
accidente. Mantener Intro no encadena respuestas. El control de juego se retiene
mientras la ventana posee el cursor y se devuelve tras soltar la tecla de salida;
el HUD no interpreta las mismas pulsaciones como órdenes del mundo.

Prueba auditiva pendiente: hablar al barman, oír su pregunta y la primera opción,
recorrer ambas respuestas, repetir con F1, elegir «No, sorry» y volver al juego.
Reabrir y elegir «Let's do business» debe tomar la otra respuesta, aunque la ventana
de comercio estaba pendiente en esa prueba; el primer recorrido está descrito abajo.
Probar además mantener Intro y cambiar de programa.
El **texto largo por fragmentos** sigue pendiente; aquí se puede repetir completo.

**6 sep 2026 · Comercio: apertura, compras y lectura verificadas con NVDA.**
El log de las 20:35 confirma llegar a «Let's trade» por el diálogo accesible;
la captura muestra SKINS y BARMAN, con 1.000 y 8.843 cats. `Trade` detecta la
sesión de pago existente y abre dos listas, comprar y vender. Lee precios del
tooltip nativo y ejecuta una unidad con `InventoryGUI::RClickAutoTrade`, dejando
al juego dinero, espacio, stock agregado de tienda y restricciones. Retroceso
cierra la ventana nativa. Investigación, límites y prueba propuesta en
[comercio.md](comercio.md). La comparación inicial confundía el objeto auxiliar
`ShopTrader` con el personaje y provocaba aperturas/cierres continuos; se guarda
ahora el `hand` de `getCallbackCharacter()`. El log confirma compras de Greenfruit
y Dried Meat, con cantidades y ambos saldos coherentes. El jugador verificó además
descripción primero con D, saldos solo con Mayús+T y filas sin repetir comprar/vender.
Venta, rechazos, mochila y cierre conservan pendiente su prueba específica.

**P2-6 · Las ventanas grandes.** Inventario, estadísticas, escuadra, mapa. MyGUI otra
vez, pero con un problema nuevo: las rejillas de objetos se navegan en dos dimensiones,
no en una.

**6 sep 2026 · Traslado al inventario, soltar y equipar verificados de oído.**
Intro sobre una fila de I abre destinos y tirar la pila completa. Permite
desequipar al inventario principal, mover a bolsas y sacar sus contenidos, ahora
incluidos como secciones. Se comprueba capacidad y se devuelve cualquier resto al
origen. La prueba del jugador confirmó traslado al inventario y soltar tras
corregir la comparación del dueño. Se añade Equipar en las ranuras compatibles
y habilitadas, exigiendo desequipar antes si están ocupadas. El jugador confirmó
equipar y el log de las 20:17–20:18 muestra Iron Club en `back` y `hip`, y Rag
Loincloth en `legs`, con ambos objetos conservados y 4,4 de peso total.
Quedan por comprobar bolsas, pilas, falta de espacio y ranuras ocupadas.
El sonar ofrece Recoger también para `CONTAINER`. Investigación del código
nativo, límites y prueba auditiva en [inventario-movimiento.md](inventario-movimiento.md).

**6 sep 2026 · D para descripciones, verificado de oído.**
El log de las 17:16 prueba que los eventos de foco y movimiento, sobre la fila y
tres antecesores, no llenaban las descripciones. Además `Widgets::Scan` sustituye
su salida: concatenar cuatro llamadas sobre la misma lista conservaba solo la
última columna. `Sheet::ScanPanel` ahora añade cada resultado por separado.

La ficha consulta `CharacterStatsWindow::getStat(stat)->description`, el texto
nativo que alimenta la descripción, mediante su accesor exportado; no accede al
mapa estático que no enlaza ni lee `currentStatIdDescription` como si fuera prosa.
Las filas conservan el enum de la estadística y ya no guardan punteros MyGUI.
El inventario incorpora D y conserva un `hand` por objeto. Al pulsarlo resuelve
el objeto y pide `getTooltipData1` y `getTooltipData2`, con despacho virtual para
armas, armaduras y demás tipos. Se leen ambos paneles, sin mover objetos.
Los vectores conservan el asignador de Ogre; se enlaza `OgreMain_x64.lib` para
devolver su almacenamiento al mismo heap que lo reservó. No se distribuye ni
sustituye Ogre: es la DLL que ya carga Kenshi.

El usuario confirmó que funciona. El log de las 17:31–17:32 recoge las
descripciones de habilidades y los dos paneles de Iron Club y Rag Loincloth.

**6 sep 2026 · V para modificadores del HUD, verificado de oído.**
V deja de abrir `CharacterStatsWindow`: el panel que se buscaba es
`MainBarGUI::getDatapanel("ExtendedStatsText")`. La inspección del constructor
del ejecutable 1.0.68 confirmó esa clave, el nombre interno «Stats 2» y la
categoría 7; el código consulta `getCurrentCategory()` en vez de fijar el número.
Al abrir se pide `Character::getGUIData` para esa categoría, también con el panel
visual plegado. Se copian las etiquetas, los valores y las descripciones que
Kenshi genera, y la lista permanece congelada hasta cerrarla con V o retroceso.

El tooltip tampoco necesita hover: `ToolTip::setup` guarda en los widgets
`tooltip_type` y `tooltip_text`, o `tooltip_size` más los pares numerados desde
cero `tooltip_key_N` y `tooltip_val_N`. Se comprobó ese formato en el ejecutable
instalado. `Panels::ReadCurrent` lee esos textos de los widgets de cada fila y
los copia junto con sus valores; D lee la copia, sin conservar punteros. Los
tooltips de tipos distintos de texto o multilínea no se interpretan como texto.
El log registra categoría, número de filas, valores y descripciones completos.

La prueba de las 17:47 confirmó las seis filas y encontró las seis descripciones
vacías. El formato estaba identificado, pero se consultaba en el widget equivocado:
`DataPanelLine::setToolTipMainBar` elige `w2`, o `w1` si no existe, o el primer
widget adicional, y pasa a su `getClientWidget()` cuando lo tiene. El lector
ahora sigue exactamente esa selección antes de consultar los datos del tooltip.
La llamada se identificó resolviendo la tabla de importaciones del ejecutable;
no es `getParent()`. El log añade el widget elegido, el tipo y el tamaño del
tooltip. El usuario confirmó primero la lectura de valores y, después de esta
corrección, también el funcionamiento de D con NVDA.

Comprobaciones adicionales no confirmadas individualmente: recorrer ataque,
defensa y las demás filas y pulsar D en ellas. Repetir D después de cambiar de
fila, cerrar con V y con retroceso y comprobar que se restaura la pausa previa.
Probar con el panel visual plegado y con otro personaje seleccionado. C y sus
descripciones deben seguir funcionando igual.

**P2-7 · Eventos.** La mitad barata está hecha en P2-7a: el vigía lee los booleanos que
el juego ya calcula y el canal en cola por fin tiene tráfico. Lo que queda es el resto,
y es hook y no accesor: **daño por `MedicalSystem::HealthPartStatus::applyDamage`** —qué
miembro, cuánto, de quién—, el *message roller* y los encuentros de facción. El daño es
el que más cambia el combate: hoy el vigía dice que alguien se está desangrando, no que
acaba de recibir un tajo en el brazo izquierdo. El patrón de hook lo tiene probado
`Journal` sobre `ManagementScreen::addMessage`, con la misma cautela de hilos, y el
embudo de reparto —prioridad, presupuesto, `Journal::Note`— ya está escrito.

---

## 9. Convenciones que se heredan (no reinventar)

Salieron de bugs reales en Fear & Hunger 1, Graveyard Keeper y Battle Brothers. Las
cinco primeras **ya están implementadas** desde P0-4; están aquí como doctrina, no
como lista de tareas, y entre paréntesis va dónde vive cada una:

- **Dos canales de voz, nunca uno.** *Interrupt* (el último gana) para foco y
  navegación; **cola FIFO** (no se descarta nada) para eventos del juego. Un interrupt
  vacía la cola. Tratarlo todo igual fue el peor bug de F&H1.
  (`Speech::Interrupt` / `Speech::Queued`.)
- **De-duplicar en la capa de voz**, no en cada hook (ventana de 0,15 s). Dos fuentes
  independientes describirán el mismo evento en el mismo frame. (`dedupe_ms`.)
- **La capa de voz nunca tira el proceso**, y aquí importa el doble: estamos *dentro*
  del juego, un fallo nuestro es un crash del juego con la partida sin guardar. Todo
  pasa por un `Speech` único; si Tolk falla, degrada a silencio. (`Speech.cpp`, y
  además fuera de los hilos del juego: `Say()` encola y vuelve, nunca bloquea.)
- **`clean()` central antes de hablar**, en un solo sitio, nunca en el hook.
  (`Text::Clean`, llamado desde `Speech::Say` y desde ningún otro sitio.)
- **Leer el texto ya renderizado** (el `Caption` del widget MyGUI), no reconstruirlo
  desde claves de localización. Ir a los datos del FCS solo cuando el dato no esté en
  pantalla.
- **Ningún string hablado se hardcodea en un hook**: va a `L10n`, inglés por defecto,
  traducible. (`L10n::T` / `L10n::Format`, con `lang\<code>.lang`.)
- **Hookear el punto de embudo**, no pantalla a pantalla. Candidatos aquí: la creación
  de ventanas MyGUI y el sistema de mensajes/eventos del juego.
- **Toda constante afinable va a config** (rangos, cadencias, volúmenes, teclas).
  (`Config`, sobre `WalkingThroughTheBlack.cfg`.)

Y las dos específicas de este stack, que dicen los propios autores del SDK:

- **Usar el sistema de hooks de KenshiLib** (`KenshiLib::AddHook`), **nunca** MinHook
  ni Detours de terceros: el suyo está diseñado para que varios plugins hookeen la
  misma función sin pisarse.
- **No tocar MyGUI desde hilos que no sean el de UI.** La mayoría de sus funciones no
  son thread-safe y el resultado son cuelgues intermitentes. El ejemplo *Kill Button*
  enseña el patrón correcto: hookear el constructor de `TitleScreen` para crear la UI
  **sincrónicamente** en el hilo de UI del juego.

Y la que ordena las fases, escrita entera en §8c y en `CLAUDE.md`: **este mod lo dirige
y lo verifica un jugador ciego, así que no se puede alcanzar nada que el mod no haya
hecho alcanzable antes.** El orden del trabajo sale de la cadena percibir → desplazarse
→ apuntar → interactuar, no del valor por esfuerzo.

Idioma: **documentación en español**; lo que el mod **dice** al jugador, en **inglés por
defecto**, traducible por `L10n`. Commits **en inglés**, sin trailers de co-autoría.

---

## 10. Riesgos y preguntas abiertas

| # | Riesgo | Estado | Mitigación |
|---|---|---|---|
| 1 | RE_Kenshi *loose* no vale en 1.0.68: su instalador genera un ejecutable 1.0.65 aparte (**aditivo**: el `kenshi_x64.exe` original queda intacto) | **Resuelto — el §4.4 cambia** | Encadenar el instalador NSIS, nunca copiar archivos. Desinstalar solo con su propio *uninstall* |
| 1b | El instalador de RE_Kenshi **no está firmado**; el jugador verá SmartScreen | Aceptado | Decirlo en el README del mod, con el SHA-256 de la descarga |
| 1c | Que el instalador de RE_Kenshi no sea legible con NVDA | **Descartado** | Verificado de oído el 1 sep 2026: accesible al 100 %. El jugador puede ejecutarlo él mismo, así que `/S` con ruta deja de ser crítico |
| 2 | Tolk in-process | **Descartado** | Verificado de oído el 1 sep 2026 con un plugin compilado en **v145**: `Tolk_Output` devuelve `true` y NVDA habla. Sin compañera y sin `play.bat` |
| 2b | Momento del anuncio: `startPlugin` corre mientras el lector anuncia la ventana, y la frase se pierde aunque Tolk diga `true` | **Cerrado (2 sep 2026)** | P0-3b hecho: lo dispara el hook del constructor de `TitleScreen`, en la misma frase que el anuncio de pantalla para que no compitan entre sí. El hilo con `announce_delay_ms` sobrevive como respaldo para el caso de que el hook no se instale — quien no oye nada no puede distinguir «no cargó» de «cargó y la voz está rota» |
| 3 | El launcher de Kenshi puede ser ilegible con NVDA | **Descartado** | Verificado de oído el 1 sep 2026: legible, con sus tres pestañas. El instalador sigue escribiendo `mods.cfg` por comodidad, no por necesidad |
| 4 | Toolchain: el toolset `v100` (VC++ 2010 x64), que KenshiLib exige sin alternativa | **Cerrado (1 sep 2026)** | Instalado y probado: compila los ejemplos de KenshiLib —`KillButton` incluido, que es MyGUI + hooks— y también nuestro plugin, a `/W4` con *warnings as errors*. Cuatro trampas en el camino, todas resueltas y documentadas en §1.2 |
| 4d | La cabecera `ammintrin.h` falta en VC10 y el parche oficial de Microsoft (KB2519277) ya no se distribuye | **Mitigado, con deuda** | Sustituto vacío y documentado en `src\compat\vc10`, el último en la ruta de includes. Declara nada, que es lo correcto: son intrínsecos SSE4a de AMD que nadie usa, y si algún día alguien los usa el compilador lo dice por su nombre. No puede fallar en silencio |
| 4b | Que RE_Kenshi/KenshiLib hubiera que compilarlos (riesgo nº 1 de la ficha) | **Descartado** | Hay binarios precompilados y `KenshiLib_Examples_deps` trae includes + libs; no hace falta Boost ni el DirectX SDK de 2010 |
| 4c | `KenshiLib.lib` llega vacío si falta Git LFS (error de «librería corrupta» que no menciona LFS) | **Descartado** | Git LFS 3.7.1 hizo su trabajo en el clonado: `KenshiLib.lib` son 3,9 MB reales, no un puntero de 0 KB |
| 5 | KenshiLib **cambió de sitio**: el repo bueno es `BFrizzleFoShizzle/KenshiLib`; `KenshiReclaimer/KenshiLib` (el que cita la ficha de viabilidad) dice «MOVED» | **Resuelto — anotado** | Apuntar a la nueva y **fijar versión** en `plugin/` |
| 6 | Cobertura de la API por confirmar (stats completos, inventario ajeno, entidades cercanas) | Abierto, no bloquea Fase 0 | Se descubre en Fases 2-3; Kenshi-Online demuestra que se puede llegar |
| 7 | Dependencia de un proyecto de un solo autor | Aceptado | Versión fijada y copia de las dependencias en `plugin/` y `deps/` |
| 8 | «Verificar integridad» de Steam revertiría la línea de `Plugins_x64.cfg` | Aceptado | Documentarlo; reejecutar `install.bat` lo arregla |
| 9 | GPL-3.0 obligatoria por enlazar con KenshiLib | Resuelto | El repo nace GPL-3.0 (§0) |
| 1d | La release **redistribuye** `Tolk.dll` y `nvdaControllerClient64.dll` sin acompañarlas de su texto de licencia (LGPL). RE_Kenshi sí viaja con las suyas en `rekenshi\Licenses\` | **Resuelto en el repositorio; abierto en la release** | Añadir a `plugin\licenses\` el `COPYING`/`LICENSE` de Tolk y del cliente de NVDA y copiarlos en `mod\` al empaquetar. Viene heredado de Battle Brothers, que tampoco los enviaba: se corrige aquí y se anota allí. **5 dic 2026:** `plugin\licenses\` tiene ya la LGPL-3.0 (Tolk) y la LGPL-2.1 (cliente de NVDA), y `THIRD-PARTY-NOTICES.md` describe cada componente de terceros; con eso el repositorio puede ser público. Falta que `packaging\build-release.ps1` los copie en `mod\` antes de publicar una release |
| 10 | Escala del proyecto → fatiga | El riesgo real | Fases con entregables cerrados. P0-5 ya produce algo instalable que habla |

---

## Puertas en sonar y explorador (7 sep 2026, verificado de oído)

`World::DescribeObject` identifica la puerta con `doorStuff`/`isDoor` y lee
`DoorStuff::getDoorState`: abierta, cerrada, abriéndose o cerrándose; `isBroken`
tiene prioridad y un estado no reconocido se anuncia como desconocido. Inglés en
`L10n` y traducción española. El log recoge estado crudo y apertura para contrastar
la cabecera con el juego.

La sesión del 7 sep registra Bar con estado 1 y apertura 1,000, y Residential
Small con estado 0 y apertura 0,000; ambos aparecen leídos en el sonar. Tras la
prueba del jugador, la frase pasa a poner puerta y estado antes del nombre:
«door open, Bar». La descripción compartida mantiene ese orden también en el
explorador. El jugador confirmó de oído que funciona bien, incluido el nuevo orden.

El sonar incorpora `Building::doors` como objetivos propios en edificios,
comprobando su radio y eliminando duplicados. Una puerta no se descarta por no
tener colisión física. El explorador usa la misma descripción para el impacto y
para «Nearby», donde también consulta las puertas del edificio; estar cerca no
convierte una puerta en foco. No se atribuye la puerta de una casa a un rayo que
tocó su pared. Compilado en Release x64 con v100 e instalado mediante el script
de desarrollo para la prueba auditiva.

## Escaleras en sonar y explorador (7 sep 2026, pendiente de verificar de oído)

Compilado en Release x64 con v100 e instalado mediante `tools/dev-install.ps1`;
el SHA-256 del DLL instalado coincide con el compilado. El jugador no encontró
una escalera para comprobarlo y autorizó el commit; la verificación auditiva
sigue pendiente.

`World::FindStaircases` recorre `Building::physical->staticEnts` y compara los
IDs del FCS y los nombres completos de archivo contra `stair_models`. La lista
inicial cubre piezas separadas de Storm House, bravo y Ash Dome presentes en la
copia local del juego. No acepta fragmentos como «stairs»: «Upstairs» también
podría ser un piso entero. Un valor vacío desactiva la detección.

La posición sale de `MovableObject::getWorldAabbUpdated`, sumando el origen
flotante del renderizador. El enlace con Ogre se ha comprobado compilando; la
correspondencia espacial y los modelos de cada interior siguen por medir en
partida. Se descartan volúmenes nulos, infinitos o inválidos. Solo se guardan
copias de nombres y números, sin punteros a las piezas entre fotogramas.

El sonar las incorpora a edificios y dice posición y altura del centro. «Cerca»
mide la distancia al volumen, sin afirmar foco del rayo; Fin las cuenta como
escaleras en sus sectores. El propietario se busca en un radio ampliado
(`stair_owner_radius_metres`), además del edificio que contiene al personaje y
al cursor; después se aplica el alcance al volumen de la pieza. No se descarta
la pieza por el piso del propietario. La proximidad vertical permite encontrarla
desde ambos extremos sin inventar a qué pisos conecta `floorNumber`.

**Detectar la pieza no localiza su acceso.** Intro y Mayús+Intro sobre una fila
de escalera lo explican, sin entregar el edificio propietario como si fuera la
escalera ni ordenar ir a un centro que puede estar en el aire. Intro en el
explorador conserva el destino elegido por el jugador.

Para la prueba: abrir Alt+A dentro del bar y recorrer edificios; abrir Alt+E,
pulsar Fin y explorar cerca de las escaleras. Repetir desde la planta superior.
El log recoge IDs, archivos, piso de la pieza, origen y volumen mundial; la
identidad de todas las piezas se vuelca solo para los interiores examinados,
en una escritura por consulta. Contrastar ausencia de duplicados, distancia y
altura, y comprobar también una zona vacía y las puertas ya verificadas.

## Fuentes

- [RE_Kenshi](https://github.com/BFrizzleFoShizzle/RE_Kenshi) — instalación, `Plugins_x64.cfg`, `--norekenshi`, [v0.3.5](https://github.com/BFrizzleFoShizzle/RE_Kenshi/releases/latest)
- [KenshiLib](https://github.com/BFrizzleFoShizzle/KenshiLib) — API, hooks, GPLv3, toolchain ([repo antiguo](https://github.com/KenshiReclaimer/KenshiLib), marcado MOVED)
- [KenshiLib_Examples](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples) — `startPlugin()`, `RE_Kenshi.json`, instalación en `mods\`, MyGUI en el hilo de UI
- [KenshiLib_Examples_deps](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples_deps) — includes y libs precompiladas
- [weisspure/re_kenshi-working-solution](https://github.com/weisspure/re_kenshi-working-solution) — guía de montaje detallada
- [Kenshi Wiki — Mods](https://kenshi.fandom.com/wiki/Mods) y [Why load order matters](https://kenshi.fandom.com/wiki/Why_load_order_matters_and_other_FAQ_about_using_mods) — formato de `mods.cfg`
- `D:\repos\battle brothers` — `install.bat`, `installer\_lib.ps1`, `installer\install.ps1`, `installer\uninstall.ps1`, `CLAUDE.md`

### Intro: orden por defecto del clic derecho (14 sep 2026)

Intro ejecuta ahora la decisión nativa sobre el objetivo: recoge ítems del suelo,
usa recursos/muebles e interactúa con personajes/puertas según sus reglas actuales.
Se elimina Go to como sustitución de toda interacción. El cursor de terreno sigue
caminando y Ctrl+Intro conserva el menú sostenido visible. El lector de saqueo
adopta los inventarios que abre Kenshi sin duplicar solicitudes. Diagnóstico,
contratos, comprobaciones y casos NVDA pendientes: [acción predeterminada](accion-predeterminada.md).

### Nombre de la orden y Alt+Intro (15 sep 2026)

El jugador confirma la acción nativa anterior. Intro anuncia ahora la descripción
nativa de la orden enviada; Alt+Intro solicita Go to al objetivo enfocado y
Ctrl+Intro conserva las opciones sostenidas visibles. Teclas numéricas incluidas,
Go to configurable mediante key_sonar_go_to. Ver contratos, pruebas y límites en
[acción predeterminada](accion-predeterminada.md). Pendiente validar con NVDA.

### Cierre al leer el nombre de una acción (15 sep 2026)

El volcado de las 01:40:29 localiza una lectura nula en el lector de texto del mod.
TaskData::description se compilaba en +0x128, distinto del +0x138 real de Kenshi.
La corrección obtiene el texto mediante accesores nativos y verifica tarea/sujeto.
La prueba revisada detecta el lector anterior; 163 comprobaciones por idioma pasan.
Detalles, contratos y estado de instalación: [acción predeterminada](accion-predeterminada.md).

El 15 de septiembre el jugador confirma el funcionamiento tras corregir el cierre y autoriza el commit de las acciones nativas. La confirmación no detalla escenarios adicionales.
