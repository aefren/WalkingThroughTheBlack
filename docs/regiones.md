# Z: bioma y región. Mayús+Z: regiones adyacentes

## Intro viaja al asentamiento (27 de septiembre de 2026, funcionamiento confirmado)

Intro sobre una fila de Asentamientos revalida el `hand` copiado, vuelve a leer
la posición actual del lugar y obtiene la altura mediante
`UtilityT::getTerrainWithWaterHeight`, igual que el clic derecho del mapa nativo.
Después llama a `PlayerInterface::addOrderSelectedCharacters` con la misma orden
`MOVE_CUS_ORDERED` de un clic normal del mapa; Kenshi la distribuye entre todos
los personajes seleccionados, incluso para zonas descargadas. El menú se cierra,
restaura la pausa que encontró al abrirse y mantiene capturado Intro hasta que se
suelta.

La guía nombra la tecla de activación configurada. Sin fila o desde Regiones,
Intro conserva la lectura actual. Un asentamiento invalidado, un destino no
finito o la ausencia de personajes del jugador deja el menú abierto y anuncia
que el viaje no está disponible. El log separa solicitud y despacho, con el
`hand`, número de seleccionados y punto entregado; la función nativa no devuelve
un resultado de navegación.

El log 17:15–17:38 registra tres solicitudes y tres despachos: Base Rebelde,
El Meollob y Aldea Enjambre. Los tres cierran el menú, restauran el teclado,
entregan a Majjno una Orden de movimiento y obtienen aceptación de Tolk. Base
Rebelde reaparece a 22 m y El Meollob a 31 m; las posiciones de cámara y los
objetivos intermedios acreditan el recorrido. No hay excepciones, rechazos ni
fallos de audio asociados. El jugador confirma que funciona a la perfección y
autoriza el commit. La sesión usa un personaje seleccionado; no prueba por
separado una selección múltiple, un destino invalidado ni la ausencia de selección.

Pasan dieciséis comprobaciones del manejador con teclas predeterminadas y otras
dieciséis con configuración personalizada, incluidas apertura de tooltip,
retorno, secciones, carga e Intro con cierre. Pasan también las ocho del lector
de tooltip con MyGUI simulado. Release x64 v100 `/W4 /WX` compila y enlaza sin
errores ni avisos. La DLL compilada e instalada coincide por SHA-256:
`F631CBD01DBE311EF0768BAB15461947F1E6706926D2F32BB2D868E68DF47854`.
El español instalado coincide con la fuente.

## Asentamientos y tooltips confirmados (27 de septiembre de 2026)

El jugador confirma el funcionamiento tras la corrección del cierre. El log
14:22–14:26 enumera diez asentamientos, anuncia posiciones de reloj entre la 1 y
las 9 y reproduce `item1` con paneo, pitch y volumen coincidentes con DirectSound.
D abre sin caída los tooltips nativos de Aldea Enjambre, Base Rebelde, El Meollob,
Pila y Squin, con 9 a 16 filas; se recorren facción, relación, población,
residentes y escuadrones, y Retroceso restaura la misma fila con su audio. Tolk
acepta todos los anuncios. El cierre devuelve el teclado al HUD y no se registran
excepciones, rechazos ni fallos de audio.

Pasan ocho comprobaciones del lector con la frontera MyGUI simulada y treinta del
manejador y posición. Release x64 v100 `/W4 /WX` sin errores ni avisos, instalada
por dev-install. DLL y español instalados coinciden; el CFG conserva su hash.
DLL SHA-256
`C43341F00A9D9329766FBB1BDACFA9AA4FA17EEDDC1403373697DD9A5DD7FADD`.
La sesión no descubre un asentamiento nuevo, por lo que no valida específicamente
el anuncio automático de descubrimiento.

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


## Corrección tras el log de 13:49–13:50 (27 sep 2026)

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
## Asentamientos descubiertos (27 de septiembre de 2026)

Mayús+Z es ahora un menú de dos secciones. Abre en **Regiones** y Re Pág/Av Pág
alternan circularmente con **Asentamientos**. Cada sección conserva su fila al
cambiar. Arriba, abajo, Inicio y Fin mantienen el recorrido habitual; Intro sobre
una fila de asentamiento inicia el viaje y, en los demás casos, repite la lectura;
Retroceso y Mayús+Z cierran.

Asentamientos copia los lugares que el mapa nativo ya considera descubiertos y
excluye `TOWN_NULL`, nidos y marcadores de nido. Usa `getKnownName`, por lo que
un lugar descubierto pero todavía no explorado conserva el nombre desconocido
que muestra Kenshi. Las filas se ordenan por distancia al centro de la cámara al
abrir el menú. Dicen nombre, dirección relativa, posición de reloj y distancia.
`item1` sale de las coordenadas del asentamiento, con el mismo origen y rumbo de
cámara y las escalas regionales de pitch y atenuación.

D sobre una fila abre el tooltip completo como lista. No se reconstruyen sus
datos: un widget temporal recibe el `hand` vigente mediante `ToolTip::setup` y
dispara el productor nativo; se copian los textos de `ToolTip::lines` y se oculta
y destruye el widget antes de devolver el control. Así entran el nombre, facción,
relación, las filas de población, facciones residentes y pelotones ocupantes,
incluidos valores especiales como `???` y `Dead`. Retroceso vuelve a la misma
fila de asentamiento. La relación y la población se consultan al pulsar D, no al
abrir Mayús+Z.

La lista conserva texto, coordenadas y el `hand` serializado. D reconstruye y
revalida ese `hand`; no se conserva ningún `TownBase*`, `ToolTipLine*` ni widget.
Las cargas invalidan el menú mediante la generación regional ya existente.

Release x64 v100, v100 `/W4 /WX`: cero advertencias y cero errores. Las trece
claves de localización usadas por `RegionMenu` están presentes en el catálogo
inglés y en `es.lang`. DLL SHA-256
`43A2CED9A20C4AE5272F671D85A6275EFB186FBEA39D3C2DF50B2896100C5C1F`.
No se instaló. Pendiente comprobar en Kenshi con NVDA el inventario real de
asentamientos, el audio, el cambio de sección y todas las filas que produzca un
tooltip; la compilación no ejecuta el productor nativo.

## Estado (26 de septiembre de 2026)

Mayús+Z anuncia ahora la distancia aproximada en metros hasta la frontera más
cercana de cada región y reproduce `item1` desde ese mismo punto. El paneo usa
el giro actual de cámara; pitch y volumen usan escalas regionales configurables
de 5.000 y 1.000 metros para no saturarse con distancias de mapa. Pasan 72
comprobaciones regionales por idioma, dos de versión no compatible, nueve de
configuración personalizada y 48 de audio real regenerado. Release x64 v100
`/W4 /WX` sin errores ni avisos e instalada mediante dev-install. DLL, español
e item1 instalados coinciden con sus fuentes; DLL SHA-256
`35301C65134E21FE8E3F8E2809615667DF68BD51DCB8BC52BFB49A54AB7DC6BB`.

El log 04:44–04:47 recorre las cinco fronteras de Vano. Anuncia Posos a 674 m,
Llanuras Araña a 4.698 m, Desierto Stenn a 1.158 m, Golfo de Okran a 831 m y
Zona Fronteriza a 369 m; una segunda posición reduce Posos a 344 m. Los controles
calculados cubren paneo de -0,843 a 0,973, pitch de 0,628 a 1,122 y volumen de
0,530 a 0,963. Tolk acepta todos los anuncios y no hay fallos de audio. El
jugador confirma que funciona bien y autoriza commit y push. Esta confirmación
no cubre otra región ni el caso de estar exactamente sobre una frontera.

Estado anterior, 15 de septiembre de 2026:

Implementada, compilada e instalada. El jugador confirma el norte de cámara
con captura y autoriza el commit el 15 de septiembre de 2026.
La captura aportada sitúa el marcador en Venge. En el log de las 15:42:36,
15:42:37 y 15:43:04, Z obtenía `The Rift` y lo anunciaba como región.
El clima regional registraba `venge beams`. El error era confundir dos fuentes:
el bioma de terreno de `ZoneManager::getBiome` y el área regional geográfica.

## Lectura y controles

### Corrección del norte (15 sep, prueba de las 16:57)

Z registra The Rift SANDS y Ganza (nombre de Venge en el gamedata.po español).
El log registra el giro de cámara de 172 a 0 grados brutos. La captura posterior
muestra la flecha azul apuntando hacia abajo del mapa; la anterior apuntaba
hacia arriba cuando la voz decía sur. La referencia compartida estaba girada
180 grados: en el mapa nativo, -Z es norte y +X es este.

El valor predeterminado de `sonar_north_offset_degrees` pasa de 0 a 180. Cámara
y regiones ya utilizan el mismo ajuste, incluido el encaje de los giros en
puntos cardinales. Las direcciones relativas, el estéreo y el movimiento del
cursor conservan sus cálculos. Los valores explícitos del CFG se respetan;
el CFG instalado de esta prueba no tiene un valor explícito.

La frontera temporal anterior compartía la suposición errónea de +Z norte.
Ahora se contrasta también con las coordenadas registradas de Desierto Gris,
Laguna de Pisos y Costa Brechaguacero y la orientación observada de cámara.
La versión anterior falla el primer caso nuevo; la corrección pasa 66
comprobaciones por idioma, más 2 de versión no compatible y 8 de teclas/calibración
personalizadas. Son comprobaciones con frontera simulada, pendientes de NVDA
tras instalar la corrección.

Corrección compilada con MSBuild actual, Release x64 v100 /W4 /WX: cero
avisos y errores (`build/regions-north-current-release.log`). El intento
anterior con MSBuild de .NET 4 falló al resolver rc.exe y no se instaló.
Instalada mediante `tools/dev-install.ps1`; DLL y español coinciden por
SHA-256 y 93 archivos protegidos actuales conservan su contenido, verificadas
partidas y preferencias con `build/regions-check/verify-north-install.ps1`.
DLL corregida: `A0882DC6BDFAE0A593149FD3B8101B9EF7190BF5820DF8A73B59EE6D74C47E97`.
Confirmación posterior: el jugador indica que mira al norte y la captura muestra la flecha azul hacia arriba del mapa. Autoriza el commit. Esta confirmación valida el norte de cámara; no documenta por separado todos los vecinos, giros ni cargas.

### Uso

- **Z:** asentamiento, cuando lo hay, seguido de `Biome {nombre}. Region {nombre}`.
  En español, `Bioma The Rift. Región Venge`. Un campo ausente se anuncia como
  no disponible, sin sustituirlo por el otro.
- **Mayús+Z:** abre una lista hablada de regiones que comparten una frontera
  con la región del cursor. Cada fila dice la región, el rumbo y la distancia
  aproximada en metros hasta el punto más cercano de la frontera compartida.
  Un pulso `item1` acompaña la fila, con paneo según el giro actual de cámara y
  pitch y volumen según esa distancia. Las escalas regionales independientes
  se configuran con `region_pitch_distance_metres` y `region_fade_metres`.
- **Arriba/abajo:** recorren cabecera y filas; los extremos se conectan.
  **Inicio/Fin:** cabecera/última fila. **Intro/repetir:** releen la fila.
  **Retroceso o Mayús+Z:** cierran y restauran la pausa anterior.
- Las teclas son configurables: `key_location_report` y `key_adjacent_regions`.
  Alt+Z conserva la lectura de cámara. Menús y edición tienen prioridad.
  Las teclas base de ambas consultas se reservan en el mapa GLOBAL nativo,
  también con CFG anteriores o asignaciones personalizadas.
- Ambas consultas se refieren al **cursor del explorador**. Se inicializa en
  el seleccionado y se mueve con las flechas. Cambiar de personaje o caminar
  no lo recentra. **Alt+Inicio** vuelve al personaje seleccionado.
- Las lecturas automáticas del explorador distinguen cambios de identidad
  de bioma y región. Alt+A comparte los mismos nombres y etiquetas, desde su
  posición propia: el personaje seleccionado.

La dirección de una fila apunta **desde el cursor al punto más cercano de la
frontera compartida**. Reutiliza `Bearings::Compass` y su calibración de norte;
es independiente del giro de cámara. En el propio límite apunta hacia el lado
vecino. Si hay dos puntos igualmente próximos, se conserva el primero en el
orden estable de sectores. No es una ruta de desplazamiento ni indica acceso.

## Contrato nativo contrastado

Se revisó en solo lectura el ejecutable instalado
`RE_Kenshi/Kenshi_x64.exe`, Steam 1.0.65, sello PE `0x65d604d7`,
`SizeOfImage=0x232c000`. Se usó dumpbin de MSVC 14.50; el dumpbin antiguo
no pudo desensamblar por falta de `msdis170.dll` y no se tomó como evidencia.

| Evidencia | Dato usado |
| --- | --- |
| `ZoneMap::getAreaSector`, RVA `0x8f3e00` | Array regional de 64 por 64; índice `x*64+z`; sector de `0xb8` bytes; array en AreasList `+0x88`. |
| Búsqueda por posición, RVA `0x8f47e0` | Coordenada sectorial `(posición+147465)/4608`, en coma flotante. Constantes contrastadas en `0x172f4f4` y `0x172ef9c`. El lector rechaza puntos fuera del mapa en vez de aplicar el clamp del juego. |
| Búsqueda del grupo, RVA `0x8f48a0` | Sector `+0x28` apunta a `AreaBiomeGroup`. |
| Consulta meteorológica, RVA `0x9e93c0` | Grupo `+0x10` apunta a los datos de la región. Esta función no se ejecuta desde el lector. |
| `MainBarGUI::update`, RVA `0x728220`, especialmente `0x728a89` y `0x728c6b` | La cabecera nativa usa el nombre de esos datos, no el bioma de terreno. Nombre en `GameData+0x28`; identidad en `+0x58`. |
| Rama de `MainBarGUI::update` y registro de `gamedata.base` | `NONE` / `18003-gamedata.base` representan el área sin asignar; se excluyen. |

Los nombres e identidades se copian con `ReadProcessMemory`, incluyendo el
descriptor nativo de cadena: buffer corto de 16 bytes, tamaño en `+0x10`,
capacidad en `+0x18`. Se verifica longitud, capacidad y terminador. El objeto
`std::string` v100 ocupa 40 bytes; se leen los 32 iniciales que contienen esos
campos, sin copiar ni destruir el objeto nativo. No se leen punteros nativos
después de la consulta ni se almacena una tabla estática de nombres geográficos.

## Vecindad y ciclo de vida

`RegionMap` copia el array activo del juego al abrir el menú. Agrupa por
identidad regional completa y compara los cuatro bordes de **todos** los
sectores de la región actual, incluidas partes separadas. Un contacto aislado
por esquina no constituye frontera. Nombres iguales con identidades diferentes
se conservan; grupos distintos que representan la misma identidad se unifican.

Se distingue un área nativa sin asignar de un dato ilegible o ausente. La
consulta informa de lista parcial si encuentra datos ilegibles o una celda
ausente junto a la región actual. Una región actual desconocida impide abrir
una lista que pudiera atribuirse a otro lugar.

`RegionMenu` conserva solo nombres, identidades, claves de rumbo, coordenadas de
frontera y distancias copiadas. Usa `Modal`
para pausa y teclado; el cierre guarda la tecla hasta que se suelta. Cierra
ante pérdida de foco, ventanas prioritarias, título, reconstrucción del HUD y
cargas. Contadores de carga anidada y generación invalidan también consultas
interrumpidas por callbacks nativos. El lector no carga terrenos, no consulta
clima y no modifica mapas ni partidas.

## Comprobaciones y límites

- Frontera temporal en `build/regions-check`: código real de `RegionMap`,
  `RegionMenu`, `RegionTopology`, `Keys`, `Config`, `Bearings`, `Ring` y textos.
  Se simulan los objetos del juego, la identidad PE del ejecutable y la
  frontera Modal/voz. La lectura de memoria de Windows es real, incluyendo
  punteros no legibles; las estructuras reproducen los campos medidos.
- 51 comprobaciones por idioma (inglés/español), más dos del rechazo de un
  ejecutable no compatible. Incluyen fronteras, esquinas, nombres repetidos,
  grupos con identidad común, cadenas cortas/largas, campos inválidos,
  datos parciales, límites, cargas anidadas, cierre y asignaciones Z/Mayús+Z/Alt+Z.
  Se ejecutan también las funciones reales de lectura de ubicación del
  explorador: formato de Z, repetición y cambios independientes de bioma/región.
  Seis comprobaciones adicionales verifican reasignaciones personalizadas;
  nueve claves bilingües y sus parámetros coinciden.
- Regresión de acción nativa: 163 comprobaciones por idioma pasan.

Compilación final Release x64 v100, `/W4 /WX`, sin errores ni avisos
(`build/regions-installed-release.log`, 5 min 22,89 s). Instalada mediante
`tools/dev-install.ps1`; se conserva el CFG del jugador y la activación previa.
DLL y español coinciden por SHA-256. Los 93 archivos protegidos, incluidas
partidas y preferencias, conservan sus hashes; comparación en
`build/regions-check/verify-install.ps1` y manifiesto de referencia local.

- DLL: `91D82462DAAB2ACFF7700360FCF6D8450A2FF305C66C4D8DD4BEFEAC897DDA71`.
- Español: `8C6D2299389E8AA5568468A7C1F138F6F2E8650E180D5CFAEAC084453FFA94AF`.

Estas comprobaciones no ejecutan el productor regional dentro de una partida,
ni verifican de oído cada vecino de Venge. Falta comprobar Z frente al mapa,
el menú y los rumbos; mover el cursor y recentrarlo; cerrar en pausa y en marcha;
cambiar de región, guardar/cargar y repetir con los ajustes del jugador.
La confirmación con NVDA es necesaria antes de darlo por validado o hacer commit.
