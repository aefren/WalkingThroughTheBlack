# AGENTS.md

**Navegación: puertas cerradas con llave (1 oct 2026, funcionamiento confirmado).**
Las órdenes accesibles hacia personajes, objetos o puntos interiores se cancelan
antes de llegar a Kenshi cuando algún seleccionado está fuera y todas las puertas
resolubles del edificio están cerradas, con cerradura y bloqueadas. Una puerta
abierta, abriéndose, cerrándose, rota, sin llave o no resoluble deja decidir al
planificador nativo. Cada destinatario de una orden aceptada queda protegido en
su handle: `CharBody::_NV_setCurrentAction(Tasker*)` rechaza ganzuado, golpeo y
corte de puertas antes de `startAction`; el HUD detiene el movimiento, limpia la
orden y termina la acción. Una orden explícita distinta retira la protección.
Selección múltiple, carga, título, cancelación y reemplazo limpian su estado.
Release x64 v100 `/W4 /WX` sin errores ni avisos. DLL SHA-256
`76DC69ED45B4C64089BFEF0366F3FDF0EE3337010C9E6C2A3F2FFB315C4C8EB3`.
El jugador confirma que funciona y autoriza el commit. La confirmación es general:
no desglosa barrera previa, puerta cerrada durante el trayecto, selección múltiple
ni forzado explícito. No se comprobó el hash instalado en esta sesión. Detalles:
docs/estados-nativos-sdk.md.

**[ / ] y Ctrl+Re/Av Pág: ubicación y acceso (1 oct 2026, funcionamiento confirmado).**
La navegación de Focus y la selección individual de objetos del explorador
revalidan el objetivo y, cuando es personaje, añaden exterior, muralla, azotea o
interior, acceso público y estado conjunto de puertas. Objetos no personajes y
escaleras conservan su lectura. Las tres rutas respetan `sonar_location_before`;
repetir el Focus o el objeto vuelve a consultar el estado vivo. El audio item1,
orden, posición y foco no cambian. Pasan las 448 regresiones actuales del sonar y
doble toque; las dos rutas nuevas están compiladas en Release x64 v100 `/W4 /WX`
sin errores ni avisos, pero su frontera nativa no está simulada. DLL SHA-256
`473C0994D823FD5073B1C2796CE426973902540ACE1AD3530E7358CAD363A038`.
Instalada mediante dev-install; DLL y español instalados coinciden con el build y
el CFG conserva su hash anterior. El jugador confirma que ambas navegaciones
funcionan bien y autoriza el commit; la confirmación general no detalla por
separado exterior, interior, azotea, muralla, acceso, puertas, repetición, orden
de frase ni objetivos no personajes. Detalles: docs/estados-nativos-sdk.md.

**Z dos veces: ubicación del personaje seleccionado (1 oct 2026, pendiente NVDA).**
Z conserva con una pulsación el asentamiento, bioma y región del cursor del
explorador. Dos pulsaciones dentro de `sonar_double_tap_ms` consultan al personaje
seleccionado y anuncian su nombre, exterior/interior/azotea/muralla y asentamiento.
El asentamiento se obtiene en la posición viva del personaje mediante
`getNearestWithinItsRadius(..., false)` y `withinBordersRange(..., 1.0)`: usa el
100 % del radio propio de Kenshi, no el 25 % configurable del cursor ni un radio
fijo de 300 m. El log guarda posición, radio, distancia y resultado. Otro toque
no modificador, pérdida del mundo y reconstrucción del HUD cancelan la secuencia.
El lector de ubicación se comparte con Re/Av Pág, pero Z doble omite acceso y
puertas. Pasan 448 comprobaciones del detector y sonar en inglés/español y con
teclas personalizadas; la frontera nativa de asentamientos sigue pendiente de
prueba real. Release x64 v100 `/W4 /WX` sin errores ni avisos. DLL SHA-256
`A98495588BA68D023D4C6F23866CA5F62BF1BA0511782A656A5EBE5DF8167932`.
Instalada mediante dev-install; DLL y español instalados coinciden con el build y
el CFG conserva su hash anterior. Sin commit; pendiente prueba con NVDA. Detalles:
docs/estados-nativos-sdk.md.

**Re/Av Pág: ubicación y acceso de personajes (1 oct 2026, pendiente NVDA).**
El sonar añade exterior, muralla, azotea o «Dentro de edificio» al personaje
revalidado. En interiores/azoteas añade `isPublic()` y el resumen comprobado de
todas las puertas: abierta, cerrada o cerrada con llave. Azotea y muralla tienen
prioridad sobre el handle interior. Un handle nulo es exterior;
uno no resoluble se anuncia como interior desconocido. Ctrl+, Sonar incorpora
`sonar_location_before`, casilla desmarcada por defecto que coloca el bloque antes
o después y se aplica al guardar. Las observaciones diurnas/nocturnas distinguen
Trono público, tienda cerrada, bares públicos, barracones privados con puerta
abierta y vivienda privada cerrada. Release x64 v100 `/W4 /WX` y diez pruebas
reales de persistencia pasan sin errores ni avisos. Build SHA-256
`8D88383CE3814C8960F2D62DC0DCCF81A0F24385FC279ABB51436AB5A2B32C88`.
La DLL y el español instalados coinciden con el build; el CFG conserva su hash
anterior. Pendiente probar con NVDA. Detalles: docs/estados-nativos-sdk.md.

**Inventario de estados nativos del SDK (1 oct 2026, investigación).**
Se documentan candidatos no implementados: interior por handle con isIndoors,
azotea/muralla, acceso público y publicDaytime, comerciantes/ley, combate fino,
salud, producción, energía, inventario robado y legalidad. Las firmas del SDK no
acreditan semántica; el posible vínculo entre horario público y Allanamiento queda
como hipótesis para inspección nativa y log. Detalles: docs/estados-nativos-sdk.md.

**Alt+H, crimen y avisos generales: funcionamiento confirmado (1 oct 2026).**
El jugador confirma que todos los cambios pendientes funcionan y autoriza el
commit. La DLL instalada coincide con el build final, SHA-256
`73852D79F6641CF16BB1F6B0CEC0FF9B9C5D371532B56E653C11418D83E9C39D`.
Log 08:51–09:05: avisos de guardado y destrucción usan voz en cola y ping1;
Alt+H abre tres filas, recorre y cierra; «Alarma elevada» entra por
screen-with-log; Allanamiento se conserva con personaje, recompensa y explicación,
ping y voz interruptora; Descubierto Minas Sagradas y Base Militar Sagrada se
guardan y anuncian. Tolk acepta todas las lecturas observadas y el reset de mundo
limpia cinco filas. La confirmación general no detalla por separado repetición,
capacidad, cambio de selección, contador estable ni todos los ajustes.
Detalles: docs/historial-avisos.md.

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
Alt+2 mantiene Hostiles; el doble toque filtra isDead/isUnconcious sin limitar
facción ni especie, incluyendo al seleccionado seguido por la cámara. Re/Av Pág
revalida y reproduce item1. Recuperación o pérdida del objetivo lo retiran; otras
categorías limpian el filtro. El detector distingue el atajo anterior, evitando
que Alt+1 seguido de Alt+2 forme doble toque. Pasan 320 comprobaciones actuales
en dos idiomas y con teclas personalizadas, usando frontera nativa simulada.
Release x64 v100 `/W4 /WX` sin errores ni avisos. DLL SHA-256
`12E332EE42A269C952DC773A5E34C89BD20BDB3CAE89FB5B0185BE918D0779C0`.
Sin instalar ni commit; pendiente NVDA. Detalles: docs/sonar-dialogo.md.

**Crimen: contador coloreado rechazado (30 sep 2026, pendiente NVDA).**
La DLL instalada 18C60E7C coincide con el último build. Log 16:39:02: el panel
entrega #492620(3), después #492620(20), con tooltip nativo «Robo». La captura
muestra el aviso, pero el detector exigía '(' inicial y descartaba el color.
Por eso Alt+H solo retenía guardados y faltaban voz/ping de crimen. CrimeCountdown
aplica ahora Text::Clean antes de validar. El arnés reproduce el fallo anterior
y pasa 474 comprobaciones con frontera nativa simulada. Pendiente prueba real;
sin instalar ni commit de la corrección. Release x64 v100 /W4 /WX sin errores
ni avisos. DLL SHA-256
`F760A01916755C9E9D658BB18F804827085DD2187DFFD553F905E07584212143`.
Detalles: docs/historial-avisos.md.

**Alt+1 dos veces: filtro de diálogo (30 sep 2026, pendiente NVDA).**
Una pulsación selecciona Neutrales inmediatamente; dos dentro de 400 ms filtran
personajes vivos y conscientes con Character::hasDialogue nativo. Re/Av Pág
revalida resultados y reproduce ping1 posicional al leerlos. Inicio/Fin y otros
atajos restauran categorías normales. El doble toque respeta reasignaciones;
HUD lo observa solo en flancos de pulsación, con cancelación por otras teclas,
ventanas, pérdida de foco y reset. Ctrl+, añade sonar_double_tap_ms (100–1500).
Solo Alt+1 recibe función nueva. No identifica exclusivamente al emisor de una
llamada: incluye cualquier neutral con diálogo. Pasan 212 comprobaciones de
código actual con mundo/audio/UI simulados, en dos idiomas y con Ctrl+K.
Release x64 v100 /W4 /WX sin errores ni avisos. DLL SHA-256
`18C60E7C32D4A983B28463C54DD56013D5533AC0FD351F3AF279A8E355340072`.
Sin instalar ni commit; pendiente NVDA. Detalles: docs/sonar-dialogo.md.

**Alt+H: historial de avisos, crimen y ping (30 sep 2026, pendiente NVDA).**
Alt+H conserva por separado los avisos de las dos entradas nativas del
MessageRoller y las transiciones del panel de crimen del personaje seleccionado.
Crimen usa voz interruptora; los avisos generales usan cola. Cada tanda reproduce
ping1.wav en un canal independiente de NVDA. Historial de 100 entradas, copia
estable al abrir y cuatro ajustes en Ctrl+,. Alt+D conserva solo diálogo nativo;
la variante withLog mantiene su entrada sin duplicar la voz. Pasan 217
comprobaciones por idioma con frontera nativa simulada. Release x64 v100 /W4 /WX
sin errores ni avisos. DLL SHA-256
`F724C4D28FD728A618E063B38ADA29EA478684A1C7729F1D6B43EDCE53DDCF77`.
Sin instalar ni commit; pendiente prueba real con NVDA. Detalles:
docs/historial-avisos.md.

**Alt+D: solo diálogo nativo y sin borrado por HUD (30 sep 2026, funcionamiento confirmado).**
El historial acepta únicamente `ManagementScreen::addMessage`; Watcher, Loot y
los descubrimientos dejan de insertar estados sintéticos. Por eso «Manejando una
máquina», «Orden de movimiento» y «Sin objetivo» permanecen como diagnóstico o
voz, pero no como diálogo. El «sin mensajes» posterior se debía a que
`Hud::Register` borraba 30 líneas al reconstruir la barra a las 09:17:31. Esa
reconstrucción conserva ahora el historial; solo un reset de mundo o el título lo
vacían y registran el motivo. Pasan siete comprobaciones del contrato de entradas
y ciclo de vida. Release x64 v100 `/W4 /WX` sin errores ni avisos. DLL SHA-256
`C26E8C7C9B91FB3A4ACD60CB9127A1FBD8F464F6769DDE9211441BCA9D89C599`.
La DLL instalada coincide. Log 10:46–12:10: Alt+D conserva 1, 21 y 17 líneas
entre aperturas; las filas recorridas son diálogo nativo. Numerosos cambios de
objetivo y resultados de Loot quedan solo en sus trazas. Las únicas limpiezas
registradas son título y reset de mundo. Tolk acepta los anuncios, sin errores
del historial. El jugador confirma que funciona bien y autoriza el commit. No se
probó específicamente un descubrimiento de asentamiento. Detalles:
docs/historial-dialogo.md.

**D: tooltips de opciones avanzadas de inicio (30 sep 2026, pendiente NVDA).**
La ventana recorre sus nueve filas `DataPanelLine`; deslizadores y campos comparten
nombre, valor visible y descripción, y las casillas conservan su estado. D, o la
tecla configurada, lee el `tooltip_text` nativo sin hover ni temporizador. Steam
1.0.65 asigna descripción a ocho filas; Prospección sencilla responde «Sin
descripción». El log registra solicitud, fila y presencia del texto. Release x64
v100 `/W4 /WX` sin errores ni avisos. DLL SHA-256
`1DAF8C09420CB684799E73994E85739F3D5DDA0F575BA4EE53F520B570BA780C`.
Pendiente instalar y probar con NVDA; sin commit. Detalles: docs/opciones-inicio.md.

**Mayús+Z: Intro viaja al asentamiento (27 sep 2026, funcionamiento confirmado).**
Intro sobre una fila de Asentamientos revalida el lugar, obtiene en sus X/Z la
altura de terreno con agua y entrega el punto a `addOrderSelectedCharacters`
como `MOVE_CUS_ORDERED`, la ruta nativa del clic normal del mapa. Kenshi reparte
la orden entre los personajes seleccionados. El menú cierra, restaura la pausa
previa y retiene Intro hasta soltarlo; la guía usa la tecla de activación
configurada. Sin fila,
en Regiones, sin selección válida o con destino inválido no despacha. El log
separa solicitud y despacho y registra handle, cantidad y destino. Pasan dieciséis
comprobaciones del manejador por configuración y ocho del tooltip simulado.
Release x64 v100 `/W4 /WX` sin errores ni avisos. DLL SHA-256
`F631CBD01DBE311EF0768BAB15461947F1E6706926D2F32BB2D868E68DF47854`.
Log 17:15–17:38: tres solicitudes y despachos a Base Rebelde, El Meollob y Aldea
Enjambre; Majjno recibe Orden de movimiento, el menú cierra, el teclado se restaura
y Tolk acepta los tres anuncios. Base Rebelde reaparece a 22 m y El Meollob a
31 m. Sin excepciones, rechazos ni fallos de audio asociados. DLL compilada e
instalada coinciden; español instalado verificado. El jugador confirma que
funciona a la perfección y autoriza commit. No se probó selección múltiple,
destino invalidado ni ausencia de selección. Detalles: docs/regiones.md.

**Mayús+Z: asentamientos y tooltips (27 sep 2026, funcionamiento confirmado).**
Re/Av Pág alternan Regiones y Asentamientos; la lista descubierta anuncia nombre,
hora y distancia respecto a la cámara y reproduce `item1` desde el lugar. D abre
el tooltip nativo completo y Retroceso vuelve a la misma fila. El lector evita el
`rightBox` que Steam 1.0.65 deja sin inicializar y recorre únicamente los hijos
MyGUI realmente creados. Log 14:22–14:26: diez asentamientos, posiciones entre la
1 y las 9, audio con controles coincidentes y tooltips de 9 a 16 filas para Aldea
Enjambre, Base Rebelde, El Meollob, Pila y Squin; incluye facción, relación,
población, residentes y escuadrones. Tolk acepta todos los anuncios, el menú cierra
y restaura el teclado, sin excepciones ni fallos de voz/audio. El jugador confirma
el funcionamiento y autoriza commit. El aviso al descubrir un lugar nuevo sigue
sin prueba específica en esta sesión. Pasan ocho comprobaciones del lector y
treinta de teclado/posición. Release x64 v100 `/W4 /WX` sin errores ni avisos e
instalada por dev-install; DLL/español verificados y CFG conservado. DLL SHA-256
`C43341F00A9D9329766FBB1BDACFA9AA4FA17EEDDC1403373697DD9A5DD7FADD`.
Detalles: docs/regiones.md y docs/descubrimiento-asentamientos.md.

**Mayús+Z: cierre al leer tooltip corregido (27 sep 2026, pendiente NVDA).**
Log 14:03:22: D solicita Aldea Enjambre. El volcado de 14:03:23 registra
0xc0000005 en la DLL +0x452af, RegionMenu.cpp:183, al leer rightBox. El constructor
nativo ToolTipLine, RVA 0x91fa00 de Steam 1.0.65, solo escribe ese campo cuando
hay texto derecho; sin él queda sin inicializar. El lector recorre ahora los
hijos reales de content, en orden izquierdo/derecho, sin acceder a rightBox.
Pasan ocho comprobaciones del lector actual con controles simulados y treinta
de teclado/posición. El volcado y el desensamblado acreditan la causa; las pruebas
no ejecutan MyGUI real. Pendiente volver a abrir D con NVDA. Sin commit.
Release x64 v100 /W4 /WX sin errores ni avisos e instalada por dev-install.
DLL y español coinciden por SHA-256; el CFG conserva su hash. DLL: C43341F00A9D9329766FBB1BDACFA9AA4FA17EEDDC1403373697DD9A5DD7FADD.


**Mayús+Z: corrección de D y posición por reloj (27 sep 2026, pendiente NVDA).**
El log 13:49–13:50 enumera nueve asentamientos pero omite la tecla en la guía y
no registra solicitudes de tooltip. D se buscaba en `Keys::Of` aunque pertenece
al mapa `GameplayOf`. El menú usa ahora ese mapa y `Config::KeyDescribe` para
la guía; registra solicitud, identidad y resultado del lector nativo. Las filas
anuncian nombre, hora y distancia sin añadir derecha/izquierda/delante/detrás.
Treinta comprobaciones del manejador y frase actuales con Keys/Config/Bearings
reales pasan, incluidas D, Ctrl+K, retorno, secciones, cierre, carga y horas 3/6/9.
La condición anterior reproduce el fallo de apertura. El productor MyGUI está
simulado: falta comprobar sus filas dentro de Kenshi con NVDA. Sin commit.
Release x64 v100 `/W4 /WX` sin errores ni avisos, instalada mediante dev-install.
DLL y español instalados coinciden por SHA-256; el CFG conserva su hash anterior.
DLL: `877ADBF91A94398D4BE72ACA730C1A16143D668516D95D9E5E823B51D49AC591`.

**Mayús+Z: asentamientos descubiertos y tooltip nativo (27 sep 2026, pendiente NVDA).**
Mayús+Z conserva Regiones y añade Asentamientos; Re/Av Pág alternan las dos
secciones y cada una conserva su fila. La lista copia solo asentamientos que el
mapa considera descubiertos, excluye nidos y los ordena por distancia al centro
de cámara. Cada fila anuncia dirección relativa, hora y distancia y reproduce
`item1` con paneo, pitch y atenuación regionales desde la misma posición. D crea
un widget temporal, pide al `ToolTip` global de Kenshi que genere las filas del
`hand` actual y las copia a un submenú; incluye nombre, facción, relación,
población, residentes y ocupantes hostiles con los textos y estados nativos.
Retroceso vuelve a la misma fila. No se conservan `TownBase*` ni widgets.
Release x64 v100 `/W4 /WX` sin errores ni avisos; 13 claves del menú presentes
en inglés y español. DLL SHA-256
`43A2CED9A20C4AE5272F671D85A6275EFB186FBEA39D3C2DF50B2896100C5C1F`.
Pendiente instalación y prueba con NVDA dentro de Kenshi; sin commit.
Detalles: docs/regiones.md y docs/descubrimiento-asentamientos.md.

**Descubrimiento de asentamientos anunciado (27 sep 2026, pendiente NVDA).**
`TownList::updateTownsDiscovery` marca por hilo su recorrido nativo y
`GameWorld::showPlayerAMessage` conserva el aviso visual antes de entregar al
historial y a la voz el mismo texto localizado que compone Kenshi, por ejemplo
`Discovered {1}`. Otros avisos del `MessageRoller` quedan fuera. La inspección de
Steam 1.0.65 confirma la llamada síncrona y el origen del nombre en
`getUnexploredName`; el log anterior no recogía descubrimientos. Release x64 v100
`/W4 /WX` sin errores ni avisos. DLL SHA-256
`44258FED0D91869360F0AAAD7EA6D109971E6B40FE8CAD077145D0DB339B172A`.
Pendiente instalar y descubrir un asentamiento nuevo con NVDA; sin commit.
Detalles: docs/descubrimiento-asentamientos.md.

**Alt+C / Alt+F: parámetros independientes (27 sep 2026, funcionamiento confirmado).**
Ctrl+, ofrece categorías separadas para caídos y personajes peleando, con doce
controles cada una: detección, agrupación, cadencias y audio. Alt+C conserva
combat_watch_*; Alt+F usa combat_fighting_*. La primera carga copia y persiste
solo las claves independientes ausentes desde los valores compartidos anteriores.
Cada radar usa sus valores en consulta, revalidación, grupos, pulso y escaneo.
Los logs distinguen Casualty radar y Fighting radar. Catálogo de 125 opciones
en quince categorías; requieren reinicio. Pasan veinte comprobaciones de Config
real y catorce del radar actual con frontera simulada. Log 11:41–11:48: Alt+C
usa agrupación de 60 m y escaneo de 2 s, detecta moribundos y muertos y reproduce
dead1; Alt+F conserva 40 m y 1 s y no encuentra personajes peleando. El CFG
instalado persiste ambos juegos de valores. Sin excepciones, fallos de audio ni
rechazos de Tolk. El jugador confirma el funcionamiento y autoriza commit; esta
sesión no acredita un pulso combat1 contra un objetivo peleando real.
Release x64 v100 `/W4 /WX` sin errores ni avisos e instalada mediante dev-install;
DLL/español verificados y once archivos protegidos conservados. DLL SHA-256
`234DA71E038548B4E859F6981D680771A7B29F6129B8F72C7C2929B5F5A9609D`.
La migración del CFG se ejecutó y conservó valores distintos para ambos radares.
Detalles: docs/ajustes-mod.md y docs/radar-combates.md.

**Ctrl+,: Escape reservado a los ajustes (27 sep 2026, funcionamiento confirmado).**
Escape cancela el texto provisional y vuelve a la misma fila; fuera de edición
mantiene los ajustes abiertos. Un receptor OIS temporal consume Escape antes de
la rama nativa de pausa, comprobada en Steam 1.0.65; no modifica asignaciones.
Las demás teclas conservan su receptor y eventos originales. Cerrar/restablecer
retira el filtro; un cambio externo de receptor cierra el menú sin sobrescribirlo.
Intro confirma con barrera hasta soltar para no reabrir el campo. Pasan 37
comprobaciones del filtro, FinishEdit y Tick actuales con dispositivo/UI simulados.
Release x64 v100 `/W4 /WX` sin errores ni avisos e instalada mediante dev-install;
DLL y español coinciden por SHA-256 y once archivos protegidos conservan sus hashes.
DLL `705A1050D4BB9A87188E141755A8404847B3820FE64FAFCE01BF7860F99D419C`.
Log 11:48:34: Escape se consume antes de la entrada de Kenshi, cancela la edición
de idioma y permite continuar en el menú; no aparece screen.pause después. El
jugador confirma el funcionamiento. Detalles: docs/ajustes-mod.md.

**Ctrl+,: catálogo completo de ajustes (27 sep 2026, pendiente NVDA).**
El menú pasa a 14 categorías y cubre exactamente los 108 valores del CFG que no
son teclas: números, interruptores, idioma y listas de texto. Diez filas visibles
se desplazan sin perder el índice hablado; Retroceso vuelve a categorías. Cada
número conserva los límites de Config y D anuncia límite y momento de aplicación.
Las listas usan un EditBox de MyGUI con selección inicial, lectura al cambiar e
Intro para terminar. Guardar escribe solo valores modificados, conserva comentarios
y claves ajenas, valida bandas de vista, umbrales hostiles y zoom, y aplica en vivo
los ocho valores con preescucha; el resto anuncia reinicio. No incluye `key_*` ni
`blocked_gameplay_keys`. La cobertura compara las 108 lecturas reales de Config
con el catálogo sin omisiones. Pasan diez comprobaciones nativas de persistencia.
Release x64 v100 `/W4 /WX` sin errores ni avisos e instalada por dev-install; DLL
y español coinciden por SHA-256, con once archivos protegidos conservados. DLL
`A24BC1141F6B9EE80ED642D46866C9480392D6F4FF822FBE67239B2923EA8B4B`.
Pendiente navegación, edición de texto, guardado mixto y reinicio con NVDA. Sin commit.
Detalles: docs/ajustes-mod.md.

**Ctrl+,: corrección del guardado (27 sep 2026, pendiente NVDA).**
El log 08:08:53 y 08:09:02 confirma dos rechazos al guardar. El lector mantenía
abierto el CFG durante su reemplazo; ahora lo cierra antes de MoveFileExW y
registra etapa y error Win32 en caso de fallo. El arnés nativo con Config,
KeyValues y Text reales reproduce seis fallos anteriores y pasa diez comprobaciones
corregidas, incluido bloqueo externo, conservación y reintento. Release x64 v100
`/W4 /WX` sin errores ni avisos e instalada mediante dev-install; DLL y español
coinciden por SHA-256 y once archivos protegidos conservados, incluido el CFG.
DLL `407C750CC2D7CC05FC0B31C46D6FCA27A31813E079F3A91F71E6C578A8D01FB1`.
Pendiente guardar y reabrir en Kenshi con NVDA. Sin commit. Detalles: docs/ajustes-mod.md.

**Ctrl+,: primera página de ajustes del mod (27 sep 2026, pendiente NVDA).**
Abre dentro de Kenshi una ventana MyGUI para ocho valores compartidos del audio
posicional, sin edición de teclas. Flechas ajustan una copia provisional; Intro y
la preescucha continua reproducen `item1` cerca delante-izquierda y lejos
detrás-derecha con el cálculo real. Guardar reemplaza solo esas claves del CFG de
forma atómica y las aplica en vivo; Retroceso, Ctrl+, y cerrar descartan. La pausa
previa se restaura y el audio de prueba tiene propietario independiente. Release
x64 v100 `/W4 /WX` compila sin errores ni avisos e instalada por dev-install;
DLL y español instalados coinciden por SHA-256. DLL
`BF42BBE1CC2B4725309CCFBA7D308FA6F8CACB464E29CEAC598AF981582CE5AC`.
Pendiente prueba en Kenshi con NVDA. Detalles: docs/ajustes-mod.md.

**Mayús+Z: distancia y audio posicional de regiones (26 sep 2026, funcionamiento confirmado).**
Cada fila anuncia la distancia aproximada hasta el punto más cercano de la frontera
compartida y reproduce `item1` desde ese mismo punto. El cursor del explorador es
el origen; el giro actual de cámara determina el paneo y la componente frontal
determina el pitch. Escalas regionales configurables de 5.000 m para pitch y
1.000 m para atenuación evitan saturar el audio a distancias de mapa. La lista
conserva solo datos copiados y su voz propia se detiene al cambiar de fila,
volver a la guía, cerrar o invalidarse. Pasan 72 comprobaciones regionales por
idioma, 2 de versión no compatible, 9 de configuración personalizada y 48 de
audio regenerado. Release x64 v100 `/W4 /WX` sin errores ni avisos e instalada
por dev-install; DLL, español e item1 instalados coinciden por SHA-256. DLL
`35301C65134E21FE8E3F8E2809615667DF68BD51DCB8BC52BFB49A54AB7DC6BB`.
Log 04:44–04:47: las cinco fronteras de Vano anuncian entre 369 y 4.698 m;
paneo de -0,843 a 0,973, pitch de 0,628 a 1,122 y volumen de 0,530 a 0,963.
Tolk acepta todos los anuncios, sin fallos de audio. El jugador confirma que
funciona bien y autoriza commit y push. No se probó otra región ni una frontera
a distancia cero. Detalles: docs/regiones.md.

**D: tooltip de objetos como menú (26 sep 2026, funcionamiento confirmado en inventario).**
D abre una lista congelada con guía, descripción primero y después cada fila
nativa de `getTooltipData1/2`. Flechas, Inicio, Fin y F1 recorren una parte;
Retroceso vuelve al inventario, comercio, saqueo o cursor del mundo propietario.
No conserva `Item*` ni almacenamiento Ogre y omite separadores decorativos.
Release x64 v100 `/W4 /WX` sin errores ni avisos e instalada por dev-install;
DLL/español verificados. DLL SHA-256
`C9592A749DD1528416A8B9A668498A9C3CD616798BC06570EA7803D4207DFF9E`.
Log 04:04–04:07: nueve aperturas y 130 anuncios aceptados por Tolk, sin errores;
incluye munición 30/30 y 4/30, botiquines, kit y arma. La comparación visual de
cinco tooltips no encuentra texto omitido. El jugador indica que funciona bien
y autoriza commit. Suelo, comercio y saqueo no tienen prueba específica.
Detalles: docs/menu-tooltip.md.

**Combate ranged: tiros, impactos y fallos (24 sep 2026, funcionamiento confirmado).**
`GunClass::shoot` anuncia cada salida como «Disparo». `MedicalSystem::addWound`
distingue después «Impacto N» y «Recibes disparo N» cuando hay herida; un tiempo
de vuelo por distancia y velocidad anuncia «Fallo ranged» si no llega impacto.
Pausa, velocidad, cambio de selección, carga y Alt+X limpian o conservan el estado
correspondiente. El aviso genérico posterior se consume para evitar duplicados.
Release x64 v100 `/W4 /WX` sin errores ni avisos e instalada por dev-install;
DLL compilada/instalada SHA-256
`DD4B8200C6E27590C3F6FD2EF2D943B55F37B07C709A16636D7F30C118AF1694`.
Log 12:50–13:02: nueve disparos, cuatro impactos y cinco fallos; los 18 avisos
fueron aceptados por Tolk, sin rechazos. El jugador confirma que funciona bastante
bien y autoriza commit. No se probó impacto recibido. Detalles: docs/combate-ranged.md.

**Alt+W: tres bandas de alerta (24 sep 2026, pendiente NVDA).**
El radar hostil reproduce alert3 hasta 15 m, alert2 por encima de 15 y hasta 50 m,
y alert1 por encima de 50 y hasta su radio de 150 m. Añade umbral medio configurable
y empaqueta alert1 en desarrollo, instalador y release. Release x64 v100 `/W4 /WX`
sin errores ni avisos e instalada; DLL y alert1 coinciden por SHA-256. Sin prueba
auditiva específica de las tres fronteras. Detalles: docs/vigia-enemigos.md.

**Radar de animales (24 sep 2026, funcionamiento confirmado).**
Alt+N consulta solo animales neutrales y Alt+Mayús+N alterna su automático
persistente. Alt+U excluye ahora animales. Ambos revalidan relación e isAnimal
antes de cada pulso. Conserva cámara, radio 150 m, grupos de 40 m, plantas y
lowpass de 100 Hz; el nuevo propietario reproduce animal1.wav. Pasan por idioma
31 comprobaciones del radar neutral y 33 del animal, junto con los demás
radares, y 205 DSP/audio con WAV reales. Release x64 v100 /W4 /WX sin errores
ni avisos e instalada mediante dev-install; DLL y animal1.wav instalados
coinciden por SHA-256. DLL: BD1064E95E7392F8A7F1BDB0794F2A470EDCE1FFA77750A218D82FACF14E5104.
Log 10:14–10:28: 352 escaneos y 147 pulsos animales, con Garru, Gorilo y
Bestia de Carga; 103 controles de animal1 coinciden con DirectSound. Los 16 IDs
animales no se solapan con los 130 de Alt+U. Tolk siempre devuelve true y no hay
excepciones, fallos de audio ni consultas no disponibles. El jugador confirma
funcionamiento y autoriza commit.
Detalles: docs/radar-animales.md.

**Sigilo: direcciones breves y luz separada (24 sep 2026, funcionamiento confirmado).**
Alt+E dice estado y añade horas de flechas del mismo color, sin menú, aliados,
nombres, distancia ni planta. Alt+L consulta solo la luz, aun sin sigilo. El sonar
completo pasa a Alt+Mayús+E con migración de su valor anterior exacto. El hook
copia ojo y flechas tras `stealthUpdate`; conserva
la última captura durante la pausa e invalida al alternar sigilo. No recalcula
la caducidad de cuatro segundos con tiempo real. Cargas y selección invalidan.
El log 04:34–04:35 motivó la corrección: ojo rojo y dos consultas con cero,
una tras 24 s pausados. Pasan 22 comprobaciones por idioma, 31 de teclas por
configuración y 10 claves por idioma. Release x64 v100 `/W4 /WX` sin errores ni
avisos. Build final SHA-256
`9EB2CC4D9DF2F9DDA07DE43FDE08B1076C764A084C43167D043497D41E5530DC`;
la DLL probada e instalada es `F7B93DE2...`. Kenshi abierto impide reemplazarla.
Cuatro archivos protegidos conservados. Log 06:14–06:18: Alt+E anuncia de una
a tres horas, agrupa fuentes en la misma hora y cambia con la cámara; oculto no
añade rumbos. Alt+L lee luz para Majjno y Fujita. Tolk siempre devuelve true,
hook activo y sin errores/excepciones. El jugador confirma funcionamiento y
autoriza commit.
Detalles: docs/sigilo-deteccion.md.

**Indicador accesible de sigilo (24 sep 2026, funcionamiento confirmado).**
Alt+E consulta el resultado nativo del ojo del personaje seleccionado: oculto
(azul), en línea de visión aún no detectado (amarillo), detectado (rojo), o
sigilo desactivado. E conserva la alternancia nativa. Los cambios estables se
anuncian automáticamente tras 250 ms configurables; la consulta usa voz
interruptora y las transiciones la cola de eventos. Cambio de selección,
interfaces y reconstrucción del HUD resincronizan sin atribuir estados al dueño
equivocado. Se lee `Character::stealthUnseen`, contrastado en Steam 1.0.65;
combate fuerza rojo. Las flechas por observador quedan fuera de este paso.
Pasan 27 comprobaciones de teclas predeterminadas y 27 con configuración
personalizada, más cinco mensajes por idioma. Release x64 v100 `/W4 /WX` sin
errores ni avisos e instalada
mediante dev-install; DLL compilada/instalada SHA-256
`17E6F5C52B969EE10E9C360E0B7F8649645CB49816AC586D324DAD32E6B0ADDE`.
El jugador confirma los tres estados. Log 03:50:53 oculto, 03:52:40 amarillo y
03:52:41 detectado; Alt+E lee desactivado, oculto y detectado. Tolk correcto,
sin errores registrados. No acredita consulta manual del amarillo ni cada
escenario de selección/carga/combate. DLL instalada en esta revisión:
`227869C42DD3738211C4C98BC8023C4205222632D375F873AA785669D2843536`.
Sin commit; no se ha solicitado en este turno.
Detalles: docs/sigilo-deteccion.md.

**Comparación de estadísticas con 1–0 (24 sep 2026, funcionamiento confirmado).**
Dentro de la ficha de C, 1–0 solicitan la selección nativa del puesto del
escuadrón sin cerrar el menú. En el HUD siguiente reconstruyen el mismo grupo,
conservan la fila enfocada y anuncian nombre, estadística y valor nuevos; la
ventana visual sigue al nuevo dueño. Mayús/Ctrl/Alt y V quedan sin cambios.
Release x64 v100 `/W4 /WX` sin errores ni avisos e instalada por dev-install;
DLL compilada/instalada SHA-256
`7BC5BA6310A296DAB42E0CBD55A6F1CE8490A0F507EF19E3A1AB364FFC477401`.
El jugador confirma que funciona bien con NVDA y autoriza el commit; no detalla
por separado cabecera, 0, puesto vacío, cierre ni selección/doble enfoque fuera
de C.
Detalles: docs/comparacion-estadisticas.md.

**Editor al reclutar (23 sep 2026, funcionamiento confirmado).**
El hook de `CharacterEditWindow` excluía `EDIT_MIDGAME`: tras pagar por Zan el
cursor no registraba el editor. Ahora comparte la navegación accesible del editor
inicial; `EDIT_DEBUG` sigue excluido. Release x64 v100 `/W4 /WX` sin errores ni
avisos e instalada por dev-install; DLL/español verificados y 177 archivos
protegidos conservados. DLL SHA-256
`6B65FC816DCC5C7DEAC819A31F0C3B8A9E2782231C02915BB54E2F919091191B`.
El jugador confirma funcionamiento con NVDA y autoriza commit; no detalla cada
panel, ajuste ni importación por separado. Detalles: docs/reclutar-editor.md.

**Radio de agrupación de radares a 40 m (23 sep 2026, commit autorizado).**
Hostiles, bajas/combates y neutrales pasan de 25 a 40 metros de radio por grupo;
Alt+A conserva 25 metros. Código, CFG y documentación coinciden. Las 278
comprobaciones de radares/plantas y 49.246 regresiones por idioma pasan con
fronteras simuladas. Release x64 v100 `/W4 /WX` sin errores/avisos e instalada.
Log 03:37:49–03:40:28 declara radio 40 en cada barrido W/C/F/U y 25 en A, sin
excepciones ni fallos de audio/voz. No hubo varios objetivos simultáneos de una
misma categoría para validar auditivamente la nueva cobertura. Commit autorizado.

**Sonar vinculado a la cámara (23 sep 2026, funcionamiento confirmado).**
Sonar, Alt+A/C/F/U/W y marcadores usan centro absoluto, orientación y planta
de cámara mediante Listener. Selección simple conserva la escucha; doble número
conserva enfoque/seguimiento nativo. Flechas sincronizan el cursor con el centro
actual y liberan seguimiento, con anuncios por transición. Alt+A incluye al
seleccionado cuando la cámara no lo sigue, incluso si sigue a otro. Órdenes
conservan el actor seleccionado. Cortes de otras plantas conservados: radares/Focus
100 Hz, [ / ] 500 Hz. Pasan 38 comprobaciones del listener/cursor, 278 de radares
y plantas, 192 DSP/audio, 32 selección/Focus, 49.246 regresiones de radares y 48
de audio; consultas/categorías y 171 acciones por idioma también pasan, con
fronteras simuladas. Release x64 v100 `/W4 /WX` sin errores/avisos, instalada
mediante dev-install; DLL/español verificados y 164 archivos protegidos conservados.
DLL SHA-256 `B1D09039B44E0017185B9034D74C5B43290C6771481334D478F6C984FC77D153`.
Log 03:37:49–03:40:28: seguimiento excluye a Majjno de Alt+A; cámara libre lo
incluye entre 10 y 100 m y lo pierde fuera del radio. Focus y `[ / ]` cambian
posición con la cámara; controles de audio coinciden. Seis favoritos salen del
sonar y paran como corresponde. Sin excepciones, cierres ni fallos de Tolk/audio.
El jugador confirma funcionamiento y autoriza commit; no valida por separado cada
radar, planta u orden. Detalles: docs/sonar-camara.md.

**[ / ] a 500 Hz; Focus/radares a 100 Hz (23 sep 2026, funcionamiento confirmado).**
El jugador confirma que la corrección Focus se oye mucho mejor. El item1 al
pulsar `[ / ]` filtra ahora otras plantas a 500 Hz, con clave independiente
`marker_selection_other_floor_lowpass_hz`; misma planta conserva PCM original
y Re/Av Pág no filtra. Focus1–7 y Alt+W/A/F/C/U mantienen 100 Hz. Pasan 192
comprobaciones DSP/audio, 27 de selección/Focus y 220 de plantas con fronteras
simuladas. Jugador confirma funcionamiento con NVDA y autoriza commit. Log
01:43:27–01:47:06: 1.004 pulsos Focus/neutrales/bajas con planta y corte 0/100
coherentes; item1 de Camarero/Cama a 500 Hz y otras selecciones sin filtro.
Sin excepciones ni fallos de voz/audio. Sin pulsos de hostiles, aliados o
peleando en esa sesión; no valida cada escenario por separado.
Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por dev-install;
configuración instalada sin anulaciones, DLL/español verificados y 188 archivos
protegidos conservados. DLL SHA-256
`352DA1CBB917A01C0B9D94C1D5668FA08A53B659851CB43A984393A8FFA9722C`.
Detalles: docs/radares-plantas-lowpass.md.

**Markers: lowpass en Focus, selección original (23 sep 2026, pendiente NVDA).**
El jugador confirma que 100 Hz se distingue y pide mantenerlo. Aclara que los
markers son sus Focus asignados. Tick filtra Focus1–7 de otras plantas a 100 Hz,
con pitch fijado por pulso y pan/volumen vivos. `[ / ]` recupera item1 original
sin filtro; Sonar.cpp vuelve a su comportamiento previo. Radares a 100 Hz.
Pasan 220 comprobaciones de plantas, 189 DSP/audio, 27 de selección/Tick y 48
regresiones de audio, con fronteras simuladas. La corrección Focus no queda
validada por la confirmación anterior del corte. Sin commit.
Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por dev-install;
188 archivos protegidos conservados. DLL compilada/instalada SHA-256
`4D8120899FCF725596149716DEBB0FB51327BE4ED885864DEA0BC37DF33C748A`.
Detalles: docs/radares-plantas-lowpass.md.

**Prueba de lowpass a 100 Hz (23 sep 2026, pendiente NVDA).**
A petición del jugador se reduce el corte predeterminado de 1000 a 100 Hz para
Alt+W/A/F/C/U y el pulso de `[ / ]`. Misma planta conserva PCM original y pitch
compensado; Focus periódicos sin cambios. CFG instalado sin anulación explícita.
220 comprobaciones de plantas con el nuevo valor pasan; 101 de DSP/audio pasan.
Medición con WAV instalados: neutrales -14,66 dB y bajas -5,99 dB de energía RMS
frente a los originales con pitches de la sesión; no sustituye prueba auditiva.
Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por dev-install;
188 archivos protegidos conservados. DLL compilada/instalada SHA-256
`58E5B665E32EEC51F5CFA44D67F9D6DC693456D136BDD304F5544C5C8DEA961E`.
Sin commit. Detalles: docs/radares-plantas-lowpass.md.

**Lowpass de neutrales y markers (23 sep 2026, pendiente NVDA).**
Alt+U incorpora grupos por planta nativa, anuncios solo de la planta del
observador y lowpass de 1000 Hz en otras plantas, con pitch fijado por pulso.
`[ / ]` filtra el item1 de otras plantas conservando su lectura identificativa.
Re/Av Pág restaura PCM original; Focus periódicos y construcción sin cambios.
Pasan 220 comprobaciones de plantas, 101 DSP/audio, 13 de selección y las
49.246 regresiones de radares más 48 de audio con fronteras simuladas.
Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por dev-install;
DLL/español verificados y 191 archivos protegidos conservados. DLL SHA-256
`B948269FC3C6BFC197F11E7601DEB5AC47E05B268DCB6DC5CDB2E6D523FFC96D`.
Sin commit. Detalles: docs/radares-plantas-lowpass.md.

**Radares por planta y lowpass (22 sep 2026, primera implementación, pendiente NVDA).**
Alt+W/A/F/C separan grupos por getFloor nativo y anuncian solo la planta del
observador. Otras plantas usan lowpass de 1000 Hz configurable, compensado por
la frecuencia real de DirectSound. Pitch/filtro se fijan por pulso; pan/volumen
siguen vivos. Subdivisión de grupos cacheados conserva turnos/cadencia. Markers,
neutrales y selección sin cambios. Pasan 176 comprobaciones de plantas, 89 de
DSP/audio, 49.246 regresiones de radares y 48 de selección con fronteras
simuladas. Release x64 v100 `/W4 /WX` sin errores/avisos, instalada mediante
dev-install; DLL/español verificados y 191 archivos protegidos conservados.
DLL SHA-256 `740A3A9FAD8A737513F72CFCC5915B665CE2D953B379457497B02044058C0D6D`.
Sin commit. Detalles: docs/radares-plantas-lowpass.md.

**Otros / Misc y cobertura del sonar (22 sep 2026, funcionamiento confirmado).**
Nueva decimotercera categoría tras Objetos recogibles: edificios físicos sin otra
clasificación y carteles; hasta 500 resultados con límite independiente. Conserva
exclusiones explícitas y asignaciones previas; permite reclasificar por ID FCS.
«Cerca» comparte BuildingCategory e incluye yacimientos. Quince modelos adicionales
de escaleras, con archivo y referencia local comprobados. Consultas incompletas y
recortes se anuncian; Inicio/Fin audita la clasificación e identifica Otros por FCS.
Preferencias persistentes por clave, incluidos ajustes anteriores de asentamientos.
Se conservan los cambios pendientes de Alt+1–8. No enumera piezas sin objeto propio.
221 comprobaciones específicas, 48 de teclas y 171 regresiones de acción por
idioma pasan. Release x64 v100 `/W4 /WX` sin errores/avisos, instalada mediante
dev-install; DLL/español verificados y 276 archivos protegidos conservados.
DLL SHA-256 `96EFB8B1BD92B9F44DE807BA716B0BEF45F434F6E1D3ED7761E4292A1FF7907E`.
Log 06:55:07–06:55:17: 46 Otros; Re/Av Pág recorre tiendas, alfombras,
estanterías, repisas, tanque y carteles con ID FCS; seis Muro Interior quedan en
navegación. Sin consultas parciales, excepciones ni fallos de voz/audio. El
jugador confirma el funcionamiento y autoriza commit; no valida cada modelo de
escalera, recorte ni configuración personalizada. Detalles: docs/sonar-otros.md.

**Alt+1–8: acceso directo a categorías del sonar (22 sep 2026, funcionamiento confirmado).**
Alt+1–8 seleccionan Neutrales, Hostiles, Recursos, Objetos interactuables,
Contenedores, Objetos recogibles, Edificios y Estructuras de navegación. Una
categoría vacía queda seleccionada y anuncia su nombre (`0 buildings`, `0
hostiles`, etc.); Re/Av Pág conserva su recorrido de elementos e Inicio/Fin su
recorrido de categorías no vacías.
Ocho claves configurables; 1–8 sin Alt conservan la selección nativa de Kenshi.
Pasan 48 comprobaciones de teclas predeterminadas/personalizadas y 171 regresiones
por idioma. Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por
dev-install; DLL/español verificados. DLL SHA-256
`96EFB8B1BD92B9F44DE807BA716B0BEF45F434F6E1D3ED7761E4292A1FF7907E`.
Log 06:55–07:02 confirma recuentos directos, incluidos `0 hostiles`, `0
resources`, `0 neutrals`, `0 interactable objects` y `0 containers`, y recorridos
posteriores con Re/Av Pág. Sin excepciones ni fallos de voz/audio. El jugador
confirma el funcionamiento y autoriza commit. Detalles: docs/pasos-iniciales.md.

**Radar de personajes aliados (22 sep 2026, funcionamiento confirmado).**
Alt+A anuncia miembros vivos y conscientes de la plantilla real del jugador
dentro de 100 m, excluido el observador, y solicita una ronda `ally1`; Alt+Mayús+A
activa el automático persistente. Agrupación de 25 m, consulta cada 2 s e inicios
separados 500 ms; canal independiente. El sonar completo pasa a Alt+L y sus
ajustes a Alt+Mayús+L, con migración en memoria de los dos valores históricos
exactos. Seis opciones configurables y diez claves bilingües. `ally1.wav` es PCM
mono de 16 bits a 48 kHz y se incluye en instalación/release. Release x64 v100
`/W4 /WX` compila sin errores/avisos; pasan 15 comprobaciones específicas y
8.191 regresiones de neutrales más 8.142 del vigía por idioma; siete del audio
real. Instalada por dev-install; DLL/español/ally1 verificados por SHA-256, DLL
`BB760C8507ED63FCE2B20A4AC02883E0390AE7108ECE449422568B73998E9F66`.
El jugador confirma el funcionamiento y autoriza el commit; no se ha revisado
todavía el log ni cada escenario por separado.
Detalles: docs/radar-aliados.md.

**Muros en el sonar (22 sep 2026, funcionamiento confirmado).**
Jugador señala omisión en Inicio/Fin. Log 03:10:25–03:10:38: el explorador detecta
Muro Corto Improvisado a 8–11 metros; recorrido 03:11 solo ofrece mesa/choza y
puerta, sin muros. BuildingCategory omite isAWall; el filtro genérico de edificios
utilizables está activo. WallBuilding::getUseableStuff devuelve NULL, contrastado
en Steam 1.0.65; isAWall devuelve this. BuildingTraits reconoce ahora isAWall en
Estructuras de navegación y elegibilidad compartida, después de las exclusiones;
no habilita decoraciones genéricas. Nueve comprobaciones compiladas de capacidades
y dos de precedencia pasan. Release x64 v100 `/W4 /WX` sin errores/avisos e
instalada por dev-install; DLL/español verificados y 272 archivos protegidos sin
cambios. DLL SHA-256 `2F721BF784D027BAEF92309B1BD90CED81717192BCCCA1EEC7800BF007560CB5`.
Log 03:39:07–03:39:17: cuatro estructuras; los tres primeros son los tres Muro
Corto Improvisado construidos, con handle propio, a 9–10 m; pulso y voz correctos.
En Estación de Paso reconoce también dos Muro Defensivo III Corto entre seis.
Sin excepciones ni fallos de voz/audio asociados. Jugador confirma y autoriza
commit; no valida exclusiones personalizadas ni cada tipo de pared.
Detalles: docs/construccion-accesibilidad.md.

**Muros y Ctrl+Intro (22 sep 2026, funcionamiento confirmado).**
El jugador comunica que parece funcionar. Log 02:54:52 fija inicio; 02:55:27
acepta tres piezas (0 → 3 planos); Ctrl+Intro a las 02:55:36 termina la cadena
y conserva 3 → 3. Confirmar a las 02:56:01 libera sesión/restaura teclado;
02:56:10 Manko san pasa a Construcción. Actividad normal después de las 03:00,
sin nueva excepción ni fallos Tolk/audio. Pendiente detalle de continuación:
alturas crecientes tras aceptar el tramo, rayos sin impacto y posición no
disponible a las 02:55:34; no perdió planos. El sonar posterior individualiza
las tres piezas construidas. Jugador confirma y autoriza commit. No acredita
Deshacer ni una unión nueva a otro muro.
Detalles: docs/construccion-accesibilidad.md. Las notas siguientes son historial.

**Cierre con Ctrl+Intro al terminar muro (22 sep 2026, corrección pendiente NVDA).**
Log 02:33:22 fija inicio; después hasta tres piezas de vista previa, pero cero
planos aceptados hasta 02:35:01. Volcado 02:35:07 vacío, ZIP antiguo: sin pila
del cierre. Se reproduce la recursión isBuildMode → SuppressNativeClicks →
Window → isBuildMode cuando hay cierre pendiente. La guarda usa ahora ventana
visible sin consultar otra vez el método interceptado. Se conserva el clic entre
las dos consultas nativas de modo previas al propietario. Frontera anterior
ocultaba la recursión; con ventana/hook reales reproduce seis fallos del código
anterior y pasa 29 comprobaciones corregidas. Evidencia: build/wall-finish-crash.
Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por dev-install;
DLL/español coinciden por SHA-256 y 279 archivos protegidos sin cambios. DLL:
`DDC3D7F916939B7303E0CD817E42E0D88C7D8E8F44C20906B24503238FB3EB8A`.
Pendiente NVDA y sin commit. Detalles: docs/construccion-accesibilidad.md.

**Muros encadenados (22 sep 2026, pendiente NVDA).**
El log 01:35 muestra rayos válidos pero la lectura excluía PREVIEW_WALL.
La lectura y el resultado esperan ahora a la actualización derivada: primer
Intro fija inicio, flechas extienden y otro Intro añade piezas mediante Kenshi.
Se relee el propietario porque la aceptación sustituye la vista previa.
Ctrl+Intro termina mediante clic derecho nativo, descarta el tramo no aceptado,
conserva planos y vuelve al catálogo; Confirmar los aplica. Retroceso conserva
Deshacer nativo. Lector de estado acotado a Steam 1.0.65 y validación agregada
nativa; no se fuerzan colocaciones. 22 comprobaciones del flujo, 11 del lector
y 10 de teclas pasan con frontera simulada; nueve claves bilingües.
Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por dev-install;
DLL/español verificados y 279 archivos protegidos conservados. DLL SHA-256:
`430EB2A082E10DCF9A0E9555D5BB96F286883C22F37E1B2BA0EC10449AA4AF6B`.
Pendientes inicio, tramo, continuación, rechazo, deshacer, terminar y confirmar
en partida con NVDA. Sin commit. Detalles: docs/construccion-accesibilidad.md.

**Construcción: aviso de encuadre del cursor (22 sep 2026, pendiente NVDA).**
Las flechas ya distinguen un punto fuera del encuadre de cámara ausente o
proyección indeterminada; W cero no prueba que esté detrás. Dos claves bilingües
aclaran que se habla del cursor solicitado, no del modelo visible. Diagnóstico
con coordenadas y motivo, limitado por petición durante el rayo. 18 comprobaciones
de proyección con frontera simulada pasan. No habilita muros encadenados ni
demuestra un error matemático en las capturas anteriores. Sin commit.
Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por dev-install;
DLL/español verificados por SHA-256 y 279 archivos protegidos conservados.
Detalles: docs/construccion-accesibilidad.md.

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


This file provides guidance to Codex (Codex.ai/code) when working with code in this repository.

## Qué es este proyecto

**Walking Through the Black** — mod de accesibilidad para jugadores ciegos de *Kenshi*.
Cuarto proyecto de una serie: sigue a *Fear & Hunger 1*
(`D:\repos\project_accessibility`, terminado), *Graveyard Keeper*
(`D:\repos\grabeyard_keeper_accessibility`) y *The Unseen Banner* / Battle Brothers
(`D:\repos\battle brothers`), de donde se portan directamente los patrones de voz,
sonar, localización e instalación.

El idioma del proyecto es el **español** (docs y conversación). Los textos que el mod
**dice** al jugador son **inglés por defecto**, traducibles vía `L10n`. Los mensajes de
commit, **en inglés**.

**Hecho por ciegos y para ciegos, y eso ordena el trabajo.** Quien dirige el proyecto y
quien verifica cada cambio es un jugador ciego. No es un dato sobre el público: es la
restricción que decide el **orden** de las fases. Un desarrollador vidente puede
construir algo y llegar hasta ello con el ratón para probarlo, así que puede ordenar el
trabajo por valor o por esfuerzo. Aquí **no se puede alcanzar nada que el mod no haya
hecho alcanzable antes**. En Kenshi una conversación se abre con clic derecho sobre un
personaje, así que el diálogo no se puede probar —ni usar— mientras no funcionen
percibir el entorno, desplazarse hasta un objetivo y darle una orden. La cadena es
**percibir → desplazarse → apuntar → interactuar**, y ningún eslabón se salta ni se
adelanta.

Al planificar, la pregunta de cada paso no es «cuánto vale» sino: *con lo que ya existe,
¿puede un jugador ciego llegar hasta lo que este paso mejora?* Si la respuesta es no, va
después.

**El juego original no se toca.** Todo lo que el mod aporta vive en
`Kenshi\mods\WalkingThroughTheBlack\`. Las únicas tres escrituras fuera de esa carpeta
son una línea en `Plugins_x64.cfg`, otra en `data\mods.cfg` y el `OpenSettingOnStart`
de `RE_Kenshi.ini` —la ventana de ajustes de RE_Kenshi solo se cierra con el ratón, así
que para este jugador no se cierra—, las tres con copia de seguridad, idempotentes y
registradas en un manifiesto.

**Licencia: GPL-3.0**, y no es negociable: el plugin enlaza contra KenshiLib, que es
GPLv3 y exige que sus plugins también lo sean.

### Las tres formas del nombre — no inventar variantes

| Uso | Forma |
|---|---|
| Texto para humanos, voz, README | `Walking Through the Black` |
| Identificador técnico: carpeta de mod, `.dll`, `.mod`, manifiesto | `WalkingThroughTheBlack` |
| Nombres cortos: `.bak`, prefijos de log | `wttb` |

## Estado actual (8 sep 2026)

**Equipar Juncoarco en ranuras de arma (21 sep 2026, funcionamiento confirmado).**
Log 08:37:07–08:37:27: Pack ofrece hip 7×1 y back 10×2 al Juncoarco; hip no
puede alojar un objeto de dos filas y back vacío también se rechaza. La ruta
usaba hasRoomForItem, ajena al contrato nativo de equipamiento y falsa incluso
para la sección vacía. Pack filtra ahora el menú por itemWidth/itemHeight y, al
ejecutar, usa para equipo compatibilidad, sección vacía y huella, como
Inventory::equipItem; las demás secciones conservan hasRoomForItem. Ocho
comprobaciones de frontera distinguen Juncoarco y Wakizashi en 10×2/7×1 y
reproducen el falso rechazo genérico. Release x64 v100 `/W4 /WX` compilada sin
errores/avisos e instalada por dev-install; DLL compilada/instalada SHA-256
`4DE80247FAAD14A434CE125454D6D85251C41F6E9ADCC37899F786285BAD495B`.
Log 08:54:15–08:54:22: el menú ofrece solo Back para el Juncoarco 6×2; la
comprobación del destino da habilitado, compatible, huella y espacio válidos y
la lista reconstruida lo marca equipado. A las 08:55:29–08:55:33 ofrece ambas
ranuras para un Wakizashi 6×1 y lo equipa en hip. Sin rechazos ni excepciones
del mod. El jugador confirma el funcionamiento y autoriza el commit. Detalles:
docs/inventario-movimiento.md.

**Soltar pilas desde una mochila (21 sep 2026, funcionamiento confirmado).**
Log 08:15:46/08:16:02: Pack revalida la Mochila de Madera equipada de Caitlin,
pero no consigue soltar sus cinco Placas de Hierro; la pila permanece en
backpack_content. La ruta llamaba primero CharacterHuman::dropItem, que limpia
isInInventory, y después intentaba retirar la fila de la mochila; la retirada
nativa rechaza un ítem cuya marca ya está limpia. Para contenedores, Pack retira
ahora la pila primero sin destruirla y después solicita al personaje su colocación
física. Si no llega al suelo, devuelve la pila a sus coordenadas originales.
Siete comprobaciones de frontera reproducen el fallo anterior y validan éxito,
restauración y fila obsoleta. Release x64 v100 `/W4 /WX` compilada sin
errores/avisos e instalada por dev-install; DLL compilada/instalada SHA-256
`66FB2304765C60E3338BD4B120CA680F827D3AEAFC6738B4CF94A8F120979E1B`.
Log 08:26:39 y 08:29:52 confirma pilas soltadas desde la Mochila de Madera;
08:30:04, 08:31:37 y 08:31:51 confirman la ruta del inventario principal.
Todos quedan onGround=1 y fuera de origen, sin restauraciones ni excepciones.
Dos recorridos adicionales a las 09:09:26 y 09:09:29 conservan el mismo
resultado. El jugador confirma el funcionamiento y autoriza el commit. Detalles:
docs/inventario-movimiento.md.

**Mochila de madera: falso cambio de inventario (21 sep 2026, funcionamiento confirmado).**
Log 07:50:47/07:51:00: mover Material de Construcción a la mochila de Manko san
falla en la pertenencia del destino; reabrir reproduce el fallo antes de retirar
el objeto. El lector encuentra la mochila en backpack_attach, pero la consulta
agregada Inventory::hasItem la rechaza. Pack revalida ahora origen/destino contra
las secciones nativas actuales mediante InventorySection::hasItem y registra
la sección encontrada. Siete comprobaciones simuladas pasan; la guarda anterior
reproduce el rechazo. Release x64 v100 `/W4 /WX` compilada sin errores/avisos.
DLL compilada/instalada SHA-256
`09E056419F0631755AED5B52C90B1913FD204EAB1DED68D7D322FCDE6A71356A`.
Log 08:05:40/08:05:45: dos unidades pasan del inventario principal a la pila
de la mochila, que crece de 2 a 3 y a 4; la mochila se revalida en
backpack_attach y todos los anuncios de Tolk tienen éxito. Sin excepciones ni
rechazos. El jugador confirma el funcionamiento y autoriza el commit; el log no
incluye traslado de vuelta ni valida origen en contenedor. Detalles:
docs/mochila-pertenencia.md.

**Alt+Intro: robo nativo; G: movimiento (21 sep 2026, funcionamiento confirmado por el log).**
Los objetos soltados pueden conservar propietario ajeno; 15 intentos del log
produjeron tarea 29 en lugar de recogida. Alt+Intro presta Alt/highlight al
productor nativo y G ocupa la ruta anterior de Go to, en sonar, Alt+A,
explorador y favoritos. Migra solo el antiguo valor predeterminado de Go to.
171 comprobaciones por idioma de acción y 18 predeterminadas, 21 personalizadas
y 18 de migración de teclado pasan con frontera simulada. Release x64 v100
`/W4 /WX` sin errores/avisos e instalada por dev-install; DLL compilada/instalada
SHA-256 `08D3AD545F3C014400E07F4311FFEC9D70B03A7B9EAB924C3BD3F4A250D614A4`.
Log 05:21–05:33: G sobre unas Botas Samurái conserva las 17 filas y produce
tarea 29, movimiento; Alt+Intro sobre el mismo identificador produce tarea 3,
recogida, y el sonar baja a 16. El Protector del Corazón
`34807-994750976-0-0-3` fue recogido, soltado desde el inventario y recogido de
nuevo con Alt+Intro; la tarea terminó normalmente. Sin excepciones ni fallos de
acción o Tolk. Pendiente confirmación auditiva explícita del jugador y las rutas
Alt+A/explorador/favoritos. Detalles: docs/recogida-objetos-soltados.md.

**V/Mayús+V: filas visibles omitidas (21 sep 2026, funcionamiento confirmado).**
Las capturas y el log 02:12–02:13 muestran dos pérdidas distintas. V obtenía
`Estado: Defensivo` y `Objetivo: Sin objetivo` desde `StateText`, pero añadía
solo Carga a la segunda sección; ahora conserva las tres filas antes de las seis
estadísticas. Mayús+V leyó las siete filas del HUD de la Mesa de Investigación
Pequeña, pero omitió el Libro x3 de la ventana de inventario que abrió la propia
selección nativa; ahora copia las pilas del inventario solo si ventana, inventario
y dueño coinciden. No ejecuta Mostrar investigación ni Organizar desde la lista.
373 comprobaciones de secciones y 138 por idioma de TargetInfo pasan con frontera
simulada. Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por
dev-install; DLL compilada/instalada SHA-256
`748E5972BAB1D11544BB9E94E39D929E160B7A8465215EE810E318A6437EC8A0`.
El jugador confirma que todo funciona bien y autoriza el commit. Detalles:
docs/estadisticas-objetivo-fidelidad.md.

**Mayús+V: nombre de registro del aviso de esclavitud (21 sep 2026, pendiente NVDA).**
La prueba real 02:02–02:03 seguía sin decir Esclavo y añadía datos parciales.
El lector confundía el widget `BountyText` con el panel registrado `BountyPanel`.
Constructor nativo contrastado: creación 0x14072D5B3–0x14072D5DE, alta en mapa
0x14072D690–0x14072D6BD. Getter corregido, guardas conservadas y diagnóstico
desglosado. La frontera anterior repetía la suposición; corregida, reproduce
16 fallos con el nombre antiguo y pasa 137 comprobaciones por idioma con el
nuevo. Captura/log: build/slave-banner/wrong-panel-name.*.
Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por dev-install;
45 archivos protegidos conservados. DLL compilada/instalada SHA-256
`63199B1EC5B51F38C2442D660EFD8CD26CF31D574CD5776C5854CB30F160161E`.
Detalles: docs/estadisticas-objetivo-fidelidad.md. Sin commit.

**Mayús+V: aviso nativo de esclavitud (21 sep 2026, pendiente NVDA).**
La captura del Jefe de la Polvareda muestra [ESCLAVO]; el log 01:48:16 confirma
que faltaba entre las 24 filas leídas. TargetInfo añade `BountyText` como primeras
filas y conserva la descripción nativa con D. Incluye los estados/recompensa
que Kenshi muestre allí, sin inferencias por nombre, facción ni grilletes.
Visibilidad propia/heredada e identidad completa; panel visible incompleto o
ajeno produce datos parciales sin perder el resto. 136 comprobaciones por idioma
pasan con frontera simulada; retirar la lectura reproduce 24 fallos.
Release x64 v100 `/W4 /WX` sin errores/avisos e instalada por dev-install;
45 archivos protegidos conservados. DLL compilada/instalada SHA-256
`71DBD2E4D3142435F540802AC4CBFFB869E556BDDF68C4B76E4773A10C06B7FB`.
Detalles y prueba pendiente: docs/estadisticas-objetivo-fidelidad.md. Sin commit.

**Revisión de radares y Alt+M (21 sep 2026).**
La migración del Alt+F antiguo admite mayúsculas y espacios válidos, conservando
otras asignaciones. Errores de consulta, audio y guardado distinguen bajas de
personajes peleando en ambos idiomas. La documentación aclara que los 500 ms
son por radar y que pueden sonar simultáneamente.
El jugador confirma Alt+M: log 01:31:11, menú de shu-shu con siete Focus y Tolk
correcto; cierre 01:31:14 y teclado restaurado. El CFG usa el valor por defecto,
por lo que esa prueba no acredita la migración ni los nuevos errores hablados.
Pasan 12 casos de migración, 16 comprobaciones de errores por idioma, las 8.275
de radares por idioma y las 58 de audio. Release x64 v100 `/W4 /WX` compilada
sin errores/avisos e instalada por dev-install; DLL/español verificados y
44 archivos protegidos conservados. DLL SHA-256
`2622E7022F25A44C5DF8989EBAA8DE13AC85271FB3AB107D1C0AE3ED3FEEBDD8`.
La revisión de mensajes queda pendiente NVDA, sin commit.
Detalles y comprobaciones: docs/radar-combates.md.

**Alt+C / Alt+F: bajas y combates separados (21 sep 2026, pendiente NVDA).**
Alt+C y el automático de Alt+Mayús+C incluyen solo muertos, moribundos e
inconscientes y reproducen dead1; excluyen peleando. Alt+F informa solo de
personajes conscientes peleando y reproduce combat1; Alt+Mayús+F activa su radar
automático independiente. Ambos interruptores persisten por separado y pueden
coexistir con voces y turnos propios. Los estados
solapados se asignan solo a bajas con prioridad muerto → muriendo → inconsciente.
El menú de favoritos/markers pasa de Alt+F a Alt+M; las configuraciones antiguas
que conservan exactamente Alt+F se migran en memoria, sin tocar otras
personalizaciones. 8.275 comprobaciones por idioma pasan con frontera simulada,
incluidas las 32 combinaciones de estados, persistencia independiente y ausencia
de repetición de Alt+F cuando su automático está apagado; 58 comprobaciones del
reproductor validan propietarios de audio independientes. Release x64 v100 /W4
/WX compilada sin errores/avisos e instalada por
dev-install; DLL compilada/instalada SHA-256
2C8AA1854ABAFBE97DBA30C2A7277E78D2BAAB37ED770002087A111603421423.
Falta confirmar voz y dead1/combat1 espacial con NVDA; apertura/cierre de Alt+M
confirmados en la sesión 01:31 descrita arriba.
Detalles: docs/radar-combates.md.

**{ / }: acceso directo a aliados de todos los escuadrones (21 sep 2026, pendiente NVDA).**
Las llaves fijan el sonar integrado en Aliados y recorren en ambos sentidos
`getAllPlayerCharacters()`, sin radio y omitiendo solo al observador como la
categoría existente. Conservan orden por distancia, vuelta, pulso espacial,
voz, descripción, estadísticas y acciones. Al entrar desde otra categoría no
reutilizan su objetivo. Nuevas claves configurables `key_sonar_ally_previous/next`
con valores Mayús+[/]; los corchetes simples conservan los favoritos.
Inicio/Fin omiten Aliados y categorías vacías; Alt+A conserva las doce categorías.
Re/Av Pág permanece igual. 16 comprobaciones de teclas
predeterminadas, 19 personalizadas y 167 por idioma de acción/localización pasan.
Release x64 v100 /W4 /WX sin
errores/avisos e instalada por dev-install; DLL compilada/instalada SHA-256
C515826AF5D16C841F9B95ACA8BABCF05F80ED7EC283028EFE7E9067B8780C9A.
Falta recorrer varios escuadrones en ambos sentidos y comprobar acciones con NVDA.
Detalles: docs/sonido-seleccion-sonar.md.

**Mayús+Intro: trabajos permanentes (20 sep 2026, funcionamiento confirmado).**
Intro conserva la acción puntual; Mayús+Intro presta Shift durante el mismo clic
derecho nativo para que Kenshi añada las acciones compatibles a Jobs. Funciona en
sonar integrado, Alt+A, objetos del explorador y favoritos. Dentro del menú abierto
con Ctrl+Intro, Mayús+Intro confirma también una acción concreta con Shift. Alt+Intro
continúa siendo solo Go to. Sin escritura directa de permajobs; restauración RAII en
excepción/carga y log del modificador real. El alta permanente evita a veces
`Character::addOrder`; se comparan los Jobs nativos de todos los seleccionados antes
y después y se anuncia el nombre del Tasker y su sujeto. 167 comprobaciones por idioma
de acción predeterminada y 129 por idioma del menú contextual pasan con frontera
simulada. Release x64 v100 /W4 /WX compilada con cero avisos/errores e instalada;
DLL compilada/instalada SHA-256 E5BEEC17B010D63EB78D49622447B4277010A2A8D36DC2F1D2AC2334FB1D4A02.
Log 21:41:44 confirma alta y anuncio de «Acarreando: Depósito: Cobre»; Mayús+J muestra
el Job como segunda fila de shu-shu y conserva el anterior. Sin errores ni fallos de
voz. No acredita fila concreta, selección múltiple, repetición ni rechazo nativo.
Jugador confirma de oído y autoriza commit. Detalles: docs/accion-predeterminada.md.

**Tareas permanentes (20 sep 2026, funcionamiento confirmado).**
Mayús+J abre la lista nativa del personaje principal; flechas recorren,
Ctrl+arriba/abajo reordena mediante arrastre nativo y Suprimir llama al handler
original de la X. Texto/objetivo nativos, foco conservado y resultado revalidado.
J pulsa el botón Tareas de la selección y relee su estado; el ejecutable local
no asignaba tecla a toggle_jobs. Configuración y pausa conservadas, identidades
completas, barreras y guardas de carga/foco/HUD. 70 comprobaciones por idioma
con frontera simulada y 10 de teclas personalizadas pasan. El jugador confirma
funcionamiento y autoriza el commit tras revisar el log: apertura, lectura,
borrado de ambas tareas de Majjno y cierre con teclado restaurado, 04:21–04:22.
Sin errores, excepciones ni fallos de voz registrados. El log no contiene
reordenaciones ni alternancias de J; no valida cada escenario por separado.
Contrato nativo y pruebas: docs/tareas-permanentes.md.
Release x64 v100 /W4 /WX sin errores/avisos e instalada por dev-install;
DLL/español verificados por SHA-256 y 25 archivos protegidos conservados.

**Recompensa en V y S (17 sep 2026, funcionamiento confirmado).**
V la incorpora como primera fila tras la cabecera; S la añade después del objetivo.
Ambas usan el productor nativo de etiqueta/cantidad; sin recompensa, sin frase.
Nueve comprobaciones simuladas y 35 regresiones de destino por idioma pasan.
El jugador confirma funcionamiento y autoriza el commit, sin detallar escenarios individuales. Detalles: docs/recompensa-personaje.md.

**S y selección: destino breve (17 sep 2026, funcionamiento confirmado).**
MOVE_CUS_ORDERED anuncia «A 400 metros al noreste» desde el personaje actual.
Orden/sujeto nativos coincidentes, getter getLocation, rumbo y escala Bearings;
funciona en pausa. Otros objetivos/datos ausentes conservan el texto del HUD.
35 comprobaciones y 163 regresiones por idioma con frontera simulada pasan.
Log 19:21–19:23: Fedor pasa de 515 a 469 metros al sur; nuevo destino a 206
metros al noroeste. Sin excepciones ni fallos de voz. Jugador confirma y autoriza
commit; no valida cada escenario por separado.
Detalles: docs/estado-destino-movimiento.md.

**Prospección accesible (17 sep 2026, funcionamiento confirmado; commit autorizado).**
Capturas/log confirman apertura nativa tras P. El lector separa ambos
datapanels, une Ambiente y empareja cada botón de recurso con su cifra y estado
seleccionado; dos secciones, seis y cinco filas. Intro revalida
y pulsa el botón nativo, luego relee; cierre y visibilidad corregida conservados.
Log 03:05–03:15: cinco aperturas, cuatro cierres con teclado restaurado y selección
Cobre/Agua/Cobre; captura final coincide con las cinco cifras y el mapa cambia.
Sin excepciones ni fallos de voz. 19 comprobaciones del lector y 20 de teclas con
frontera simulada pasan. Mapa espacial aún sin adaptación. Sin hooks/offsets nuevos.
El jugador confirma funcionamiento y solicita el commit; no valida cada escenario
por separado. Evidencia y límites: docs/prospeccion.md.
Release x64 v100 /W4 /WX sin errores/avisos e instalada mediante dev-install;
DLL/español verificados y 24 archivos protegidos conservados.

**Prospección: ventana oculta confundida con abierta (17 sep 2026, corrección pendiente NVDA).**
Log 02:34:40: Cursor entra al cargar sin solicitud de P; raíz con visibilidad
heredada, descendientes ocultos y cero elementos. Captura sin ventana visible.
Detección y seguimiento exigen ahora getVisible y getInheritedVisible mediante
visibilityTest; el cierre nativo deja de retener al lector. Log separa ambos
estados. Pendiente cargar sin P, apertura real, cierre y reapertura; sin commit.
Release x64 v100 /W4 /WX sin errores/avisos e instalada por dev-install;
DLL/español verificados y 24 archivos protegidos conservados.
Evidencia y límites: docs/prospeccion.md.

**P: primera apertura de prospección (17 sep 2026, pendiente NVDA/visual).**
Controles instalados sin asignación de prospección ni uso de P; key_prospect=p
solicita el botón nativo OrdersProspectButton. Al aparecer, la ventana original
se reconoce por cuatro controles del layout y recibe Cursor con protección de
teclado y widgets destruidos. Retroceso emite el evento nativo close; lectura y
secciones genéricas, sin interpretación del mapa. Volcado de árbol con captions,
estados y geometría. Sin hooks ni offsets nuevos; pausa nativa conservada.
Falta comprobar apertura, lectura, cierre y contenido real. Sin commit.
Release x64 v100 /W4 /WX compilada e instalada mediante dev-install; DLL/español
verificados y 24 archivos protegidos conservados. 20 comprobaciones de teclas
pasan; no ejecutan widgets ni callbacks de Kenshi. Tres claves bilingües.
Detalles: docs/prospeccion.md.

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


**Mayús+V: fidelidad al HUD (16 sep 2026, pendiente NVDA).**
Se sustituyen cálculos de personajes por captions nativos tras selección y dos
actualizaciones de UI: NameText, HealthText, estado, estadísticas y barras.
Conserva etiquetas dinámicas, modificadores, hambre y condición de edificios.
H comparte el lector de barras; salida/progreso solo con ventana del mismo dueño.
109 comprobaciones de TargetInfo y 60 de H por idioma pasan con frontera simulada;
no validan los productores reales. Release x64 v100 /W4 /WX sin errores/avisos,
instalada mediante dev-install; DLL/español coinciden por SHA-256 y nueve archivos
protegidos conservan hashes. Sin commit; pendiente confirmación auditiva con los
seis objetivos. Detalles: docs/estadisticas-objetivo-fidelidad.md.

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


**Norte geográfico: cámara y regiones (15 sep 2026, commit autorizado).**
Prueba 16:57: cámara de 172 a 0 grados brutos, voz norte y flecha azul hacia
abajo del mapa; vecinos mantienen los mismos rumbos tras girar. Referencia
común invertida 180 grados. El valor predeterminado de sonar_north_offset_degrees
pasa a 180: -Z norte, +X este; valores explícitos conservados. Giros encajados
ya comparten la calibración; relojes, estéreo y movimiento relativo conservados.
La frontera anterior repetía el error de referencia. El caso de captura/log
reproduce el fallo previo; 66 comprobaciones por idioma, 2 de versión y 8 de
teclas/calibración pasan con frontera simulada. Release x64 v100 /W4 /WX con
cero avisos/errores e instalada mediante dev-install; DLL/español coinciden y
93 archivos protegidos conservados. El jugador confirma norte de cámara con
una captura cuya flecha apunta arriba y autoriza el commit. No detalla cada
vecino, giro ni carga por separado.
Evidencia y estado de instalación: docs/regiones.md.

**Z: bioma/región y Mayús+Z: regiones adyacentes (15 sep 2026, pendiente NVDA).**
Z distingue bioma de terreno y región geográfica en el cursor del explorador;
flechas y Alt+A comparten etiquetas. Mayús+Z abre lista hablada de vecinos por
fronteras de sectores nativos, con rumbo a la frontera más cercana desde el
cursor. Arriba/abajo recorren; Intro repite; Retroceso/Mayús+Z cierran con Modal.
Array y nombres contrastados en Steam 1.0.65; lectura protegida, identidades
completas, exclusión de NONE y contactos solo por esquina, aviso de datos
parciales. Guardas de carga anidada, generación, foco y reinicio. 51 comprobaciones
por idioma con frontera simulada, dos de ejecutable incompatible y seis de teclas
personalizadas pasan; nueve claves bilingües y parámetros coinciden;
163 regresiones por idioma de acción nativa pasan. Release x64 v100 /W4 /WX
sin errores/avisos e instalada mediante dev-install; DLL/español coinciden por
SHA-256 y 93 archivos protegidos conservan hashes. Sin confirmación en el juego
ni commit. Detalles: docs/regiones.md.

**Acciones nativas confirmadas (15 sep 2026; commit autorizado).**
El jugador confirma que funciona tras corregir el cierre del lector de nombres
y solicita el commit. Intro ejecuta/anuncia la acción nativa, Alt+Intro solicita
Go to y Ctrl+Intro abre el menú contextual visible. El nombre se obtiene por
getters nativos, sin leer el campo TaskData mal descrito por el SDK. Release
x64 v100 /W4 /WX sin errores/avisos e instalada; 163 comprobaciones por idioma,
regresión del lector anterior reproducida y 92 archivos protegidos conservados.
La confirmación no detalla por separado cada objetivo, estado ni selección.
Historial, evidencia y límites: docs/accion-predeterminada.md. Las notas
siguientes conservan el diagnóstico y las pruebas anteriores.
**Cierre al anunciar la acción nativa (15 sep 2026, corrección pendiente NVDA).**
Volcado 01:40:29: lectura nula en DLL+0xb0492, Text::StripMarkup, tras ataque nativo
sobre Esclavo Débil con cuatro seleccionados. TaskText leía description en
TaskData+0x128 según el SDK/v100; el juego la guarda en +0x138. Confirmado
con DLL, getter nativo y offsetof real. Se usan Tasker::key/getDescription y,
para el objetivo actual coincidente, AITaskSytem::getCurrentGoalString.
La frontera anterior simulaba mal el campo. La revisada detecta el lector
anterior y pasa 163 comprobaciones por idioma con el nuevo. La consulta ABI
no ejecuta la partida. Intro/Alt+Intro/Ctrl+Intro conservados; pendiente NVDA.
Release x64 v100 /W4 /WX compilada sin errores/avisos e instalada mediante
dev-install; DLL/español coinciden y 92 archivos protegidos conservados.
Evidencia: docs/accion-predeterminada.md y build/crash-20260915.
**Intro: nombre nativo y Alt+Intro para Go to (15 sep 2026, pendiente NVDA).**
El jugador confirma la acción por defecto anterior. Log 01:02/01:08: primeras
ayudas sobre Edden y Paul, antes anunciadas de forma genérica. Se lee ahora
TaskData::description de la orden nativa con tarea/sujeto coincidentes; sujeto
copiado antes del callback y repetición del grupo reducida a un anuncio.
Alt+Intro solicita movimiento desde sonar, Alt+A, objetos del explorador y
favoritos; Intro numérico incluido y key_sonar_go_to configurable. Ctrl+Intro
conserva el menú sostenido. Movimiento puntual con modificadores restaurados.
156 comprobaciones por idioma de acción/texto/puente, 21 de teclas, 36 de
movimiento; regresiones 127 por idioma de contexto y 2.176 de inventarios pasan.
Release x64 v100 /W4 /WX sin errores/avisos e instalada por dev-install;
DLL/español coinciden y 92 archivos protegidos conservan hashes. Frontera
nativa simulada; falta NVDA. Detalles: docs/accion-predeterminada.md.
**Intro: acción nativa por defecto (14 sep 2026, pendiente NVDA).**
Intro sobre objetivos del sonar, Alt+A, explorador y favoritos pasa por
characterSelected/itemSelected/buildingSelected. Kenshi decide tarea y
receptores: incluye recoger objetos sin opciones en el menú sostenido.
Préstamo sincrónico del flanco derecho y modificadores, restauración ante
excepciones/cargas anidadas; identidades copiadas y observador local al hilo.
Personajes/ítems sin orden no reciben Go to como sustitución; edificios sin
interacción y puntos del explorador conservan movimiento. Loot adopta solo
la pareja nativa visible, sin repetir apertura ni cambiar selección. Ctrl+Intro
conserva el menú sostenido. 134 comprobaciones por idioma del despacho/puente,
127 por idioma del menú y 2.176 de inventarios pasan con frontera simulada.
No validan tareas ni productores en el juego. Release x64 v100 /W4 /WX sin errores/avisos e instalada por dev-install; DLL/español coinciden por SHA-256 y los 104 archivos protegidos conservan sus hashes. Detalles y límites en
docs/accion-predeterminada.md. Sin commit; pendiente confirmación auditiva.
**Re/Av Pág: pulso espacial de selección (15 sep 2026, funcionamiento confirmado).**
Cada selección de un elemento del sonar integrado reproduce item1.wav una vez,
antes de solicitar la lectura. Reutiliza MarkerMath/MarkerAudio y los ajustes
marker_*: posición desde el personaje, orientación de cámara, estéreo angular,
tono delante/detrás y volumen por distancia. Canal SonarSelection independiente;
la siguiente pulsación corta el pulso anterior, sin cola ni repetición automática.
Categorías vacías no suenan; sin posición/orientación válida se conserva la voz.
Menús, pérdida de acceso al mundo y Reset detienen el sonido. El WAV original
PCM mono de 16 bits a 44.100 Hz se conserva, incluido en instalación y empaquetado.
48 comprobaciones del reproductor con WAV reales y controlador simulado pasan;
no prueban la entrada de Kenshi ni la percepción con NVDA. El 15 sep el jugador
confirma que funciona bien y autoriza el commit, sin detallar escenarios individuales.
Release x64 v100 /W4 /WX sin errores ni avisos; instalada mediante dev-install.
DLL, español, item1 y combat1 verificados por SHA-256; 88 archivos protegidos
conservan sus hashes. combat1 adaptado a mono con autorización; original guardado.
Detalles: docs/sonido-seleccion-sonar.md.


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


**Mayús+V: selección visual y edificios (14 sep 2026, funcionamiento confirmado).**
TargetInfo solicita selectObject(object, false), común al clic izquierdo nativo,
y selectedObjectsChanged antes de leer. Personajes conservan sus filas; edificios
y yacimientos leen captions/tooltips de los paneles nativos por dueño y geometría.
D describe; no ejecuta botones. Admite redirección nativa a puerta e inventario
automático. Cerrar conserva selección visual; S, salud y V restauran el propio
mediante objectSelected(true), conservando el grupo. Identidades completas sin
hand::operator==, cargas anidadas y generación de apertura protegen callbacks.
Contratos contrastados en Steam 1.0.65. 117 comprobaciones por idioma con frontera
simulada pasan; no prueban productores ni visibilidad real de cada edificio.
Release x64 v100 /W4 /WX sin errores/avisos e instalada por dev-install;
DLL/español coinciden por SHA-256 y 112 archivos protegidos conservan sus hashes.
El jugador confirma funcionamiento y autoriza commit. Log 16:18–16:42: cinco
selecciones aplicadas coinciden; Casa-L, Casa de Tormenta Vieja, Puerta Defensiva II
y Alfredin. Dos cierres por pérdida de foco; sin fallos de apertura, excepciones
ni errores de voz. No valida cada edificio/entrada por separado. Evidencia y
límites: docs/estadisticas-objetivo.md.

**V y Mayús+V: nombre y facción en cabecera (14 sep 2026, revisión confirmada).**
V comienza por nombre y facción del personaje propio, antes de sección/recuento.
El título de TargetInfo incluye también ambos datos del objetivo. Se reutilizan
CharacterFaction y character.details; instantáneas de texto y aviso de dato ausente.
La fila final de facción de Mayús+V se conserva. Release x64 v100 /W4 /WX sin
errores/avisos e instalada por dev-install; DLL/español verificados y 115 archivos
protegidos conservados. El jugador confirma la revisión y autoriza todos los
commits pendientes, sin detallar escenarios adicionales de prueba.
docs/acciones-personaje.md y docs/estadisticas-objetivo.md.

**Menú M, Facción e IA (14 sep 2026, funcionamiento confirmado).**
M abre la ventana nativa en Mapa y el selector hablado; izquierda/derecha o
Re/Av Pág cambian la pestaña visible e Intro entra. Facción: relaciones,
nombre editable nativo y contratos/eventos; IA: nueve casillas y formación
mediante callbacks nativos, revalidación y lectura posterior. Edición del nombre
con cuatro eventos prestados, Intro confirma/Escape cancela; M escribe y
Retroceso borra. Research/Squads comparten Modal mediante MapAccess: saliendo
desde M vuelven al selector; T/Mayús+S conservan entrada y cierre directos.
Mapa geográfico/Fabricación/Diálogo aún sin contenido adaptado. Manage Contract
solo solicita el callback: no afirma renovación. 92 comprobaciones del
coordinador por idioma, 122 de Squad por idioma y 200 de Research entre ambos
idiomas pasan con frontera nativa simulada. 28 claves bilingües coinciden.
Release x64 v100 /W4 /WX sin errores/avisos e instalada por dev-install;
DLL/español coinciden por SHA-256 y 116 archivos protegidos conservan hashes.
El jugador confirma funcionamiento y autoriza commit. Log 14:17–14:23 sin errores, excepciones ni fallos de voz; lectura de Facción/IA, edición del nombre y retorno de Squads. Límites de la prueba en el documento.
Detalles y controles: docs/map-faccion-ia.md.

**M y T: apertura de investigaciones solo con T (14 sep 2026, pendiente NVDA).**
ResearchAccess deja de abrir automáticamente al observar la ventana nativa compartida.
Solo Keys::Research inicia la sesión; Screen exige además la pestaña seleccionada
ResearchTab. M conserva toggle_map, T conserva key_research=t; sin cambiar controles
ni CFG del jugador. Pendiente probar M antes/después de T y cierre con T/Retroceso.
Sin commit. Detalles: docs/research-accesibilidad.md.

**V: acciones del personaje propio (14 sep 2026, revisión confirmada).**
Tercera sección con izquierda/derecha; arriba/abajo elige, D explica e Intro
solicita una acción puntual solo al personaje principal y cierra V. Primeros
auxilios, reparaciones, férulas, ganzúa/herramientas/fuerza en grilletes,
soltar pasajero, levantarse y escapar de jaula, según oferta nativa.
SelfActions usa un ContextMenu temporal construido/destruido por Kenshi en
la llamada de UI. Steam 1.0.65 sí rellena orders en showContextMenu; la nota
histórica de Sonar no es un contrato general. Reconsulta al confirmar y exige
identidades completas de actor, objetivo y grilletes/jaula; soltar exige enlaces
recíprocos. Character::addOrder conserva requisitos y evita difusión al grupo.
172 comprobaciones del código real con frontera simulada pasan en inglés/español;
no prueban widgets ni tareas ejecutadas en Kenshi. Release x64 v100 /W4 /WX sin
errores/avisos e instalada por dev-install; DLL/español coinciden por SHA-256 y
129 archivos protegidos conservan hashes. El jugador confirma la revisión y
autoriza todos los commits pendientes; no documenta cada una de las nueve acciones.
Detalles, contratos y estado de compilación/instalación: docs/acciones-personaje.md.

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


**Estados automáticos solo del seleccionado (14 sep 2026, funcionamiento confirmado).**
Log 23:14:36–23:15:29: 537 cambios de tarea de los cinco personajes entraban
en voz. Watcher filtra ahora tareas, combate y avisos médicos por el personaje
principal `selectedCharacter`, también con selección múltiple. Los demás siguen
en Alt+D y log, sin consumir presupuesto ni generar resúmenes hablados.
Referencias actualizadas para todos; cambiar selección no repite tareas pasadas.
Pausa, estabilización y cola conservadas; puntero resuelto solo en el fotograma.
520 comprobaciones con frontera simulada pasan; la versión anterior falla 206.
Release x64 v100 /W4 /WX sin errores/avisos, instalada mediante dev-install;
DLL/español verificados y 134 archivos protegidos únicos conservan sus hashes.
El jugador confirma que el funcionamiento vuelve a ser normal y autoriza el commit.
Evidencia y límites: docs/navegacion-avisos.md.

**Squad: funcionamiento confirmado (13 sep 2026; commit autorizado).**
El jugador confirma el funcionamiento. Log 23:07–23:15: Jaffar y Mike pasan
por el arrastre nativo a Exploradores, con identidad nueva y verificación de
origen/destino; Miembros anuncia la fila actualizada y permite navegar de
inmediato. Cierre nativo a las 23:08:12. Tab alterna Exploradores (2) y
Sinnombre_0 (3); seleccionar todos confirma ambos grupos y se repite para
Exploradores. Sin excepciones ni fallos de voz registrados en esta prueba.
117 comprobaciones por idioma con frontera simulada; Release x64 v100 /W4 /WX
sin errores/avisos e instalada, DLL/español verificados y 91 archivos protegidos
únicos conservados. No valida por separado intercambio, despedida, multitudes,
asignaciones cambiadas ni todas las rutas de carga/cierre. Las notas inferiores
conservan el historial de diagnóstico. Detalles: docs/squad-accesibilidad.md.

**Squad: avisos de Tab y seleccionar todos (13 sep 2026, pendiente NVDA).**
En el mundo, change_squad (Tab) lee escuadrón activo/número de miembros y
select_all (GRAVE) confirma los seleccionados reales del escuadrón actual.
Asociación nativa consultada sin insertar; espera al siguiente HUD actualizado,
sin reenviar comandos ni cambiar selección. Distingue selección parcial/vacía;
menús, foco, cargas/título/HUD descartan pendientes. 117 comprobaciones por
idioma con frontera simulada pasan y 40 claves bilingües coinciden. Release
x64 v100 /W4 /WX sin errores/avisos e instalada por dev-install; DLL/español
coinciden por SHA-256 y 91 archivos protegidos únicos conservan hashes. Pendiente
probar las dos teclas en Kenshi; sin commit. docs/squad-accesibilidad.md.

**Squad: refresco de Miembros tras mover (13 sep 2026, pendiente NVDA).**
El usuario confirma que mueve personajes; Miembros exige salir y volver. Log
22:33–22:34: Jaffar y Mike llegan a Exploradores; la comprobación posterior
busca el handle anterior y anuncia rechazo, dejando el submenú pendiente.
Se verifica el resultado con los personajes resueltos antes del callback solo
durante esa llamada, leyendo handles y pertenencia actuales de ambas listas.
El handle nuevo restaura el foco; se reconstruye Miembros, se revela el retrato
y se anuncia resultado/fila. No se repite el arrastre. 92 comprobaciones por
idioma pasan; con handles regenerados, la versión previa falla cinco. La
frontera anterior conservaba esos identificadores. Release x64 v100 /W4 /WX
sin errores/avisos e instalada por dev-install; DLL/español coinciden por
SHA-256 y 91 archivos protegidos únicos conservan hashes. Pendiente repetir refresco
y movimientos consecutivos en Kenshi; sin commit. docs/squad-accesibilidad.md.

**Squad: identidad corregida y destinos con Intro (13 sep 2026, pendiente NVDA).**
Los intentos de las 22:00 y 22:01 se detenían antes de Drop. El SDK/v100
compila hand::operator==(hand) mediante slot 0, que el ejecutable Steam 1.0.65
resuelve a la comparación con bool; el slot 8 contiene la comparación con hand.
SameMember exige identidad completa serializada y personaje resuelto no nulo,
sin ese despacho virtual. Intro sobre un miembro abre los otros escuadrones;
arriba/abajo elige e Intro ejecuta inicio/validación/final de arrastre nativos.
Un único escuadrón se anuncia sin abrir submenú. La ventana nativa permanece
visible; Retroceso cancela y el éxito enfoca al personaje en destino. Acciones
conserva intercambio y gestión. Con igualdad simulada que rechaza copias, la
versión anterior falla 9/70 casos por idioma; la nueva pasa 83 por idioma.
35 claves bilingües coinciden. Release x64 v100 /W4 /WX sin errores/avisos,
instalada por dev-install; DLL/español coinciden por SHA-256 y los 91 archivos
protegidos conservan hashes. Pendiente nueva prueba en Kenshi, sin commit.
Detalles y límites: docs/squad-accesibilidad.md.

**Squad: movimiento revisado (13 sep 2026, pendiente repetir NVDA).**
Log 21:17–21:20: Jaffar sigue en Sinnombre_0, Exploradores vacío; también
fallan bajar miembro y despedir. Jugador confirma rechazo genérico, no aviso
de paneles reciclados. Las celdas/wrappers nativos existían al leer la UI;
el log anterior no distinguía la etapa del rechazo. Ahora se llaman las
funciones de inicio/validación/final de SquadManagementScreen directamente,
con guardas e identidad conservadas, y se registra cada etapa y su resultado.
Guía de destino explícita para confirmar con Intro, incluido escuadrón vacío.
70 comprobaciones por idioma con frontera simulada pasan; 32 claves bilingües.
La simulación anterior no verificaba la intermediación de eventos en el juego.
Pendiente repetir transferencia real; sin commit. docs/squad-accesibilidad.md.
**Menú de escuadrones con Mayús+S (13 sep 2026, pendiente NVDA).**
Abre la pestaña nativa Squads y la navegación hablada juntas. Escuadrones,
Miembros y Acciones; selección por teclado, creación, nombre editable nativo,
eliminación de vacíos, reordenación, movimiento/intercambio y confirmación de
despedida. Callbacks y restricciones nativas; handles/identidades revalidados,
celdas recicladas rechazadas, pausa/foco/barreras y cargas anidadas protegidas.
66 comprobaciones por idioma del código real con frontera de juego simulada
pasan. Transferencias requieren ambos paneles nativos materializados a la vez;
si se reciclan, acercar escuadrones y reintentar. Pendiente toda la prueba
auditiva en Kenshi; sin commit. Release x64 v100 /W4 /WX sin errores/avisos,
instalada por dev-install. DLL/español coinciden por SHA-256, 29 claves bilingües
y parámetros coinciden y 101 archivos protegidos conservan hashes.
Detalles: docs/squad-accesibilidad.md.


**Radar de neutrales (13 sep 2026, funcionamiento confirmado).**
Alt+U escanea; Alt+Mayús+U activa/desactiva y persiste en neutral-watch.cfg.
Reutiliza Query/FilterNeutrals y CharacterCategory: ajenos al registro propio
y no enemigos nativos; incluye animales/facciones amistosas. Excluye muertos
e inconscientes como Alt+W. Revalida relación y registro propio por fotograma.
100 m, círculos de 25 m, revisión cada 2 s, turnos de 500 ms, configurables.
units.wav del jugador, propietario independiente de favoritos/enemigos/combate.
Conserva pausas, guardas, cargas anidadas y reconstrucción del HUD.
8.191 comprobaciones por idioma con frontera simulada y 66 del reproductor
con WAV reales/controlador simulado pasan. Regresiones de enemigos: 8.142 por
idioma; combate: 8.482 por idioma. El jugador confirma funcionamiento y autoriza commit.
Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
dev-install. Diez claves bilingües coinciden; DLL/español/units coinciden por
SHA-256 y 173 archivos protegidos conservan hashes, incluidas partidas.
Log 18:41–19:40: activación/desactivación, recuentos manuales, animales y
reanudar tras pausa; 1.188 escaneos y 862 pulsos. Sin excepciones ni fallos
de voz/audio registrados. No valida por separado reclutamiento ni cargas
con radar activo. Detalles y límites: docs/radar-neutrales.md.

**Put down sustituye Carry (13 sep 2026, funcionamiento confirmado).**
Carry solo se ofrece para caídos que nadie carga. Si lo lleva el personaje
propio seleccionado, Put down ocupa su posición; si lo lleva otro, se omiten
ambas. Admite pasajero despierto. Revalida estado y enlaces recíprocos al
confirmar. Orden nativa PUT_DOWN_OBJECT al portador mediante Character::addOrder,
sin difundirla a otros seleccionados ni soltar directamente. Voz de solicitud,
sin afirmar finalización. Contrato de menú/despacho contrastado en Steam 1.0.65.
39 comprobaciones temporales por idioma con frontera simulada pasan; tres claves
bilingües y parámetros coinciden. Release x64 v100 /W4 /WX sin errores/avisos,
instalada por dev-install; DLL/español coinciden por SHA-256 y 154 archivos
protegidos conservan hashes. El jugador confirma funcionamiento y autoriza commit.
Log 16:20: Put down tercero, solicitud nativa, Putting down -> Aimless y regreso
de Carry al reabrir sobre Hungry bandit. Sin excepciones ni fallos de voz.
No valida por separado varios seleccionados, otros pisos ni guardar/cargar.
Detalles y límites: docs/soltar-personajes.md.

**Focus 4/5 y lectura del sonar (13 sep 2026, funcionamiento confirmado).**
Alt+M ofrece cinco Focus y desactivación como sexta opción de un favorito.
El lector admite tags 1–5; los anteriores conservan significado. Instalación
y empaquetado incluyen ambos WAV del jugador, adaptados a PCM mono 16 bits
48 kHz con originales conservados localmente. Re/Av Pág y Alt+A leen nombre,
tarea/estado, «faction, nombre», rumbo, distancia y posición; campos ausentes
se omiten. Cuatro claves bilingües y parámetros coinciden, formatos WAV y
sintaxis de distribución comprobados. Release x64 v100 /W4 /WX compilada con
cero errores/avisos e instalada por dev-install. DLL/español/Focus 4/5 coinciden
por SHA-256 y 151 archivos protegidos conservan hashes. El jugador confirma
funcionamiento y autoriza el commit. No documenta por separado guardar/cargar
ni desactivación. Detalles: docs/focus45-lectura-sonar.md.

**Radar de combates con combat1 (13 sep 2026, prueba revisada; commit autorizado).**
Alt+C escanea; Alt+Mayús+C activa/desactiva y persiste en combat-watch.cfg.
Consulta nativa de personajes cercanos de cualquier facción, excepto observador,
sin filtro de enemigos. Incluye combate cuerpo a cuerpo/distancia, muertos,
inconscientes y moribundos; prioridad muerto → muriendo → inconsciente → combate,
sin duplicar identidades. Incluye bajas existentes al cargar sin presenciar su caída.
100 m, grupos de radio 25 m, revisión cada 2 s y turnos de 500 ms, configurables.
Todos los grupos usan combat1 del jugador, desde el miembro válido más cercano,
con mezcla de favoritos y propietario de audio independiente de Alt+W/Alt+M.
Reutiliza HostileGroups/MarkerMath/MarkerAudio; conserva pausas, cupo parcial,
guardas de mundo, cargas anidadas y reescaneo tras reconstrucción del HUD.
8.482 comprobaciones temporales por idioma, con frontera de juego/voz simulada,
55 del reproductor con WAV reales/controlador simulado y 8.142 regresiones del
vigía por idioma pasan. Diez claves y parámetros bilingües coinciden. Release
x64 v100 /W4 /WX compilada sin errores ni avisos e instalada por dev-install.
DLL/español/combat1 coinciden por SHA-256; 162 archivos protegidos, incluidas
partidas y preferencias, conservan sus hashes. El jugador autoriza el commit si
la revisión del log no encuentra bugs. Sesión NVDA 15:22:19–15:45:22: escaneo
manual de un inconsciente a 51,873 m, activación automática y recuento separado
de un moribundo y un inconsciente. 187 escaneos y 302 pulsos combat1, sin
inconsistencias de recuento, identidad, pertenencia ni límites de mezcla/radio;
83 trazas DirectSound coinciden con los controles solicitados. Menús suspenden
y reanudan, favoritos siguen sonando, guardado final correcto. Sin excepciones
ni fallos de voz/audio registrados. No documenta combate activo, muertos,
desactivación, reinicio con preferencia activa ni cargas con radar encendido.
Evidencia previa, implementación y límites: docs/radar-combates.md.

**Desmontaje por personajes: aviso de éxito (13 sep 2026, funcionamiento confirmado).**
Solo la orden contextual DISMANTLE; el jugador excluye el desmontaje instantáneo.
Se registra identidad completa del objetivo antes de enviar la orden. El hook
de CharBody::notifyBodyTaskComplete exige tarea DISMANTLE, ejecutor propio y
estado nativo isDismantled antes de copiar los datos y delegar una vez al original.
El contrato se contrastó en Steam 1.0.65 mediante tabla RVA y Task_Dismantle;
Aimless o ausencia del sonar no prueban éxito. Anuncia una vez «{person} has
dismantled {building}.» mediante Speech::Interrupt, por petición del jugador,
sin Journal/Alt+D. Watcher, Aimless y los demás usos del historial se conservan.
Cargas anidadas/título/reinicio invalidan peticiones; reconstrucción del HUD
en el mismo mundo las conserva. 124 comprobaciones temporales con frontera de
juego/voz simulada pasan, incluidos callbacks concurrentes y destrucción de tarea
por el original. Release x64 v100 /W4 /WX compilada sin errores ni avisos e
instalada mediante tools/dev-install.ps1. DLL/español coinciden por SHA-256;
150 archivos protegidos, incluidas partidas y preferencias, conservan sus hashes.
El jugador confirma que funciona bien y autoriza el commit. Log 13:31:09–13:31:20:
orden contra Torch Post, finalización nativa y una única salida de voz «alffredin
has dismantled Torch Post.» con interrupt=true; Aimless llega después en cola.
La confirmación no documenta por separado Alt+D, varios trabajadores, cancelación,
cargas durante el trabajo ni otros tipos/paredes. Fuentes, diagnóstico del log y
contrato: docs/desmontaje-edificios.md.

**Construcción de Torch Post confirmada (12 sep 2026; commit autorizado).**
El jugador confirma que construyó una antorcha. Log 23:59–00:05: categorías
nativas, selección de Torch Post, obstáculo por personaje, movimiento a 1 y 2 m,
plano provisional a 23:59:50 y Confirmar a 00:00:14. Se liberan los controles,
la tarea cambia a Building y el sonar encuentra Torch Post a 2 m. Después hay
comercio y dos quicksaves correctos. Sin excepciones ni fallos de voz registrados.
La vista previa difiere del cursor solicitado y se anuncia por separado; esta
prueba no valida precisión en todos los terrenos, otros edificios, pisos ni
todas las rutas de cancelación. Paredes encadenadas siguen sin soporte.
Las notas siguientes conservan el historial anterior a esta confirmación.

**Torch Post: cursor y motivos de rechazo (11 sep 2026, pendiente NVDA).**
Log 23:10–23:14: la vista previa conserva -51543.137,694.876,-2447.747 con
flechas sucesivas y repite 0 metros. La consulta nativa mouseTrace (Steam 1.0.65
RVA 0x9b6710) lee 0x213241c/0x2132420: son key (0x2132320) +0xfc/0x100,
mPos, y llama getCameraToViewportRay, cuyo contrato Ogre es [0,1]. La versión
anterior escribía píxeles en mPosAbs (+0x104), campo que esa consulta no lee.
La interpretación anterior y su simulación eran incorrectas; esta nota las sustituye.
La proyección compartida con construcción devuelve ahora [0,1]; la consulta presta
mPos, restaura por RAII y deja intacto mPosAbs. No cambia los controles del explorador.
Las flechas conservan el cursor horizontal solicitado incluso si el modelo no se
mueve; se distingue su posición de la vista previa cuando difieren. Rechazo y D
incluyen estados nativos de colisión, personajes, piso, interior/exterior, pendiente,
suelo, nodos y espacio vertical, y el mensaje disponible del propietario. Modelo
sin entidades se anuncia sin validar; motivo ausente se reconoce explícitamente.
Se registran coordenadas normalizadas, intersección física, posición de vista previa,
cursor y entidades. 249 comprobaciones con frontera simulada pasan; la frontera
corregida reproduce dos fallos de movimiento en la versión anterior. 46 claves
bilingües coinciden. No confirma aún la colocación de Torch Post en Kenshi ni el
motivo concreto del rechazo de esa captura. Pendiente prueba auditiva; sin commit.


**Ayuda de construcción (11 sep 2026, pendiente NVDA).** El log 16:07:59 muestra
que los comandos nativos Left-Click/Right-Click interrumpen la guía inicial y se
duplican en el panel de comandos. Al abrir y con F1/numérico 5 se lee ahora la
misma guía de teclas configuradas del mod, también durante colocación. Se sustituye
la fila de comandos hablada, conservando la distribución visual. Se guarda el
texto estático original al registrar la ventana y se omite cuando aparece como
mensaje; los avisos nativos distintos siguen leyéndose y deduplicándose. No se
modifican los widgets visuales. 183 comprobaciones con frontera simulada pasan;
35 claves bilingües y sus parámetros coinciden. Prueba auditiva pendiente, sin commit.


**Segundo cierre, 11 sep 2026, 15:58:16.** El volcado registra lectura de 0x28
(c0000005) en WalkingThroughTheBlack.dll+0x64601, RestoreBindings, al evaluar
empty() sobre la referencia 0x18 devuelta por getBoundCommand para una tecla
sin asignación. Es un fallo distinto del cambio de variantes. Se sustituye esa
consulta por find en map/editMap nativos, sin insertar entradas y respetando
los huecos ocupados por otros cambios. La simulación anterior devolvía un string
vacío para una tecla ausente: contrato incorrecto. Al corregirla, el código
anterior falla la restauración; la corrección pasa 172 comprobaciones, incluidas
restauración y conservación de asignaciones en ambos modos. Pendiente NVDA.


**Cierre en construcción, 11 sep 2026, 15:50:27.** El volcado registra
EXCEPTION_INT_DIVIDE_BY_ZERO (0xc0000094), Kenshi Steam 1.0.65 +0x4e18dc:
changeCurrentIndex divide por el número de variantes de currentBuildingGroup,
que era cero (r8=0). El log anterior solo registra categorías, sin edificio
seleccionado. Variant permitía llamar buildingTypePrev/Next solo por visibilidad
y habilitación del botón, sin exigir grupo ni selección. La tecla exacta no
quedó registrada; la ruta vulnerable se confirma en código y ejecutable.
Se exige currentBuildingInfo y grupo no vacío antes de ambos callbacks y se
registra el rechazo. 160 comprobaciones temporales con frontera simulada pasan;
la versión anterior falla seis comprobaciones del caso nuevo. No reproducen
la ejecución completa en Kenshi. Pendiente repetir la prueba con NVDA; sin commit.


**Construcción con B (11 sep 2026, pendiente con NVDA por petición del jugador).**
B abre el modo nativo mediante MainBarGUI::buildButton. Seis secciones visuales
con Av Pág/Re Pág; flechas aplican categorías y edificios, izquierda/derecha
cambian variantes con refresco diferido. D lee materiales/descripción nativos.
Intro entra en colocación y otra pulsación solicita un plano provisional:
flechas mueven, coma/punto giran, menos/igual cambian altura, corchetes inclinan
y Re/Av Pág cambian piso. Rayo nativo con máscara/pisos conservados y proyección
compartida con Explorer; el propietario valida y coloca. Retroceso deshace,
Confirmar solicita confirmar; B/Escape cancelan los planos pendientes y cierran.
Modal, foco MyGUI, préstamo de asignaciones nativas y barrera de cierre evitan
entrada doble. Foco/carga/destrucción descartan peticiones sin reintentar.
No hay escritura de la lista opaca ni del juego original. Colocación por teclado
solo para PREVIEW_NORMAL; paredes encadenadas pendientes. Confirmar se anuncia
como solicitud, sin afirmar edificio terminado ni rastrear toda la creación.
149 comprobaciones temporales de construcción con frontera simulada pasan,
incluido un rayo que ignora el argumento mouse y lee el puntero vivo, como el
ejecutable instalado. mPosAbs se presta/restaura por RAII; se conserva el veto
del callback de vista previa. Las 192 regresiones de Research también pasan.
Release x64 v100 /W4 /WX compilada/enlazada sin errores ni avisos e instalada
por dev-install; DLL/español coinciden por SHA-256 y 144 archivos protegidos
conservan sus hashes. Falta toda la comprobación en juego.
Sin commit. Detalles, controles y límites: docs/construccion-accesibilidad.md.

**Research: funcionamiento confirmado (11 sep 2026; commit autorizado).**
El jugador confirma que funciona tras corregir categorías. Sesión 13:14:59–13:17:48:
apertura nativa, ocho categorías, planos distintos en Electrics/Farming/Industry/
Smithing/Training, descripción de Simple Training Dummies, cierre a 13:17:37,
controles restaurados y favoritos reanudados; reapertura a 13:17:42.
Captura: Farming con seis planos y descripción/requisitos de Cotton Farming.
Sin excepciones ni fallos de voz registrados. Dos solicitudes de Cotton Farming
quedan sin confirmar y con cola vacía, coherentes con ausencia de banco; no
demuestran altas exitosas, retirada, progreso ni reordenación de una cola activa.
La confirmación no valida por separado todas las rutas de cierre, cargas ni
ambas pausas. Detalles y pruebas anteriores: docs/research-accesibilidad.md.

**Research: selección de categorías corregida (11 sep 2026, pendiente con NVDA).**
Prueba parcial del jugador: cambia el nombre/resaltado, pero conserva los planos
de Core. Log 13:02–13:05 y captura de Smithing lo corroboran. SelectCategory usaba
eventListChangePosition; ahora llama researchTypeSelect, que actualiza techCategory
y refresca los planos nativos. Verifica la categoría aplicada, reinicia el foco de
Blueprints y registra el cambio; repara también el resaltado ya desincronizado.
La frontera anterior simulaba incorrectamente la conexión del evento y no probaba
el contenido resultante. 192 comprobaciones actualizadas en inglés/español pasan;
la versión anterior produce 12 fallos. Pendiente prueba real y sin commit.
Release x64 v100 /W4 /WX compilada sin errores/avisos e instalada mediante
tools/dev-install.ps1; DLL/español coinciden y 170 archivos protegidos conservados.
Detalles: `docs/research-accesibilidad.md`.

**Research con T (11 sep 2026, pendiente con NVDA).**
T abre la ventana nativa y la navegación hablada; T/Retroceso cierran ambas.
Izquierda/derecha alternan Types, Blueprints y Queue; arriba/abajo seleccionan.
Categorías nativas, planos en orden visual, cola completa con tiempo/progreso;
D lee ambos paneles de descripción y requisitos después de refrescar el foco.
Intro añade; Suprimir retira; Ctrl+arriba/abajo reordenan por delegates nativos,
con verificación posterior de identidad/orden. No reconstruye ResearchItem/deque.
Conserva Mayús+T, pausa, propiedad compartida de controles y barreras de tecla;
limpia sesión al cerrar, destruir raíz, cambiar pestaña, cargar o rehacer HUD.
174 comprobaciones temporales del código real con frontera de juego/voz simulada
pasan; 15 claves bilingües y parámetros coinciden. Release x64 v100 /W4 /WX
compilada sin errores/avisos e instalada por tools/dev-install.ps1. DLL/español
coinciden por SHA-256; 200 archivos protegidos, incluidas partidas, conservados.
Pendiente apertura/lectura/cierre con NVDA y operaciones reales de cola con mesa
y materiales. Sin commit. Fuentes, teclas y límites: `docs/research-accesibilidad.md`.

**V: nueva sección de atributos y carga (11 sep 2026, funcionamiento confirmado).**
Izquierda/derecha alternan Modifiers y Current attributes and encumbrance;
arriba/abajo recorren las filas. Nueva sección: Encumbrance del StateText y
Attack, Defense, Strength, Dexterity, Toughness, Dodge del StatsText nativo.
Captions y tooltips refrescados, orden visual y dos instantáneas de texto;
sin punteros retenidos ni cálculos propios. 325 comprobaciones temporales
del código real con frontera simulada pasan. Release x64 v100 /W4 /WX
compilada e instalada; DLL/español coinciden y 200 archivos protegidos conservados.
El jugador confirma funcionamiento y autoriza el commit tras revisar el log.
Sesión 11:58:55–12:00:24: siete filas, carga 19%, ataque/defensa 0 (-1),
descripciones de ataque, defensa, fuerza y esquiva; cierre, controles devueltos
y favoritos reanudados. Sin excepciones ni fallos de voz registrados.
No documenta por separado ambas direcciones, todas las descripciones, ambas
rutas de cierre ni cambios de carga/equipo/personaje. `docs/modificadores-secciones.md`.
**Inventario visual (11 sep 2026, funcionamiento confirmado; commit autorizado).**
El jugador confirma que funciona y autoriza incluir todos los cambios pendientes.
Log 11:21:49–11:23:31: ventana visible, filas y=104 Total Weight: 20/16 e y=122
-Lightweight; ambos textos se anuncian al abrir y repetir. Cierre a 11:22:21,
controles devueltos y favoritos reanudados. Sin excepciones ni fallos de voz
registrados. No valida por separado todas las rutas de cierre ni guardar/cargar.
Las notas siguientes conservan el historial de correcciones.
La prueba de 11:13–11:14 falla en pesos: dice -Lightweight y un guion, sin 20/16.
getLineByNum enumera claves, no orden visual. Corregido con captions visibles
ordenados por coordenada vertical y guardas de filas completas; log con posiciones.
1.461 comprobaciones con frontera simulada pasan y reproducen el fallo anterior;
pendiente nueva prueba. Las 17 anteriores no modelaban el orden del mapa.
La captura posterior confirma ventana visible; el log decía carrying 20.0 frente
a Total Weight: 20/16 y -Lightweight. El resumen lee ahora ambas filas del panel
nativo, refrescadas con getGUIData, sin suma propia ni redondeo añadido.
17 comprobaciones de la función real con frontera simulada pasan; pendiente en juego.
I abre también la ventana nativa y verifica visibilidad/inventario/dueño antes
de anunciar. Cierre con I/Retroceso sincronizado; cierre visual o cambio de
personaje termina la lista. Conserva Modal y barrera de teclas; reset de HUD
no toca ventanas antiguas. 25 comprobaciones del código real con frontera
simulada pasan. Detalles y prueba pendiente: `docs/inventario-visual.md`.

**Guardar/cargar (10 sep 2026, pendiente con NVDA).**
Save Game/Load Game se abren desde pausa; Load también desde el título.
Arriba/abajo seleccionan filas nativas con nombre/fecha; Intro pasa a controles,
Re/Av Pág cambian sección y D lee detalles. Nombre editable con selección completa;
Intro termina la edición, Save guarda. Casilla Reset squad positions y botones
nativos. Retroceso cierra, sin usar el borrado nativo de partidas. Confirmaciones
con lectura y selección de respuesta; barrera de teclas e inhibición de la
aceptación paralela por OIS. 1.340 comprobaciones temporales de código real con
frontera simulada pasan; nueve claves bilingües coinciden. Release x64 v100
/W4 /WX compilada sin errores ni avisos e instalada por dev-install. DLL/español
coinciden por SHA-256; 202 archivos protegidos conservados. Pendiente NVDA; sin commit.
Fuentes, uso y límites: `docs/guardar-cargar.md`.

**Vigía de enemigos por círculos (10 sep 2026, funcionamiento confirmado).**
Alt+Mayús+W activa/desactiva y persiste el interruptor; Alt+W escanea y anuncia
cantidades por nombre nativo, incluso desactivado. Cada 2 segundos configurables,
consulta hostiles nativos hasta 100 metros y aplica greedy set cover con círculos
de 25 metros: máxima cobertura pendiente, pertenencia única, sin dependencias.
Un sonido por grupo desde su enemigo más cercano: Alert 3 hasta 50 m inclusive,
Alert 2 por encima; mismo paneo, pitch y volumen de Alt+M. Turnos separados 500 ms,
sin acumular pulsos ni reiniciar pendientes al reescanear. Favoritos y alertas
conservan voces independientes; menús/carga/foco suspenden, pausa manual mantiene.
El vigía anterior solo pierde la detección de enemigos; conserva los otros avisos.
Release x64 v100 /W4 /WX, cero errores/avisos. 16.284 comprobaciones bilingües
sobre código real con frontera de juego/audio simulada y 42 del reproductor con
WAV reales/controlador simulado pasan; diez claves y parámetros coinciden.
Instalada por tools/dev-install.ps1; DLL/español/Alert 2/3 coinciden por SHA-256;
140 archivos protegidos, incluidas partidas, CFG y favoritos, conservados.
El jugador confirma funcionamiento y autoriza el commit tras revisar el log.
Sesión 15:23–15:43: ocho enemigos en uno/dos grupos, conteo 7 Hungry bandit y
1 Hungry bandit leader, 92 pulsos con umbral correcto y favoritos simultáneos.
Sin excepciones ni fallos de voz/audio registrados. No valida todos los casos
de carga, radio exacto, multitudes ni coste de las consultas.
Detalles: `docs/vigia-enemigos.md`.

**Tiempo/clima: cierre al cargar corregido (9 sep 2026, pendiente con NVDA).**
Volcado de las 15:40:31: acceso nulo a 0x98 en Kenshi+0x9e91b1 dentro de
addWeatherListener, con el receptor del mod. La primera consulta confundía
bioma del terreno con región meteorológica; la búsqueda nativa devuelve nulo
sin comprobarlo. Las 378 pruebas simuladas no reproducían ese contrato.
Se eliminan registro/receptor/retirada. Ahora ZoneMap del seleccionado → sector
→ grupo → WeatherRegion obtiene la instancia existente, sin mutaciones ni
punteros retenidos. Dos enlaces opacos se leen con ReadProcessMemory y guarda
PE del ejecutable Steam 1.0.65 comprobado; faltantes/otros ejecutables devuelven
clima no disponible. Comprueba límites del sector y vínculo inverso regional.
Conserva los cuatro horarios y Mayús+T; hora/clima NO van a Alt+D.
Release x64 v100 /W4 /WX instalada sin errores ni avisos. 402 comprobaciones
bilingües y 28 de compatibilidad del ejecutable, con frontera de juego simulada,
pasan; memoria válida/no legible usa ReadProcessMemory real. 14 claves coinciden;
DLL/español verificados y 20 archivos protegidos conservados. Pendiente repetir
Continue y escuchar Mayús+T/avisos en Kenshi. El 10 sep el jugador autoriza el commit;
los avisos de cambio de clima siguen sin comprobar porque no ha cambiado el clima.
Detalles y límites: `docs/tiempo-clima.md`.

**Shadow Range: validación nativa durante la escritura (9 sep 2026, confirmada).**
El jugador informa que la selección completa tampoco permite introducir 2000.
Cuatro ediciones del log 14:21–14:22 ya contienen 9000 antes de salir del campo.
El ejecutable real confirma editCallback en eventEditTextChange: limita y
reescribe cada carácter. Shadow Range tiene límites nativos 1000..9000;
«2» pasa a 1000 y los ceros siguientes alcanzan 9000. Las pruebas anteriores
simulaban validación al salir y no representaban este fallo. Ahora los campos
DPL_EDIT prestan sus delegates al mod mientras se escribe; ambas firmas se
restauran y se validan una vez al confirmar. Escape, pérdida de foco o vacío
cancelan; destrucción descarta sin invocar. Se mantienen límites y callbacks
nativos, sin escribir variables de ajustes directamente. 59 comprobaciones del
código real, con delegates MyGUI reales y edición/foco simulados, pasan; sin
aplazamiento fallan 38 de 50 comprobaciones de la transacción. Release x64
v100 /W4 /WX instalada, DLL/español coinciden y 15 archivos protegidos conservados.
El jugador confirma que funciona y autoriza el commit. El log 14:50–14:52
corrobora View Distance 5000→2000, Terrain Feature Range 1.93→1 y Shadow Range
9000→2000: texto completo, validación única y lectura final; Options se reabre
14:52:39. Sin excepciones ni fallos de Tolk. No documenta por separado todos
los controles, reasignación, cancelación, fuentes ni persistencia tras reiniciar.
Los estados de las notas siguientes son históricos. docs/opciones-pausa.md.

**Options: navegación confirmada, edición numérica corregida (9 sep 2026).**
El jugador confirma el menú y comunica que los números editados terminan en 9000.
Log 12:19–12:33: pausa/Options registrados, ediciones, cierre/reapertura y controles
restaurados; sin excepciones ni fallos de Tolk. No guarda los números escritos.
BeginEditing dejaba el cursor al final: los dígitos se concatenaban al valor previo.
Ahora selecciona todo después del foco nativo solo en Options; conserva validación
nativa y edición parcial. Añade trazas de campo/valor de entrada y salida.
31 comprobaciones reales con edición/foco/límite simulados pasan (18 fallos antes).
Release x64 v100 /W4 /WX instalada; DLL/español coinciden, 15 archivos protegidos
conservados. Pendiente nueva prueba de edición con NVDA; sin commit. La cámara
registra a las 12:33:00 un aviso de no movimiento seguido de cambio de rumbo,
hallazgo pendiente sin diagnóstico confirmado. Detalles: docs/opciones-pausa.md.

**Menú de Escape y Options (9 sep 2026, pendiente con NVDA).**
Arriba/abajo recorren los seis botones de pausa. Intro abre Options o Resume;
Retroceso reanuda; las otras cuatro entradas anuncian que no son accesibles aún.
Options se registra también desde el título y cubre las cinco pestañas nativas:
valores, casillas, descripciones con D, deslizadores, edición numérica y ambos
huecos de cada asignación. Re/Av Pág cambian pestaña; izquierda/derecha ajustan.
La captura espera a soltar Intro, usa el editor de Kenshi y anuncia las filas
modificadas, incluidas asignaciones desplazadas. Escape cancela la captura;
perder el primer plano también. Cierre nativo con Retroceso/Close, protección
de punteros y propiedad compartida de controles. 317 comprobaciones temporales
del código real con Kenshi/MyGUI simulados pasan; 11 claves bilingües coinciden.
Release x64 v100 /W4 /WX sin errores ni avisos, instalada por dev-install.
DLL/español coinciden por SHA-256; 15 archivos protegidos conservan sus hashes.
La primera prueba del jugador (log 12:09–12:10) falla: pausa visible sin voz,
flechas al explorador y ningún registro de screen.pause. El detector rechazaba
los prefijos de BaseLayout con comas al usar ShortName. Corregido por sufijo
con límite de nombre, conservando botones requeridos; registro con nombres
originales y retorno antes de reutilizar un enumerador potencialmente invalidado.
138 comprobaciones del descubrimiento/selección/guarda de controles reales con
MyGUI simulado pasan; el código anterior produce 16 fallos. Las 317 pruebas de
Options no cubrían ese descubrimiento. Corrección compilada e instalada,
DLL/español verificados y 15 archivos protegidos conservados. Pendiente nueva
prueba con NVDA. Sin commit. Detalles: docs/opciones-pausa.md.

**Recogida ampliada a 15 metros (9 sep 2026, pendiente con NVDA).**
Por petición del jugador, el límite compartido de recursos/personajes caídos
pasa de 5 a 15 metros espaciales inclusive. Predeterminado y CFG distribuido
actualizados; conserva valores personalizados y restricciones nativas.
La nota siguiente y sus comprobaciones corresponden al límite anterior.

**Recogida limitada provisionalmente a 5 metros (9 sep 2026, funcionamiento confirmado).**
El log 10:53 confirma recoger Raw Iron a 87,301 metros. Por petición del jugador,
Loot limita cada recogida de recursos/personajes caídos a 5 metros espaciales
inclusive, sin redondear, conservando consulta a distancia y restricciones nativas.
El rechazo mantiene la lista y el foco; no transfiere ni reintenta. Configurable
con loot_pickup_metres. 2.152 comprobaciones reales con frontera simulada y cinco
del lector de configuración pasan. Compilación final conjunta por petición del
jugador, incluidos los cambios de navegación. Confirma que funciona bien y autoriza
el commit; no detalla todos los casos. Detalles: docs/distancia-inventarios.md.

**Avisos de navegación y cambios de tarea (9 sep 2026, compilación conjunta confirmada).**
El detector ya no borra órdenes ni detiene al personaje: avisa con
`interrupt=false` a los 20 segundos sin progreso y repite cada 20, descontando
pausas. R conserva la cancelación del jugador. Watcher observa la tarea nativa
de cada personaje propio y anuncia nombre y nuevo texto, sin interrupción,
con historial en Alt+D; primera lectura silenciosa, sin repetir estados iguales.
75 comprobaciones temporales sobre fragmentos reales con límites simulados pasan.
El jugador confirma el funcionamiento conjunto y autoriza el commit; no detalla
todos los casos. Detalles y límites: `docs/navegacion-avisos.md`.

**Marcadores: pérdida al reconstruir HUD y persistencia compartida (9 sep 2026, probada por el jugador).**
El log anterior conserva carga de dos favoritos de quicksave a las 08:22:49,
pulsos hasta las 08:23:16 y reconstrucción de HUD a las 08:23:17. Register
borraba marcadores como si cambiara el mundo; el autoguardado de las 08:32:57
creó la lista vacía que Continue recupera de autosave0. HudRebuilt conserva
favoritos y asociación, cerrando menú y suspendiendo audio/esperas. Los resets
de mundo/título/carga siguen separados y ahora registran motivo y recuento.
El jugador elige compartir favoritos entre guardados de una misma partida:
GUID del mod, lista común y enlaces por ubicación/nombre; cambios y bajas se
reflejan al cargar cualquiera vinculado. Nueva partida/importación crea otro
grupo; antiguos sin enlace migran individualmente conservando sus WTM1.
427 comprobaciones de código real con límites simulados, sin fallos; el reset
anterior reproduce 13. Recuperación explícita preparada desde quicksave para
los cuatro guardados cuyo parentesco consta en save.log; mantiene los dos
favoritos recientes, originales y partidas intactos. Script idempotente por
dev-install, con hashes y manifiesto; 20 comprobaciones del lector real sobre
la recuperación simulada pasan. Release x64 v100 /W4 /WX correcta.
Instalada por dev-install con recuperación explícita: dos favoritos disponibles
en los cuatro enlaces; 20 comprobaciones del lector sobre lo instalado pasan.
DLL/español/Focus coinciden; 136 archivos protegidos, incluidas partidas y listas
antiguas, conservan hashes. El jugador confirma la prueba y autoriza el commit.
El log 09:48–09:50 corrobora carga de dos favoritos desde autosave0 y audio del
recurso; no documenta por separado todos los casos de bajas/importación/pausas.
Detalles: docs/marcadores.md.

**Marcadores: silencio fuera del sonar (9 sep 2026, pendiente con NVDA).**
El sonido exige presencia en la lista actual de la categoría del objetivo:
reutiliza la consulta del sonar, detección nativa, radio, orden y límite.
Si desaparece, corta el búfer y descarta su turno aunque siga cargado/físico.
Conserva el favorito; al reaparecer recupera sonido y escalonado. Consulta
una vez por categoría representada en cada actualización de audio, sin mover
el foco ni hablar; no consulta sin favoritos ni durante suspensión.
392 comprobaciones de marcadores y 826 de consulta/pertenencia reales, con
límites del juego/audio simulados, sin fallos. No miden el coste en Kenshi.
Release x64 v100 /W4 /WX sin errores ni avisos, instalada por el script.
DLL/español/Focus coinciden por SHA-256; nueve archivos protegidos conservados.
Pendiente oír salida del sonar, silencio completo, otros favoritos y regreso.
El jugador autoriza el commit el 9 sep 2026; no documenta por separado la prueba auditiva.
Detalles: `docs/marcadores.md`.

**Inventario de recursos (9 sep 2026, apertura y recogida confirmadas por el jugador).**
Mayús+Intro sobre un yacimiento reconocido del sonar, explorador o favoritos
ofrece Open inventory después de Use. Loot admite un edificio como origen y
verifica su pareja nativa TW_LOOTING mediante getCallbackObject. Arriba/abajo
leen nombre, cantidad y sección; Intro recoge una unidad; izquierda/derecha
alternan recurso e inventario propio de consulta. D describe, F1 repite y
Retroceso cierra restaurando pausa/controles. Anuncia vacío y rechazos; conserva
la orden de minería y exige pérdida/llegada compatible antes de confirmar en voz
y Alt+D. Mantiene las guardas de personajes caídos. 472 comprobaciones temporales
del código real con Kenshi simulado, inglés/español y ambas pausas, sin fallos;
15 claves bilingües coinciden. Release x64 v100 /W4 /WX sin errores ni avisos,
instalada con tools/dev-install.ps1. DLL/español coinciden por SHA-256; nueve
archivos protegidos (CFG, preferencias, favoritos y tres externos) conservados.
El jugador confirma que funciona y autoriza el commit tras revisar log y captura.
La sesión 09:10–09:11 corrobora apertura desde el explorador de Iron Resource,
descripción con D y recogida de una unidad de Raw Iron: desaparece de out y llega
con la misma identidad a Inventory. Cierre y controles devueltos, sin excepciones
ni fallos de Tolk. La captura muestra el juego pausado, ventanas cerradas y Goal:
Operating machine; no demuestra la reanudación de minería ni la venta.
Quedan por documentar I, Alt+D, venta, anuncio de vacío, pilas de varias unidades,
mochila, distancia, ambas pausas y las otras rutas de apertura.
Detalles y límites: `docs/mineria-recogida.md`.

**Estadísticas del objetivo con Mayús+V (9 sep 2026, funcionamiento confirmado por el jugador).**
Mayús+V sobre un personaje seleccionado en Page Up/Down, Ctrl+Page Up/Down, favoritos
o Alt+A abre una instantánea de texto: ataque efectivo y modificador, defensa
efectiva y modificador, estado, salud general, sangre, todas las partes y facción.
El jugador elige expresamente valor efectivo y modificador en la misma fila.
Ataque usa la variante con/sin arma; defensa es bloqueo cuerpo a cuerpo.
Arriba/abajo leen una fila sin contador ni ayuda repetida; F1/numérico 5 repite;
Inicio/Fin van a título/facción; Mayús+V o Retroceso cierra conservando el objetivo.
Alt+A presta su sesión modal y recupera la misma fila; el mundo devuelve su
pausa anterior y espera a soltar la tecla de cierre. Por corrección del jugador,
key_target_stats = shift+v separa el nuevo menú de key_derived = v: V conserva
el HUD propio incluso con un objetivo enfocado. Ambas teclas son configurables.
Facción y un único estado prioritario se leen en las cuatro listas y repetición:
muerto → muriendo → inconsciente → caído → combate → acción corporal nativa.
Datos ausentes se omiten al navegar; no se repite el estado del cursor.
306 comprobaciones temporales del código real con Kenshi simulado, inglés y
español, y 6 de reasignación del menú pasan sin fallos; 21 claves bilingües coinciden.
No son una ejecución de las cuatro rutas completas de teclado en Kenshi.
Release x64 v100 /W4 /WX sin errores ni avisos, instalada mediante el script.
DLL y español coinciden por SHA-256; CFG, favoritos y archivos externos conservados.
El jugador confirma que funciona y autoriza el commit tras revisar el log.
La sesión 08:20–08:21 corrobora Slavemonger desde favoritos: facción Slave Traders,
estado Following leader, 13 filas leídas, cierre y controles devueltos; también
rechazo correcto al consultar Iron Resource. Sin excepciones ni fallos de Tolk.
La sesión siguiente, revisada hasta 08:23:36, tampoco registra esos fallos.
No se documentan por separado Alt+A, Ctrl+Page Up/Down, valores frente al HUD,
estados críticos, animales, prótesis ni ambas pausas al cerrar.
Detalles, fuentes nativas y límites: `docs/estadisticas-objetivo.md`.

**Favoritos sonoros (8 sep 2026, modelo confirmado; escalonado pendiente con NVDA).**
Alt+M sobre un objetivo del sonar/explorador elige Focus 1/2/3 o desactiva su
marcador; `[`/`]` recorren favoritos con órdenes, descripción y repetición.
Suenan todos por turnos separados al menos 500 ms (`marker_stagger_ms`).
Cadencia base desde el último inicio: 1000 ms hasta 200 m; 2000 ms por encima.
Si coinciden, espera el más reciente listo; solo un pulso pendiente por marcador.
Con tres o más cercanos se alarga la cadencia para que todos tengan turno.
El jugador confirma paneo con Mercenary solo y corrige el modelo solicitado:
paneo angular estéreo de potencia constante como Godot 4.6, 12/6 al centro,
9 izquierda, 3 derecha; `marker_panning_strength = 1.0`. Pitch por distancia
hacia delante/detrás, base `marker_pitch_scale = 1.0`; por elección explícita,
una octava cada 100 m, con límite final ×0,5..2. La altura no altera el audio.
Volumen lineal (revisado el 9 sep): −0,1 cada 20 m, mínimo 0,1 desde 180 m;
pendiente de prueba auditiva de esta curva. Origen: personaje;
orientación: cámara. Menús y pérdida de primer plano suspenden; pausa manual
conserva sonidos. Persistencia por guardado en `markers/` dentro del mod;
hooks de guardar/cargar/reset, sin escribir partidas. Se retiran las antiguas
claves de metros por punto/semitono. El log incluye componentes lateral/frontal
y controles solicitados frente a devueltos por DirectSound después de Play.
2079 comprobaciones de lógica/almacenamiento y 28 de audio con límites simulados,
12 escenarios de CFG y 18 lecturas con DirectSound real, sin fallos.
Release x64 v100 /W4 /WX sin errores ni avisos e instalada por el script.
DLL, español y Focus coinciden por SHA-256; CFG, preferencias, favoritos y
tres archivos externos conservados.
El jugador confirma ahora el modelo angular y pitch delante/detrás y pide
escalonado. 2080 comprobaciones de regresión y 207 de turnos pasan sin fallos.
La cola se descarta al suspender o invalidar objetivos; se actualiza la posición
durante la espera y no se acumulan repeticiones. El log añade waited_ms/gap_ms.
Falta escuchar el escalonado en Kenshi.
El jugador autoriza el commit el 9 sep 2026; no documenta por separado la
prueba auditiva del escalonado. Detalles y límites: `docs/marcadores.md`.

**Controles tras diálogo/comercio (8 sep 2026, funcionamiento confirmado por el jugador).**
El log de 18:49–19:21 confirma exploración antes de hablar con Barman y,
tras cerrar comercio, teclas recibidas pero rechazadas con `control 0` y
`modal none`. Modal y Cursor guardaban por separado `controlEnabled`: un
diálogo inmediato podía guardar el bloqueo temporal del menú de órdenes
mientras se esperaba soltar Intro y restaurarlo al cerrar; comercio lo heredaba.
`GameplayInput` comparte una única copia entre pantalla y lista y devuelve
controles al liberar el último propietario. Conserva esperas de teclas, pausa
y guardas; añade trazas de propietarios y motivos de rechazo del HUD.
114 comprobaciones temporales con Kenshi simulado sobre el código real:
11 fallos antes, ninguno después. La secuencia entre fotogramas no estaba
trazada en el log; el jugador confirma ahora que funciona y autoriza el commit.
Release x64 v100 con /W4 /WX sin errores ni avisos; instalada por el script.
DLL y español coinciden por SHA-256, configuración y archivos externos conservados.
La confirmación de recuperación de la exploración no documenta por separado
cámara, pausa en ambos estados, teclas mantenidas ni diálogo sin comercio.
Detalles en `docs/pasos-iniciales.md`, «controles bloqueados».

**Cursor: cercanos sin distancia individual (8 sep 2026, commit autorizado).**
Por petición del jugador, el barrido y la selección individual omiten los metros
entre cada objeto y el cursor. Conservan dirección, coincidencia con el cursor,
altura significativa, piso, nombres y estados; facción/actividad al seleccionar.
La distancia del cursor al personaje sigue leyéndose. No cambian radio, filtros,
orden, identidades ni órdenes. El log anterior (18:27–18:30) confirma la repetición
de 1–3 metros en 17 objetos y al seleccionarlos. Detalles: `docs/pasos-iniciales.md`,
«cercanos del cursor sin distancia por objeto». El jugador autoriza el commit;
no se documenta por separado la prueba auditiva de todos los casos.
La selección cíclica y su repetición omiten también la introducción Nearby.
Esta nota sustituye la lectura de metros individuales de las notas históricas.


**Alt+Fin: bandas de distancia (8 sep 2026, funcionamiento confirmado por el jugador).**
Very near (0–20 m, inclusive), Near (21–49), Medium (50–299), Far (300–499)
y Very far (≥500) sustituyen
fondo/primer plano; cada banda conserva izquierda, centro y derecha de pantalla.
Se mide desde el personaje seleccionado, en metros horizontales redondeados como
el sonar. Por corrección del jugador tras probarlo, cada grupo dice solo cantidad
y nombre/categoría: «Very near: left, 1 Ninja Guard, 3 environmental objects, 1 Bench…».
Los metros e intervalos individuales se omiten; la banda ya expresa el rango.
Nombres/categorías respetan Alt+Mayús+A. Bandas y sectores vacíos se
omiten; la banda solo se dice una vez, sin ayuda añadida. Asentamientos: centro;
escaleras: punto más cercano del volumen. Se conservan radio y origen de búsqueda
del cursor, pisos, filtros, deduplicación y cola/cancelación de voz. No se amplía
la detección ni se mide la ruta. Umbrales configurables `explorer_view_near_metres`,
`explorer_view_medium_metres`, `explorer_view_far_metres`; una combinación no
creciente recupera 50/300/500 y se registra. El log añade origen y distancias.
Por petición posterior del jugador, Very near añade el límite inclusivo configurable
`explorer_view_very_near_metres` (20). Si alcanza Near, solo este nuevo límite baja
a Near menos uno; se conservan los umbrales personalizados anteriores.
La primera versión pasó 128 comprobaciones temporales con Kenshi simulado;
la lectura individual de metros se retiró después por resultar demasiado verbosa.
La lectura breve pasó 81 comprobaciones temporales actualizadas, sin fallos.
La ampliación a Very near pasó 134 comprobaciones temporales del código real:
límite inclusivo 20/21, cinco bandas, voz breve y configuración anterior conservada.
Cinco claves de bandas en inglés/español; Alt+Fin guarda los metros solo en el log.
Release x64 v100 con /W4 /WX sin errores ni avisos. Instalada mediante
tools/dev-install.ps1; DLL y español coinciden por SHA-256. CFG, preferencias del
sonar y los tres archivos externos conservan sus hashes.
El jugador confirma que funciona bien con los cinco rangos y autoriza el commit.
La confirmación general no documenta por separado todos los casos de cámara,
pisos, límites o cancelación. Detalles: `docs/pasos-iniciales.md`, «Alt+Fin: bandas».

**Direcciones laterales corregidas (8 sep 2026, caso del recurso corroborado en el log).**
El log de 16:30:38–16:30:45 sitúa el mismo Small Copper Resource en el sector
izquierdo de Alt+Fin y a las 2 del sonar, a 83 metros. El reloj calculaba la derecha
con el signo contrario al de Ogre. `Bearings::CameraRight` comparte ahora el eje
correcto entre reloj, ocho direcciones de cercanos y flechas del explorador.
La corrección alcanza ambos sonares, cursor/órdenes, escaleras y avisos del vigía.
`HeadingDegrees` unifica brújula y giro de cámara: sentido horario desde +Z,
con -X como este antes del ajuste de norte. Se invierte también el signo inicial
de calibración del giro; se conservan sus límites y guardas. Alt+Fin ya proyectaba
bien y no cambia. Pantalla y personaje siguen siendo orígenes distintos.
Release x64 v100 con /W4 /WX, sin errores ni avisos. 6.307 comprobaciones temporales
fuera del repositorio sobre código real: matrices y cuaterniones de Ogre, 24 rumbos,
seis inclinaciones, reloj, cercanos, flechas y control de giro con Kenshi simulado.
Instalada con tools/dev-install.ps1; DLL y español comprobados por SHA-256.
CFG del jugador, preferencias del sonar y tres archivos externos conservan sus hashes.
La prueba del jugador de 17:06–17:07 corrobora el caso del cobre: Alt+Fin lo sitúa
izquierda a las 17:07:05 y el sonar dice las 10, 83 metros, a las 17:07:11;
ambas lecturas conservan la identidad 7-1228759808-2134-11111-0. La captura no
permite identificar inequívocamente la roca. El jugador autoriza el commit tras
la revisión. Siguen pendientes de validación auditiva completa las flechas,
los giros finos, las direcciones cercanas y los demás casos de la brújula.
Detalles y límites: `docs/pasos-iniciales.md`, «Direcciones».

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
Solo `AnnounceItem`, al seleccionar con Ctrl+Re/Av Pág o repetir ese elemento
con F1/numérico 5, añade facción y actividad nativas. `DescribeCharacterDetails`
lee `getFaction()->getName()` y `getBody()->getCurrentAction()->getDescription()`;
no cambia la selección del juego ni consulta la meta de la IA. Datos ausentes
se omiten; muerto/inconsciente no anuncia una tarea residual. Las flechas
conservan la descripción breve. `Game.h` separa Tasker y AITaskSystem por unidad
de compilación porque el SDK repite `taskPriority`. Claves inglés/español.
Release x64 v100 compilada correctamente. 22 comprobaciones temporales del
helper real con límites del juego simulados y 8 del formateador real bilingüe,
sin fallos.
El jugador probó la ampliación con NVDA y autoriza el commit. El log 14:16–14:35
corrobora facciones Mercenary Guild, Trade Ninjas y Starving Bandits, actividad
Moving, y omisión de actividad del líder bandido inconsciente. No aparecen esos
detalles en el barrido con flechas ni excepciones/fallos de Tolk. Quedan pendientes
mejorar el texto nativo «Stand at node» y revisar cinco avisos de ruta bloqueada
sin indicadores de fallo de Kenshi; el log no demuestra que sean falsos.

Log del 8 sep, 13:47–13:51: sin excepciones ni fallos de Tolk registrados.
Water Jug a las 13:50:17 provoca alarma de robo después de «Pick up» sin aviso
previo de propiedad/riesgo: omisión pendiente en las acciones del sonar.
A las 13:51:15 el temporizador declara ruta bloqueada aunque `pathFailed` y
`probablyStuck` son `no`; podría confundir combate/rodeos con bloqueo, pero el
log no permite confirmarlo. Ninguno de estos dos hallazgos se corrige aquí.

**Exploración: selección individual y personajes (8 sep 2026, funcionamiento confirmado por el jugador).**
Cada lectura explícita del cursor conserva una lista temporal: objeto enfocado
primero y todos los cercanos después, incluidos objetos distintos con igual nombre.
Ctrl+Av Pág avanza y Ctrl+Re Pág retrocede circularmente; al empezar eligen el
primero o el último. Intro camina al elemento y Mayús+Intro abre sus órdenes con
las mismas funciones del sonar. Retroceso devuelve la selección y la pausa previa;
F1/numérico 5 repite posición/estado actuales y D lee la descripción nativa.
Flechas, recentrado y cambio de planta descartan la selección y devuelven Intro
al terreno. Una petición de ciclo durante los reintentos se aplica a la nueva lista.
No se repite el barrido automáticamente; se conservan identidades hasta otra
lectura y se comprueba la validez al consultar u ordenar. Un desaparecido se
anuncia sin sustituirlo, cambiar de personaje exige releer el cursor y navegar
por el sonar le transfiere el foco. Las escaleras conservan su aviso de acceso
no validado. `SonarCategories::DescribeCharacter` añade aliado/neutral/hostil y
como máximo un estado (muerto > inconsciente > caído), también para animales;
sin salud normal ni facción larga al barrer con flechas. Claves en inglés y español.
Compilación Release x64 con v100 correcta. Comprobaciones temporales: 104 de
teclas/configuración reales y 31 de selección/control con límites del juego
simulados, sin fallos. El jugador confirma que funciona. El log 13:47–13:51
corrobora ciclo, identidades separadas de dos Stool, llegada al Weapon Cabinet
e ida/vuelta del menú de Water Jug manteniendo la selección. No da por probados
todos los casos de desaparición, cambio de personaje o pausa. Commit autorizado.

**Exploración: incertidumbre y dirección de cercanos (8 sep 2026, pendiente de prueba auditiva).**
Cada consulta incierta empieza con su estado, aunque otra flecha interrumpiera
la anterior. Se distinguen punto fuera de encuadre, vista tapada, lectura no
disponible, superficie sin confirmar, superficie de planta sin confirmar y
detección desactivada. Por corrección del jugador, los avisos usan una o pocas
palabras y los consejos se leen SOLO con F1/numérico 5. Recentrar, cambiar de
planta o empezar a explorar no añaden ayuda. Otra tecla cancela la ayuda pendiente.
No se deduce que una frase fue oída por haberla enviado a Tolk. Se conserva la
interrupción de voz solicitada por el jugador, los reintentos acotados y el cursor
explícito: no se cambian cámara, planta ni posición para recuperar una lectura.
Cada objeto cercano conserva su nombre, distancia y altura, y añade dirección
en ocho sectores desde el cursor con el rumbo de la cámara. Un rumbo no disponible
se anuncia sin inventarlo; un objeto directamente encima/debajo omite la dirección
horizontal. Las escaleras usan el punto más cercano de su volumen. «Cerca» indica
medidas desde el cursor; «Cursor» introduce después su posición desde el personaje.
Si no hay lista cercana, se omite esa etiqueta redundante. Todos los objetos se
conservan: se recortan palabras de interfaz, no resultados del barrido.
Se siguen leyendo todos los cercanos, incluidos nombres repetidos, sin cambiar
filtros, órdenes, estados de personajes, reglas de llegada ni selección de plantas.
Pendiente de validación con NVDA: barrido rápido con incertidumbre, F1 para ayuda,
cambio de cámara, ocho direcciones, objetos sobre el cursor, nombres repetidos
y escaleras. Compilación Release x64 con v100 correcta; comprobación temporal
del código real de direcciones con 16 orientaciones de cámara, límites de sector,
coincidencia horizontal y rumbo desconocido, y de estados de incertidumbre repetidos.
Claves y parámetros de voz comprobados en inglés y español. Esto no sustituye
la validación auditiva dentro del juego.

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

**Fase 0 cerrada; Fases 1 y 2 en marcha.** De la Fase 0: P0-0 (git), P0-1 (auditoría del
juego virgen), P0-2 (RE_Kenshi v0.3.5 sobre 1.0.68), P0-3 (el mod dice su nombre y
versión), P0-3b (ese anuncio ya no va en un temporizador: lo dispara el hook de
`TitleScreen`), P0-4 (la capa de voz completa), P0-5 (instalador, desinstalador y
empaquetado) y P0-6 (inventario offline de la UI).

**P1-1 hecho y verificado de oído (2 sep 2026): todo el flujo previo a la partida se
navega con teclado y se lee.** Menú principal, elección de comienzo, opciones
avanzadas, creación de personaje, los diálogos de importar y exportar, y los cuadros
de mensaje.

**P2-1 hecho y verificado de oído (2 sep 2026): el estado esencial de la partida ya se
consulta por teclado.** S dice nombre y estado; H, hambre y salud; Mayús+T, día, hora y
dinero; Espacio anuncia pausa/reanudación; F2/F3/F4 anuncian las velocidades. Q, W, E,
A, S y D quedan desligadas de la cámara en memoria, junto con H de su gizmo, sin tocar
`controls.cfg`. Alt y Control anulan los atajos del HUD para que Alt+F4 no anuncie F4.

**P2-2 completo y filtrado, pendiente de verificar de oído (2 sep 2026): Alt+A dice
dónde estás y qué hay.** La lista abre siempre en **aliados**, e izquierda y derecha
recorren aliados → edificios → objetos → recursos → hostiles → neutrales: primero las
cosas, después las personas, para que cada clase quede junto a la suya. La guía cuenta la lista —que es
también como la lista dice cuál de las cuatro es— y después dice dónde estás: rumbo en
rosa de ocho vientos, ciudad, región del bioma y piso si no es el bajo. Cada fila dice
nombre, reloj, distancia y, si no comparte piso contigo, cuántos pisos de
diferencia hay y en cuál está —la diferencia es la instrucción, el piso absoluto es
la respuesta a «arriba ¿hasta dónde?», que deja de ser obvia en cuanto el jugador
no está en la planta baja—, y guarda el `hand` del
objeto, que es lo que P2-3 y P2-4 entregarán al juego.

El filtro no es comodidad. Kenshi archiva cada lámpara, alfombra, barril y estantería
como `BUILDING`, así que un barrido sin filtrar llenaba las 200 filas con mobiliario a
tres metros y no llegaba nunca a los personajes: el log del 2 sep lo probó, con «0
hostiles» dicho sobre una burbuja del tamaño de una habitación mientras se anunciaban
cien metros de radio. Ahora cada filtro le hace al juego una pregunta de un solo tipo y
el tope se aplica dentro de una categoría, no entre todas. Los aliados, además, se piden
por su nombre —`getAllPlayerCharacters`— y no se cortan por radio.

Y los **edificios llevan un segundo juicio**, porque el tipo no basta: Kenshi archiva un
cartel colgado y una puerta bajo el mismo `BUILDING`. Entra lo que se puede usar
(`getUseableStuff`), lo que es puerta (`isDoor`), lo que se puede entrar (`hasInterior`)
y las tiendas (`isAShop`); los carteles se caen siempre. El barrido pide diez veces el
tope antes de juzgar, porque el corte del motor llega antes que nuestra opinión, y el
mod escribe en el log lo aceptado y lo descartado con su motivo.
`sonar_buildings_interactable_only` lo apaga.

Y hay un tercer juicio, que costó dos intentos: Kenshi **planta marcadores invisibles**
para que sus propios personajes sepan dónde sentarse, dormir o hacer guardia. Son
edificios, dicen que se pueden usar, dicen que son visibles y que están físicamente ahí
—`isPhysical()` no los caza, se probó— y donde dicen que hay algo no hay nada: un
barrido del Hub encontró **58**. Nada en el juego los separa del mobiliario de verdad,
así que se excluyen **por identidad**, con una lista en el `.cfg`
(`sonar_excluded_buildings`) que se compara contra el nombre **y** contra el `stringID`
del FCS. Las dos formas, porque fallan distinto: el nombre se lee pero se traduce, el id
no se lee pero no cambia nunca.

Los **yacimientos van en lista propia**: en un sitio de minería son a lo que has ido, y
en cualquier otro son casi todo lo que hay —un barrido en el Hub dio 96 nodos de cobre y
hierro entre 196 edificios—. Kenshi archiva un nodo de cobre igual que un banco de
trabajo y no hay bandera que los separe, así que se distinguen **por el nombre**, y por
eso los fragmentos a buscar están en el `.cfg` (`sonar_resource_names`) y no en el
código: un nombre cambia con el idioma. El log anota además el `stringID` del FCS de
cada edificio, que es el único nombre que no cambia, para el día que este juicio deje de
hacerse sobre palabras en inglés.

El rumbo va primero porque **todas las horas se miden desde él**; si el juego no lo da,
se dice que no está disponible en vez de inventarlo. Cada arranque del juego estrena
log, y el anterior se guarda una vez como `.prev.log`.

De lo que quedaba pendiente en P2-2 se hizo **el cierre con retroceso**, que no era
comodidad sino infracción de la convención de la Fase 1: Escape lo atiende Kenshi por su
cuenta y vuelve a ser suyo. El reescaneo sin cerrar y el volcado de la instantánea al
log se **descartan** —dar una orden cierra la lista, así que volver a mirar es abrirla
otra vez, y el log ya escribe cada fila aceptada y cada descartada con su motivo—.

**P2-3 hecho y verificado de oído (3 sep 2026): desde una fila del sonar se manda.** Un
objetivo a seis metros se oyó «justo a tu lado» tras ordenar ir hacia él, y hablar dejó
al personaje en `Goal: Talking`. Son las dos teclas que equivalen a los dos clics de Kenshi:
**Intro** manda a los seleccionados hacia esa fila —clic derecho— y **Mayús+Intro** abre
el menú de órdenes del propio juego y lo lee —clic derecho con mayúsculas—, con arriba y
abajo para moverse, Intro para tomar una y retroceso para salir.

Adónde caminar se le pregunta al objetivo con `getPositionForWaypoint`, porque una
puerta contesta con su umbral y no con su centro; la orden sale por
`newPlayerTaskSelectedCharacters(MOVE_CUS_ORDERED, …)` con el `hand` que cada fila
guarda desde P2-2. La orden se da en un mundo congelado y se cumple cuando vuelve a
correr, así que ordenar **cierra la lista**. Lo que se dice al ordenar lo dice el mod:
«X va hacia Y» no existe en ningún registro del juego.

**El menú contextual de Kenshi es un callejón sin salida, y está medido** (3 sep 2026).
`showContextMenu` monta el widget, lo hace visible y le pone el nombre —el log lo dice
seis veces: `menuGUI built, root visible, the game lists 0 orders`—, pero **no llena
`ContextMenu::orders`**: eso lo hace el juego por el camino del ratón, en
`playerControl`, que es privado. Y llenarlo nosotros tampoco vale: `lektor` no tiene
`push_back`, es un puntero crudo del asignador `nedpooling` de Ogre, y reservar aquí
para que el juego libere allí es el error de montón que este proyecto ya pagó una vez.

**Y `getPlayerTaskProbability` tampoco es lo que su nombre dice.** Medido el 3 sep:
acepta exactamente dos de las 291 tareas contra cualquier objetivo —228
`STEALTH_KNOCKOUT` y 246 `KIDNAP_ORDER`—, que son las dos únicas órdenes con porcentaje.
Responde «¿tiene esto una probabilidad?», no «¿se puede?». El otro oráculo,
`isOrderValidForSelection`, dijo que sí a 290 de 290: tampoco filtra.

Así que **la lista sale de lo que el objetivo es** —`isDoor`, `hasDoorLock`,
`hasInterior`, `isAShop`, `getUseableStuff`, `canDismantle`, `isDamaged`; `isDead`,
`isDown`, `isUnconcious`— y se emite con `addOrderSelectedCharacters`. La probabilidad
solo sirve para poner el porcentaje y para **retirar** una orden cuando viene negativa.
El precio es que **los nombres los pone `L10n`**, no Kenshi: el juego los tiene y no los
dibuja nunca sin un ratón encima, que es el único caso en que el §9 lo permite. La tabla
es corta a propósito: una orden ofrecida que no hace nada es peor que una que falta.

Dos trampas más: las teclas del sonar van en el mapa de juego y no en el de menús,
porque `return` ya es «activar» para el cursor de la Fase 1; y la lista de órdenes no
guarda ni un puntero al juego —el objetivo va como `hand`, las órdenes como números—,
porque ahí fuera no hay `IUnlinkWidget` que avise de una muerte.

**P2-3c escrito y sin verificar de oído (3 sep 2026): Alt+E empuja un cursor por el
mundo con la cámara encima.** Las flechas siguen la pantalla —arriba es hacia donde
mira la cámara, abajo vuelve y los lados siguen sus costados— y mayúsculas alarga el
paso. El sonar usa ese mismo rumbo de cámara para sus horas. Dice el terreno del punto,
su elevación y dónde está con las palabras del sonar: reloj, distancia y pisos medidos
desde el personaje. Inicio lo devuelve al personaje, **fin dice lo que
la cámara ve** —`isVisible`: la única pregunta que un jugador ciego no había podido
hacer nunca—, las páginas cambian de piso, e **Intro manda siempre a ese punto del
terreno**: andar hasta un punto cualquiera es lo que la lista no podía hacer y es la mayor
parte de moverse por Kenshi. La cámara se devuelve como se encontró, seguimiento
incluido, porque moverla es una acción visible que el jugador no pidió. Mientras está
abierto se usa `CameraClass::teleport`: `focusCamera` solo fija una transición suave y
esa transición no avanza con el mundo pausado. La altura se
recalcula del piso en cada paso; las órdenes sin ruta se rechazan y se anuncia llegada
o bloqueo. R cancela el
movimiento y lo confirma de viva voz. La primera prueba auditiva confirmó que la
orientación ya se entiende y que se sabe si el personaje pudo moverse. Después de esa
prueba el paso normal quedó en cuatro metros y el largo en doce, y el terreno despejado
dice también su nivel de elevación; esas correcciones siguen por oír. Con el rayo
nombrando objetos el par vuelve a **un metro y cuatro**: ahora un paso tiene que poder
caer encima de algo, y una persona mide alrededor de un metro.

La captura y el log de la prueba siguiente encontraron una mentira concreta: tras un
solo paso sobre suelo visiblemente vacío se decía «Camp Bed». No era foco, sino una
búsqueda horizontal de cuatro metros alrededor del cursor; el propio juego contestó
después `pointer is over nothing`. Esa proximidad se retiró entera: el explorador solo
afirma el terreno que conoce mientras el rayo no encuentre nada. Intro sigue yendo
siempre al terreno.

La primera medición del foco nativo también corrigió su propia premisa: la cámara tarda
en llegar y el cursor 3D no está necesariamente en el centro del fotograma. Ahora se
proyecta el punto real con las matrices de vista y proyección de Ogre, y se escribe solo
`mPosAbs` —la prueba dio `mPos 0,0` y `mPosAbs 960,540` con el ratón quieto en el
centro: el primero es movimiento, no posición normalizada—. Antes de las matrices se
resta `Renderer::getSceneRelativeOrigin()`: Kenshi guarda mundo absoluto y Ogre dibuja
alrededor de un origen flotante.

**Y `mouseScan()` no era la fuente que parecía** (4 sep 2026). Devolvió `nothing` en
todos los casos, también sobre cosas a la vista: `selectedObject` lo llena el manejo de
ratón del juego, que es justo el código que no corre con el control desactivado. La
inclusión de objetos construida encima no podía funcionar. La fuente es ahora
**`UtilityT::mouseTrace`**, que recibe la coordenada de pantalla como argumento y
devuelve la intersección física —altura, colisión y oclusión—, con el `hand` del objeto
atravesado; `mouseScan()` se conserva solo como comparación en el log, porque sigue
siendo el único camino por el que el juego entregaría sus propios nombres de órdenes.

El rayo trae además **la comprobación que la proximidad nunca tuvo**: se dispara hacia
el cursor, así que lo que pertenece al cursor cae sobre él, y el objeto solo se nombra
si el impacto queda dentro de `explorer_focus_tolerance_metres` (tres por defecto). Un
impacto que se queda corto es una pared interpuesta, y nombrarla sería el «Camp Bed» por
otra ruta. El `physHit` va con `doNotAbort = false` a propósito, porque una traza que se
rinde deja registro y una que se niega a rendirse esperaría a la física desde el hilo de
UI; la máscara es `0xFFFFFFFF` porque Kenshi mete el piso dentro del grupo de colisión.
Y el `#include` de `UtilityT.h` va aislado tras `#pragma warning(disable: 4099)`, igual
que en `Navigation.cpp`: dentro del SDK, `NxShape` es `struct` en una cabecera y `class`
en otra.

**La primera partida con el rayo probó el caso positivo y encontró un segundo
hallazgo** (4 sep 2026). `Camp Bed` sonó de nuevo, esta vez a dos centímetros del punto
apuntado: foco, no proximidad. Y una duda que la cabecera no resolvía —si el argumento
`mouse` de `mouseTrace` va en píxeles o en fracción de pantalla— se cerró sola: un
fotograma disparó las dos convenciones con valores que no podían coincidir por azar, y
las dos volvieron con el mismo impacto, unidad por unidad. El argumento **no dirige el
rayo**. Lo dirige `::key->mPosAbs`, el puntero real del juego, que es justo lo que
`PointMouse` escribe antes de la traza y lo que `explorer_mouse_pointer` gobierna: con
ese ajuste apagado no hay forma de apuntar el rayo, así que el explorador vuelve a
hablar solo de terreno, como antes de que el rayo existiera. La segunda tentativa de
coordenada se retira; queda una sola traza.

El mismo log delató 27 pulsaciones de 345 —proyección fuera de encuadre o traza
abortada— donde el explorador decía «terreno despejado» sin haberlo comprobado: un nulo
servía para «no hay nada» y para «no se pudo preguntar» a la vez. Ahora el resultado de
un fotograma es uno de tres —objeto, terreno o desconocido—, y «desconocido» no se
anuncia: pide hasta tres reintentos en fotogramas siguientes antes de admitir, con
`explorer.unknown`, que no se sabe qué hay ahí.

Botones **no** se tocan: un clic que el jugador no pidió es una orden dada en su nombre.
El límite que no se rodea sigue en pie: un rayo se para en lo primero sólido, así que
**el sonar alcanza cosas que la vista no**, y por eso el explorador complementa la lista
en vez de sustituirla.

Dos módulos salieron del sonar para que los dos hablen igual: `Bearings` —reloj, rosa
de los vientos, distancia— y `World` —el juicio sobre edificios: carteles, marcadores
invisibles, yacimientos—. No es limpieza: el sonar y la vista que Fin enumera no
pueden discrepar sobre qué edificio merece nombrarse.
Y el cursor son tres floats porque `Ogre::Vector3` es `dllimport` y `OgreMain` no se
enlaza, así que ni su constructor inline de tres floats resuelve: se le pide uno al
juego y se le sobrescriben los campos.

**P2-3b hecho y verificado de oído (3 sep 2026): el registro del juego se oye según
ocurre.** La pestaña DIALOGUE de la ventana de M es `ManagementScreen` y tiene
embudo —`addMessage(owner, message, MessageLogColor)`—, así que el módulo `Journal` se
engancha ahí y cada línea se dice sin abrir ninguna ventana, por el canal en cola: lo
que el registro cuenta ya ocurrió —se oyó al barman hablar y Alt+D lo repitió después—. El hook llama primero al original y no toca MyGUI,
porque el `shared_mutex` de la cabecera dice que esas líneas llegan desde hilos que no
son el de UI; `Speech::Say` solo encola, así que encaja.

Y se puede volver sobre ello: **Alt+D** abre las últimas líneas, la más reciente
primero, con arriba y abajo para recorrerlas y retroceso para salir, y con el mundo en
pausa mientras dura. El historial es **copia nuestra** —cien líneas por defecto,
`journal_history`— y no una relectura del `EditBox`: el historial renderizado sigue
siendo el caso del **texto largo** pendiente de la Fase 1, y este paso no lo necesitaba.
La copia se borra al cargar partida, va bajo candado propio porque se escribe desde los
hilos del juego, y se limpia al guardarse y no al hablarse.


**P2-3d escrito y sin verificar de oído (4 sep 2026): la cámara tiene teclas, y con
ellas el mod deja de heredar su propio sistema de coordenadas.** No es una vista para
quien no ve: es que **todas las horas del reloj se miden desde el rumbo de la cámara**
—`Navigation::ReadView` lo saca de `getFacingDirection`, y el sonar y el explorador
contestan con él—, y ese rumbo lo fijaba lo último que hubiera movido la cámara, sin
forma de leerlo ni de cambiarlo. Y pesa dos veces dentro del explorador, porque el rayo
que nombra objetos sale **de la cámara** a través del cursor: la cámara decide la
oclusión, la puntería —un rayo rasante convierte un píxel de error en muchos metros— y
si el punto está siquiera en el encuadre.

Alt y las flechas: izquierda y derecha giran, arriba y abajo cambian el ángulo. Alt con
más o menos acerca y aleja. **Alt+Z dice rumbo, elevación y distancia**, que es la tecla
que convierte el marco de referencia en algo comprobable. Mayús es paso fino en las
tres. Alt+1/2/3 son preajustes con nombre en el `.cfg` (`camera_presets`), y no son tres
gustos sino **tres instrumentos**: cenital no tiene nada entre la cámara y el suelo, así
que el rayo es fiable y «terreno despejado» es una afirmación sostenible; rasante para
el rayo en lo que hay a la altura de la cabeza, que es la pregunta «qué me tapa el
paso». El giro salta **de viento en viento**, ocho pulsaciones la vuelta: el mod lee el
teclado por flancos y no hay autorrepetición, pero sobre todo un rumbo que siempre cae
sobre un viento es un rumbo que `Bearings` nombra exacto. Para un jugador vidente eso
sería una regresión; aquí es el objetivo. Las teclas no actúan con el sonar o el
registro abiertos: esas listas son instantáneas tomadas con el rumbo de ese momento, y
girar por debajo no cambiaría lo que dicen, solo lo volvería falso.

**Y `CameraClass` mintió en casi todo lo que su cabecera sugería.** Cuatro medidas del
4 sep, cada una contra una hipótesis razonable que resultó falsa:

- **`getFacingDirection()` devuelve la dirección aplanada.** `y` salió 0 en las 105
  medidas de la primera sesión, sobre una cámara que las capturas muestran picada y con
  el explorador informando de terreno en el nivel 15. Solo sirve para el rumbo. La
  elevación se lee de la **tercera fila de `getViewMatrix()`** —el eje «atrás» de la
  cámara en coordenadas de mundo, negado—, que es el mismo instrumento con el que
  `Explorer::ProjectCursor` acierta a centímetros. Ahora lee −30°, el picado por defecto.
- **`yaw` y `pitch` no son la orientación viva.** Leen 0 antes y después de `rotate()`,
  siempre. Los offsets de la cabecera cuadran; los campos no son lo que parecen.
- **El guiñado va por `rotate()` + `rotationUpdate()`, y es síncrono.** 15,17 unidades
  de campo por grado —ni radianes ni grados: un acumulador de arrastre de ratón, que es
  lo que sugerían `isRotating` y `lastMousePos`—. `asked for 45, went from 0 to 44`.
- **El pitch va por `rotate()` + `update()`, y es asíncrono.** `rotate()` solo
  **acumula**; `update()` lo descarga a lo largo de los fotogramas siguientes.
  `rotationUpdate()` no lo toca.

Esa última asimetría costó un accidente que vale la pena recordar entero, porque es el
motivo de la forma del código: un bucle que empuja y mide **dentro de la misma llamada**
leía «no se movió» cada vez mientras apilaba deuda invisible. Veintiséis pulsaciones se
apilaron, un `update()` las descargó juntas, y la cámara voló de −30° a **+12°** —pasada
la horizontal, mirando al cielo, contra el tope de Kenshi—. Peor: el bucle midió su
escala **durante esa carrera**, atribuyéndose un movimiento que no era suyo, y le salió
**el signo cambiado**. A partir de ahí las 107 pulsaciones restantes empujaron contra el
techo sin poder bajar.

De ahí las tres reglas del módulo:

- **El pitch es un controlador por fotogramas, no un bucle.** Un empujón por fotograma y
  releer la verdad antes del siguiente, que es la única forma correcta cuando el efecto
  llega después del empujón. No puede acumular deuda porque nunca empuja dos veces sin
  mirar en medio, y converge sin saber la unidad. **El tope por fotograma va en grados,
  no en unidades de campo**, que es lo que impide que una ganancia mal estimada se
  vuelva un salto de cuarenta grados.
- **Guarda de signo en los dos ejes.** La magnitud puede derivar; el signo se aprende una
  vez y no se invierte nunca. Una magnitud equivocada cuesta unos fotogramas; un signo
  equivocado cuesta el mando. Mientras la ganancia es una suposición, el empujón se
  limita a dos grados, así que un signo mal supuesto cuesta dos grados y se corrige al
  fotograma siguiente.
- **Nada se anuncia de lo pedido, solo de lo medido, y nunca antes de tiempo.** Elevación
  y zoom devuelven frase vacía en la pulsación y las dice `Camera::Tick` cuando la cámara
  ha parado. Eso arregló de paso el zoom, que llevaba toda la sesión anunciando la
  distancia **anterior**: `setZoomDist` fija un destino que Kenshi suaviza, y leerlo en la
  misma llamada devuelve el valor de antes. Kenshi además topa la distancia en unas 2000
  unidades, así que el máximo del `.cfg` no se alcanza. Hablar de una medida tomada
  demasiado pronto es la misma falta que hablar de lo pedido en vez de lo ocurrido.

Girar o inclinar con el explorador abierto **vuelve a leer el cursor**, y la línea de la
cámara entra como **prefijo** de ese re-anuncio (`Explorer::Refresh`) y no como frase
aparte, que la segunda interrumpiría. Ese es el bucle nuevo: giras y oyes si ahora sí se
ve.

Y un cambio con alcance fuera de la cámara: `Keys::GameplayOf` deja caer **solo** Mayús
manteniendo Control y Alt, para que Mayús signifique «paso fino» sin duplicar cada línea
del `.cfg`. La protección de Alt+F4 sigue en pie —Mayús+Alt+F4 pasa a ser Alt+F4, que no
está atado a nada—; el efecto lateral es que Mayús+Alt+A abre el sonar.

**La escala del mundo estaba diez veces mal, y se midió el 4 sep 2026.**
`sonar_units_per_metre` valía **100** desde el primer día y era una suposición: la API
recuperada no documenta la unidad. Pasa a **10**. Todo lo que el mod decía sobre
distancias era una décima parte de la verdad, y el síntoma que lo destapó fue un jugador
que no encontraba nunca a alguien que la lista situaba «a un metro al frente».

El ancla es `Character::getRadius()`, la única longitud de un barrido cuyo tamaño real se
conoce: contesta **4 unidades** para un humano, y una persona mide unos cuatro décimos de
metro de hombro a hombro. Tres lecturas del mismo barrido coinciden: el vecino de «un
metro» estaba a **75 unidades** —siete metros y medio—; alguien que la lista ponía medio
metro por encima estaba **59 unidades** arriba, que son dos plantas y el pueblo es ruinas
con gente en los tejados; y las cabras y esclavistas que llenaban la lista a «86 metros»
estaban a **8600 unidades**, el asentamiento de al lado, colados porque un radio de cien
metros pedía en realidad un kilómetro.

El arreglo es una línea, pero **cambia el significado de todos los ajustes en metros**, y
casi siempre para bien: la tolerancia del foco del explorador eran 30 metros reales y
ahora son 3, que es lo que su comentario decía desde el principio; el radio del sonar
deja de ser un kilómetro; y `camera_zoom_max_metres` sube a 200 porque el tope de los
2000 unidades de Kenshi es eso. El paso largo del explorador sube de 4 a 10 por lo
contrario: 4 eran 40 metros reales y ahora serían 4 de verdad.

La lección para el resto del proyecto es la del comentario que ya llevaba puesto y nadie
cobró: **una constante marcada como convención adivinada es una constante sin medir**, y
las que multiplican a todas las demás se miden primero. Cada fila del barrido escribe
ahora en el log su posición absoluta, su distancia cruda en unidades y **cuántas unidades
de altura** la separan del jugador —`Bearings::View` ganó una `y` para eso—, porque una
fila que dice «un metro» y no se encuentra tiene dos causas posibles, la escala y la
altura, y la frase hablada no las distingue: `Distance` mide solo en x y z, así que
alguien subido a una muralla está «a un metro» y seis por encima de tu cabeza, y
`getFloor` solo lo caza si Kenshi considera ese sitio un piso.

**Y Fin dice ahora las ciudades, porque medido no las decía (6 sep 2026).** Con The Hub
en pantalla, a doscientos metros, la tecla contestaba «2 cosas a la vista: Leaf, Iron
Resource». No falló la visibilidad: **el barrido es una esfera de cien metros centrada en
el cursor**, y el pueblo estaba fuera, así que nunca llegó a ser candidato. Veintitrés
segundos antes, con el cursor empujado ochenta metros hacia el pueblo, **la misma tecla
había contestado veintinueve cosas** y nombrado la Longhouse a 131 metros, el Outhouse a
134 y el Small Shack a 140. Correcto según el código e indescifrable desde fuera: la
respuesta se movía con el cursor mientras **las distancias se dicen desde el personaje**,
y nada de lo hablado lo delataba —de ahí un impacto a 131 metros salido de un barrido de
cien—.

Los **hitos** —los asentamientos— quedan **exentos de ese radio**, que es la regla que el
sonar ya aplica a tu propia escuadra: algo que quieres saber a trescientos metros no
puede cortarlo un radio elegido para el mobiliario. Se piden a `TownList::getAllTowns`,
se filtran por el frustum de la cámara y por `explorer_landmark_radius_metres` (dos
kilómetros), y **van al final**, detrás de la lista cercana: «1 cosa a la vista.
Iron Resource, a las 9, 3 metros. The Hub, a las 11, 169 metros». Iban delante en el
primer intento, razonando que un hito es lo que te orienta, y **al oírlo se vio que es al
revés**: el pueblo es justo la parte que **no cambia** entre dos pulsaciones, así que
ponerlo primero obliga a oír quince sílabas repetidas antes de llegar a lo que se movió.
La lista cercana contesta «¿qué acabo de señalar?»; el pueblo es el fondo sobre el que
ocurre, y el fondo va al final, donde se puede pisar. **El personaje seleccionado sale de
la lista** por el mismo motivo que en el sonar: todos los rumbos se miden desde él, así
que nombrarlo gasta una frase entera para decir que estás donde estás. Solo se nombra lo
descubierto —`getKnownName`— y el pueblo nulo se descarta por identidad, como en
`TownAtPoint`. Los pisos van a cero a propósito: una ciudad no tiene planta, contesta
cero, y desde un segundo piso la resta pondría «dos pisos abajo» sobre un pueblo entero.
Nombrar la ciudad y no su mobiliario es además la respuesta honesta a la pregunta: quien
mira hacia allí no ve un retrete a 134 metros, ve The Hub. El barrido cercano escribe
ahora en el log dónde se centró y con qué radio, que es lo que faltaba para poder
diagnosticarlo.

Queda dicho lo que `isVisible` **no** es: una prueba de frustum, no de oclusión. Contesta
«¿está este punto dentro del volumen de visión?», así que un edificio detrás de una
colina la pasa.

**Y el paso corto sube de uno a tres metros** (`explorer_step_metres`), por uso y no por
teoría: a un metro, cruzar el suelo vacío entre dos cosas que merecen mirarse cuesta
decenas de pulsaciones y cada una gasta una frase hablada. Tres sigue siendo bastante
corto para caer sobre una persona.

**P2-3e hecho y verificado de oído (5 sep 2026): el explorador dice de qué es el
suelo y en qué sitio del mundo estás.** Son las dos preguntas que un punto contesta por
sí solo, sin que nada tenga que estar encima, y llegan justo donde el explorador era más
pobre: el rayo informa de lo que *hay*, y el suelo desnudo es el caso en que no informa
de nada, así que la línea menos útil era también la más frecuente.

El suelo sale de `ZoneManager::getGroundType`, que **recibe la posición** —igual que
`getBiome`, y por eso las dos se preguntan del cursor y no del jugador—: la misma
clasificación con la que Kenshi decide qué sonido hace una bota. Nueve valores, y el que
lo justifica es **el agua**, porque las otras ocho matizan «terreno despejado» y el agua
lo **contradice**. Un valor fuera del enum se calla y se dice la frase de antes: un suelo
que no se supo leer no puede sonar como uno que sí. Y queda **una medida abierta**:
`getGroundType` lleva tres sesiones contestando «dirt» y solo «dirt», dentro del Hub,
fuera de sus murallas y sobre la roca de Swampfeeder Canyon. Puede ser honesto, pero eso
mismo se dijo de `sonar_units_per_metre`, así que el log escribe ahora tipo, **índice de
material crudo** y **nombre del sonido**: si el índice se mueve y el tipo no, el detalle
muere en el agrupamiento.

El sitio son el asentamiento y la región, con las palabras del sonar y en su orden
—dos formas distintas de decir lo mismo solo pueden significar, para quien no ve, que
discrepan—. Tres hallazgos del log del 5 sep: preguntarle **al objeto que el rayo tocó**
hacía **parpadear el pueblo con el rayo** —dentro del Hub, sin salir nunca, decía «The
Hub» solo en los fotogramas que caían sobre una rampa de muralla—, así que se le pregunta
**al punto** con `getNearestWithinItsRadius` y el objeto queda de respaldo; Kenshi
contesta «ningún asentamiento» **con un asentamiento** —un pueblo nulo llamado «Nowhere»,
a cuatro kilómetros y medio, que se dijo treinta y seis veces— y se descarta por
identidad contra `getNullTown()`, no por ese nombre, que es texto del FCS; y el radio de
un pueblo es **todo lo que reclama**, 2500 unidades en el Hub, que es por qué el cursor
se creía dentro a doscientos treinta y cuatro metros. `withinBordersRange` resultó ser
ese radio con un dial, y el cuarto por defecto está **medido**: las once murallas que el
rayo tocó estaban entre 370 y 544 unidades del centro y un cuarto de 2500 son 625. Un
pueblo y once muestras, y por eso es `explorer_town_borders_percent`.

El sitio **se dice solo cuando cambia**, y ese ahorro es el rasgo, no una economía: un
paso es un metro y un pueblo mide cientos, así que repetirlo sería la parte que nadie oye
y empujaría el reloj y la distancia al final. Callado significa «sigues donde estabas», y
oír una región significa **acabas de cruzar una frontera**, que es un dato que nada más
en el mod daba. Salir de un pueblo se dice con nombre propio —«Fuera de The Hub»— porque
callar ya significa otra cosa. De ahí la tecla: **Z suelta**, junto a la Alt+Z de la
cámara, y el par es la mnemotecnia —Alt+Z dice dónde está la cámara, Z dónde estás en el
mundo—; sin ella, preguntar exigía cerrar el explorador y abrirlo, que devuelve el cursor
al personaje y tira el sitio examinado. No dispara rayo, contesta en corto y sobre
terreno sin pueblo **no inventa uno**. Lo dicho y lo sabido se guardan aparte —el ahorro
es de palabras, la tecla necesita hechos—, ni el pueblo ni la región se apuntan como
vacíos cuando no se pudieron leer —«no hay» y «no se pudo preguntar» son la distinción
que `explorer.unknown` ya hace con el rayo—, y el pueblo se guarda por su **nombre**,
porque un `RootObject*` entre fotogramas es un puntero a un mundo vivo sin
`IUnlinkWidget` que avise.

**Y `pathExists` no soporta el peso que se le puso.** La comprobación previa de ruta pasa
a ser advertencia y no rechazo (`movement_check_path`, apagado): la primera orden de una
sesión contestó ruta sí, el personaje anduvo y llegó, y **todas** las posteriores
contestaron ruta no, incluida una a **tres metros** sobre tierra abierta. Una
comprobación que acierta una vez y luego lo rechaza todo es una puerta que se cierra por
dentro. No se pierde nada: `Navigation::Tick` ya anuncia el bloqueo desde lo que el
personaje **hace**, que es una medida y no una predicción, y de los dos fallos posibles
el falso «no hay ruta» es el peor, porque rechaza una orden que el juego habría cumplido
y lo dice con voz de certeza.

**P2-7a escrito y sin verificar de oído (5 sep 2026): el mod ya habla sin que se lo
pregunten.** Todo lo anterior era *pull* —sonar, explorador, consultas del HUD, cámara: el
jugador pregunta y el mod contesta— y **Kenshi es un juego push**: un bandido se acerca, te
muerde, te desangras y te caes. La única excepción era `Journal`, que solo lleva lo que
Kenshi decide escribir en su propio registro, y casi nada de esto lo escribe ahí.

El módulo `Watcher` mira a los tuyos en cada fotograma y dice los **cambios**: combate,
derribo, inconsciencia, agonía, hemorragia, hambre, mutilación, muerte, la sangre por
bandas de porcentaje, y los hostiles que se acercan. Un evento tiene **tres destinos**:
la voz —canal en cola, solo lo que pasa los filtros—, **el historial de `Journal`**
—siempre y entero, que es lo que Alt+D repasa— y el log con los números crudos. Va al
**mismo** historial que las líneas de Kenshi, no a uno nuevo: las dos cosas contestan «qué
acaba de pasar» y dos listas obligarían a adivinar en cuál quedó lo que uno se perdió. De
ahí `Journal::Note`, que registra y **no** habla. Apagar la voz cuesta la interrupción,
nunca la información.

Cuatro reglas, y cada una es el fallo que tendría la versión obvia. **Flancos, nunca
estados**, o «sangrando» sonaría sesenta veces por segundo. **La primera lectura de
alguien es la línea base**, o cargar una partida con un compañero ya inconsciente lo
anunciaría como recién ocurrido. **Un cambio tiene que sostenerse** (`watch_settle_ms`,
segundo y medio) porque el modo combate de Kenshi parpadea alrededor de una pelea —y **la
muerte es la excepción**, se dice al instante: no puede parpadear y no puede esperar—. Y
**la voz tiene presupuesto y el registro no**: diez personas entrando en combate son veinte
segundos durante los cuales la pelea sigue sin el jugador, así que se dicen las más graves
y la tanda **acaba diciendo cuántas se guardaron**, porque el silencio sobre un aviso
retenido no se distingue de que no haya pasado nada.

**Los juicios los pone el juego.** `isInCombatMode`, `isUnconcious`, `isDown`,
`isProbablyDying`, `isInBloodlossTrauma`, `isReallyHungry`, `isCrippled` e `isDead` son
opiniones de Kenshi, así que el mod no puede discrepar con el juego sobre si alguien está
en apuros; `isDown` se lee restando `isUnconcious`, o un derribo daría dos frases sobre el
mismo cuerpo. Lo único numérico es la sangre, y va **como porcentaje de `getMaxBlood()`**:
una razón no descansa sobre ninguna unidad adivinada, que es la lección de
`sonar_units_per_metre` aplicada antes y no después. **Del hambre está medida la escala y no el umbral**
(6 sep 2026): el número del HUD es `hunger × 100` —dos sesiones contra dos capturas—, pero
`isReallyHungry()` sigue en `no` a 2,99 y el ritmo son unos 35 puntos de HUD por día de
juego, así que el flanco solo se ve dejando correr el mundo varios días. Se anuncia con el
juicio del juego y el valor crudo va al log cada medio minuto
(`watch_vitals_log_seconds`). Esa primera traza falló **por el instrumento**: castaba los
floats a entero y escribió `hunger 2, overall health 0` sobre un personaje sano a 299 de
hambre. De ahí `Text::Decimal`, y de ahí que la sangre vaya como razón —`75.750 de
75.750`, el personaje **lleno**, con el HUD mostrando «75»—.

Los hostiles se barren **en un temporizador** y una tanda es **una frase** —«tres hostiles
acercándose, Dust Bandit, a las 2, 30 metros»—, con histéresis de vez y media el radio para
que una patrulla paseando el borde no se anuncie sin parar, y con Alt+A a una tecla para el
resto. La limitación va escrita: se barre alrededor del **seleccionado**, así que una base
a la que se acercan mientras el jugador está en otro sitio no está cubierta. Y un guardia
de una línea hace de puerta para todo: **con el mundo en pausa el vigía calla**, lo que
cubre de una vez el sonar, el explorador y el registro abiertos sin que ninguno tenga que
saber que existe.

El repo está en **GitHub, privado**: `aefren/WalkingThroughTheBlack`, rama `master`.

`v100` es ya **el toolset por defecto**, no una opción: el plugin enlaza
`KenshiLib.lib` y `MyGUIEngine_x64.lib`. Con él vino el cambio de CRT, de estática a
`msvcr100`/`msvcp100`, y el motivo es el **montón**, no el ABI: la CRT estática de
VC++ 2010 crea su propio heap con `HeapCreate`, así que un `std::string` o un delegado
de MyGUI reservado aquí y liberado dentro de `MyGUIEngine_x64.dll` se libera en el
heap equivocado — y eso no falla en la llamada, falla después, en otro sitio, con la
partida sin guardar.

Las cuatro trampas de `v100` están resueltas en el `.vcxproj` y en `src\compatc10\`,
y explicadas en `docs/pasos-iniciales.md` §1.2. La que hay que recordar al leer código:
**`std::to_string` en VC10 solo tiene tres sobrecargas**, así que un `DWORD` o un
`size_t` son ambiguos. Por eso existe `Text::Number`, y por eso no se usa
`std::to_string` en ningún sitio.

Las dependencias viven en `deps\` (gitignorado). Se rehacen clonando dos repos y
extrayendo Boost; **no** se ejecuta el `Setup.bat` de KenshiLib_Examples_deps, que
escribe cuatro variables de entorno de usuario. Instrucciones exactas en
`docs/pasos-iniciales.md` §7.

Lo que existe:

- `docs/pasos-iniciales.md` — **el documento de referencia. Leerlo antes de planificar
  cualquier trabajo.** Hechos verificados de la máquina, decisión de arquitectura,
  contrato de instalación y el orden de trabajo, con el estado de cada ítem al día.
- `docs/primer-mod.md` — la crónica de P0-3, con lo que costó y por qué.
- `src/WalkingThroughTheBlack/` — el plugin. La capa que no toca el juego: `Plugin`,
  `Speech`, `Text`, `L10n`, `Config`, `KeyValues`, `Log`, `Paths`, `Version.h`. La que
  sí: `Game.h` (la única puerta a KenshiLib, MyGUI, Ogre y Boost), `Hooks` (los
  constructores que engancha), `Widgets` (leer el árbol de MyGUI), `Cursor` (dónde
  está el jugador), `Keys` (qué significa cada tecla), `Hud` (las consultas de la
  partida, que se leen de OIS para no robarle el foco a Kenshi), `Sonar` (la lista de
  lo que hay cerca, que no recorre widgets porque ahí fuera no hay ninguno),
  `Explorer` (el cursor que sí se empuja por el mundo, con la cámara y el puntero de
  Kenshi encima), `Bearings` (reloj, rumbo y distancia: el idioma que los dos hablan),
  `World` (qué edificio merece nombrarse), `Journal` (el registro del juego, dicho
  según llega y repasable después), `Camera` (la cámara como instrumento: el rumbo
  del que cuelgan todas las horas, con teclas y con voz), `Watcher` (lo que el mod
  dice sin que se lo pregunten: la mitad *push* del juego), `Sheet` (atributos y
  habilidades, leídos de los números del juego y no de la ventana que abriría C;
  las derivadas y las descripciones sí salen de esa ventana), `Pack` (lo que lleva encima el personaje, leído del inventario del juego y no de su rejilla de iconos), `Panels` (leer un
  `DatapanelGUI` de Kenshi como texto, y provocar el hover del que cuelgan las
  descripciones y los tooltips) y las dos piezas que el resto comparte: `Modal` (el mundo congelado mientras el mod lee: una sola sesión,
  no una por lista) y `Ring` (el cursor circular con la guía en la casilla cero).
- `mod/` — lo que se copia a `mods\WalkingThroughTheBlack\`: `.mod`, `.cfg`,
  `lang/es.lang`, `RE_Kenshi.json`.
- `tools/` — `dev-install.ps1`, `dev-uninstall.ps1`, `map-layouts.ps1`, `_kenshi.ps1`,
  con los `.bat` de la raíz como envoltorio que eleva.
- `installer/` — `_lib.ps1`, `_rekenshi_ini.ps1`, `install.ps1`, `uninstall.ps1`: el
  contrato del §4 y §5. El de `_rekenshi_ini.ps1` es el único archivo del juego que
  editamos y no es del juego: los ajustes de RE_Kenshi. Copia única, compartida con
  `tools/`, porque dos copias derivan y esto escribe en carpeta ajena.
- `packaging/build-release.ps1` — arma `releases/` y el zip.
- `README.md` — el del jugador, en inglés.
- `plugin/RE_Kenshi_v0.3.5/` — RE_Kenshi fijado, con sus licencias; viaja en la release.
- `plugin/Tolk.dll` + `plugin/nvdaControllerClient64.dll`, **x64**.
- `LICENSE` (GPL-3.0), `.gitignore`, este archivo y su gemelo `CLAUDE.md`.

Lo que **no** existe todavía: `CHANGELOG.md`.

## Comandos

```bash
# Compilar el plugin (Release x64 con v100 — Debug está roto en este stack).
# v100 es el valor por defecto de WttbToolset y ya no es negociable: el plugin
# enlaza KenshiLib.lib y MyGUIEngine_x64.lib, compiladas con el ABI de 2010.
msbuild src/WalkingThroughTheBlack/WalkingThroughTheBlack.vcxproj /p:Configuration=Release /p:Platform=x64

# Instalar en la copia de Steam para probar
./dev_install.bat

# Retirarlo dejando el juego como vino
./dev_uninstall.bat

# Armar la release distribuible en releases/ (lee la versión del DLL compilado)
./build-release.bat

# Lo que ejecuta el jugador; ambos elevan y delegan en installer\*.ps1
./install.bat
./uninstall.bat
```

Los dos scripts del instalador aceptan `-GameFolder <ruta>`, que es lo que permite
probarlos contra una carpeta de juego falsa sin tocar la copia de Steam.

No hay tests, y no los habrá en el sentido habitual: la verificación es auditiva
(ver más abajo).

## Arquitectura

Kenshi es C++ propio sobre OGRE 3D + PhysX, sin scripting expuesto y con la UI en
**MyGUI**. La vía es un **plugin nativo in-process**:

```
kenshi_x64.exe
  └─ Ogre lee Plugins_x64.cfg
       └─ RE_Kenshi.dll        (inyección + sistema de plugins)
            └─ KenshiLib.dll   (estructuras del juego + hooks multiplugin)
                 └─ WalkingThroughTheBlack.dll   ← nuestro código
                      ├─ MyGUI  (leer el árbol de widgets)
                      ├─ hooks  (daño, diálogo, selección, ...)
                      └─ Tolk.dll vía LoadLibrary → NVDA / SAPI
```

La diferencia estructural con Battle Brothers: **la voz vive dentro del proceso del
juego**, así que **no hace falta app compañera ni `play.bat`**. El jugador lanza Kenshi
desde Steam como siempre. **Confirmado de oído en P0-3** (1 sep 2026): el Plan B
(named pipe + compañera .NET) queda archivado en `docs/pasos-iniciales.md` §2.2 y §4.7,
no descartado, por si algún día hiciera falta.

Un plugin se instala **como un mod normal de Kenshi**: `mods\WalkingThroughTheBlack\`
con el `.dll`, un `RE_Kenshi.json` (`{"Plugins":["WalkingThroughTheBlack.dll"]}`) y un
`.mod` de 46 bytes (cabecera FCS vacía). Punto de entrada:
`__declspec(dllexport) void startPlugin()`.

### Cómo lee una pantalla (desde P1-1)

Kenshi no tiene teclado: ni foco, ni orden de tabulación, ni flechas, en ninguna
pantalla. El mod trae el suyo, y son cuatro piezas con una responsabilidad cada una:

- **`Hooks`** engancha *constructores* —`TitleScreen`, `CharacterEditWindow`,
  `OpenSaveFileDialog`, `MessageBoxManager::Box`— y registra la raíz MyGUI de cada
  pantalla con una prioridad. Es lo único que sabe de pantallas concretas, y una
  pantalla nueva cuesta unas pocas líneas aquí.
- **`Widgets`** recorre el árbol y devuelve qué hay, en orden de lectura y partido en
  **secciones**. No sabe qué pantalla es.
- **`Cursor`** guarda dónde está el jugador, se queda con el foco de teclado de MyGUI
  mediante un widget invisible de un píxel, y pulsa con `_riseMouseButtonClick()`, que
  es donde acaba un clic de verdad.
- **`Keys`** traduce tecla a intención, con todo configurable.

El cursor tiene **dos ejes**: las flechas se mueven dentro de un panel y Av Pág / Re
Pág cambian de panel. El motivo está en el editor de personaje: es el personaje a la
izquierda y treinta deslizadores de aspecto a la derecha, y ordenar por filas de
píxeles entrelaza las dos columnas.

## Convenciones que vienen de sangre derramada

Salieron de bugs reales en F&H1, Graveyard Keeper y Battle Brothers. No reinventarlas
y, desde P0-4, **no reimplementarlas**: ya están, y entre paréntesis va dónde:

- **Dos canales de voz, nunca uno.** *Interrupt* (el último gana) para foco y
  navegación; **cola FIFO** (no se descarta nada) para eventos de juego. Un interrupt
  vacía la cola. Tratarlo todo igual fue el peor bug de F&H1.
  (`Speech::Interrupt` / `Speech::Queued`. `Say()` encola y vuelve: nunca bloquea al
  hilo del juego, y el que habla es un hilo propio.)
- **De-duplicar en la capa de voz**, no en cada hook (ventana de 0,15 s): dos fuentes
  independientes describirán el mismo evento en el mismo frame. (`dedupe_ms`.)
- **La capa de voz nunca tira el proceso**, y aquí importa el doble: corremos *dentro*
  del juego, así que un fallo nuestro es un crash del juego con la partida sin guardar.
  Todo pasa por un `Speech` único; si Tolk falla, degrada a silencio.
- **`clean()` central antes de hablar**, en un solo sitio, nunca en el hook.
  (`Text::Clean`, llamado solo desde `Speech::Say`.)
- **Leer el texto ya renderizado** (el `Caption` del widget MyGUI), no reconstruirlo
  desde claves de localización. Ir a los datos del FCS solo cuando el dato no esté en
  pantalla.
- **Ningún string hablado se hardcodea en un hook**: va a `L10n`, inglés por defecto.
  Saltárselo costó una auditoría entera en F&H1. (`L10n::T` / `L10n::Format`; las
  traducciones son `lang\<código>.lang` junto al DLL.)
- **Hookear el punto de embudo**, no pantalla a pantalla. Candidatos aquí: la creación
  de ventanas MyGUI y el sistema de mensajes/eventos del juego.
- **Toda constante afinable va a config** (rangos, cadencias, volúmenes, teclas).
  (`Config`, sobre `WalkingThroughTheBlack.cfg`. Es del jugador: no se pisa al
  reinstalar.)

Y las dos específicas de este stack, que dicen los propios autores del SDK:

- **Usar `KenshiLib::AddHook`**, nunca MinHook ni Detours de terceros: el sistema de
  KenshiLib está diseñado para que varios plugins hookeen la misma función sin pisarse.
- **No tocar MyGUI desde hilos que no sean el de UI.** La mayoría de sus funciones no
  son thread-safe y el resultado son cuelgues intermitentes. El patrón correcto lo
  enseña el ejemplo *Kill Button*: hookear el constructor de `TitleScreen` y crear la
  UI **sincrónicamente** en el hilo de UI del juego.
- **Tolk, al revés: se carga y se llama siempre desde el mismo hilo, el de la voz.**
  `Tolk_Load` puede crear una voz SAPI por COM, y un objeto COM creado en un hilo y
  usado desde otro falla en el peor momento posible. Un hook nunca llama a Tolk: llama
  a `Speech::Say`, que encola.

Y estas, que salieron de la Fase 1 de este proyecto y cada una costó una sesión:

- **Kenshi lee el teclado dos veces, y el mod solo habla por una.** MyGUI lo recibe por
  `injectKeyPress`; el juego lo recibe aparte, de OIS, por su `InputHandler`. Escape se
  atiende por el segundo camino, así que atar «volver» a Escape disparaba las dos cosas:
  el mod cerraba la ventana de opciones avanzadas y Kenshi cerraba toda la pantalla de
  nueva partida detrás. Por eso volver es **retroceso**, no Escape. Antes de atar una
  tecla, preguntarse si el juego ya la usa por su cuenta.
- **La estructura de una pantalla se mide de la geometría, nunca del contenido.**
  Contar elementos para decidir qué panel merece ser sección parecía equivalente y no
  lo era: Kenshi reconstruye las estadísticas de raza y los deslizadores de aspecto
  para cada raza, así que un panel tenía nueve cosas con un Greenlander y seis con un
  Skeleton, cruzaba el umbral en un sentido y no en el otro, y las secciones se movían
  bajo un jugador que acababa de aprendérselas. **La geometría del layout no se mueve.**
- **El mod escribe en el log lo que ve, no solo lo que hace.** Al llegar a una pantalla
  vuelca la lista entera: tipo de widget, nombre del layout, rol, etiqueta, valor y
  sección. Lo que un jugador ciego puede contar es lo que **oye**; lo que nadie puede
  contar es el árbol de widgets de detrás, y ahí ha vivido cada uno de estos fallos.
- **Ningún puntero a widget se guarda sin red.** El cursor se registra en el
  `IUnlinkWidget` de MyGUI y suelta lo prestado en cuanto un widget muere; la lista de
  pantallas es un `std::list` porque registrar ocurre desde constructores del juego que
  corren en mitad de nuestras propias llamadas —pulsar BEGIN construye el editor de
  personaje mientras el código que lo pulsó sigue en la pila.

Y una de siempre:

- **La carpeta del juego no se toca a mano NUNCA.** El único camino hacia
  `C:\Program Files (x86)\Steam\steamapps\common\Kenshi` son `dev_install.bat` /
  `dev_uninstall.bat` en desarrollo e `install.bat` / `uninstall.bat` en release. Aquí
  no hay copia local del juego (11,47 GB, y no hace falta: el mod cabe entero en
  `mods\`), así que se trabaja contra la copia de Steam — con más razón para que solo
  la toquen scripts auditables y reversibles.

## Disciplina de verificación

**Nada está hecho hasta oírlo con NVDA en el juego.** Compilar sin errores no es
verificar; el usuario es jugador ciego real y es quien valida. Al terminar un ítem,
pedir confirmación auditiva explícita antes de darlo por bueno o hacer commit.

## Commits

- Mensajes **en inglés**, cuerpo explicando el porqué.
- **Sin co-autoría**: no añadir `Co-Authored-By`, ni "Generated with Codex", ni
  ningún trailer. El único autor es `alfred <24488209+aefren@users.noreply.github.com>`.
