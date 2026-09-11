# Inventario hablado y ventana visual

11 sep 2026. Funcionamiento confirmado por el jugador; commit autorizado.
Las verificaciones pendientes de las secciones siguientes son notas históricas;
la confirmación y sus límites figuran al final.

La captura del jugador mostraba el mundo pausado sin inventario. `Pack::Open`
leía los objetos y abría la lista hablada, pero no abría ninguna ventana nativa.

Ahora I solicita `ForgottenGUI::showInventory` para el personaje de la lista,
con colocación automática. Antes de anunciar la apertura comprueba la ventana
en el registro nativo, su visibilidad, el inventario y el dueño mediante
`getCallbackObject`. Si falla, libera la sesión y anuncia inventario no disponible.
No crea una rejilla alternativa ni conserva punteros de ventanas entre fotogramas.

I o Retroceso desde la lista cierran también ese inventario mediante
`closeInventory`. Retroceso dentro de las acciones sigue volviendo a la lista.
Una ventana ya abierta se incorpora a la sesión y se cierra con ella. Las
ventanas de otros personajes no se cierran. El cierre visual o un cambio de
personaje terminan la lista en la siguiente actualización habilitada del HUD.
Perder el primer plano suspende esa comprobación. La reconstrucción del HUD
descarta la sesión sin acceder a ventanas antiguas: su destrucción corresponde
al juego. Se conserva `Modal` para pausa previa y espera de la tecla de cierre.

La navegación hablada conserva sus secciones, objetos, descripciones y acciones.
Este cambio sincroniza la apertura y el cierre; no añade resaltado visual del
objeto anunciado ni navegación de la rejilla por coordenadas.

## Verificación

25 comprobaciones temporales ejecutan los cuerpos reales de `Open`, `Close`,
`NativeWindow` y `Tick`, con la frontera del juego y de Modal simuladas.
Cubren apertura visible, ventana previa, idempotencia, apertura fallida o parcial,
dueño incorrecto, falta de GUI/personaje, sesión modal ocupada, fallo de lectura,
cierre visual, destrucción, cambio de selección, suspensión y excepción al cerrar.
Todas pasan. No verifican el renderizado, el teclado OIS ni NVDA dentro de Kenshi.

Release x64 v100, /W4 /WX compilada sin errores ni avisos. Instalada mediante
`tools/dev-install.ps1` con Kenshi cerrado. DLL y español coinciden por SHA-256;
16 archivos protegidos de configuración/favoritos y los tres externos incluidos
en ese total conservan sus hashes. Sin commit; pendiente de confirmación del jugador.

Prueba pendiente: abrir con I y comprobar ventana y voz; navegar y usar D;
cerrar con I y Retroceso; repetir desde pausa manual y desde el mundo en marcha.
Comprobar también el cierre visual y el retorno desde el menú de acciones.

## Peso del panel y peso hablado (11 sep 2026)

La captura posterior confirma que la ventana ya se ve. Muestra `Total Weight:
20/16` y `-Lightweight`. El log de 11:00:08 registra la ventana visible, pero
la voz decía `alffredin, carrying 20.0`: faltaban capacidad y clasificación,
y el total tenía un decimal que no aparece en pantalla.

El resumen de I deja de sumar pesos de secciones. Al leer la guía consulta el
panel de esa misma ventana y actualiza sus textos mediante `Character::getGUIData`,
el productor nativo. Lee los captions de las dos filas de peso, con su formato,
capacidad y clasificación en el idioma de Kenshi. Se actualiza también al regresar
a la guía tras mover, equipar o soltar. Un panel incompleto anuncia información
de peso no disponible; no sustituye el dato por una suma ni conserva el anterior.
Los pesos individuales de objetos y sus descripciones con D no se modifican.

Inspección local del ejecutable Steam 1.0.65, usando los exports de KenshiLib y
la tabla `Steam_1.0.65.br`: `Character::getGUIData` en RVA 0x5D37D0 comprueba la
categoría 15 y genera primero `Total Weight:` con el par nativo, después la
clasificación con etiqueta en blanco, y a continuación los datos de disfraz.
El constructor de `InventoryGUI`, RVA 0x715E70, guarda `layoutMgr` en 0x30,
coincidente con el SDK. Se usa `InventoryLayout::getDatapanel()` para evitar
leer los miembros desplazados de la clase derivada de BaseLayout.

17 comprobaciones temporales de la función real con frontera de juego/panel
simulada pasan: caso de la captura, actualización, traducción/formato numérico,
cero, categoría incorrecta, filas incompletas, excepciones y objetos ausentes.
Pendiente repetir I y comparar voz y panel dentro del juego; no valida NVDA.

Corrección de peso compilada Release x64 v100 /W4 /WX sin errores ni avisos e
instalada mediante dev-install con el juego cerrado. DLL/español coinciden por
SHA-256 y los 16 archivos protegidos conservan sus hashes. Sin commit.

### Corrección del orden de lectura (11 sep 2026)

La prueba real de 11:13–11:14 falla: `native weight summary` contiene
`-Lightweight. -`, sin `Total Weight: 20/16`, que sigue visible en la captura.
Tolk acepta los anuncios, pero su contenido es incompleto. Las 17 comprobaciones
anteriores simulaban el orden visual como orden de enumeración y no cubrían esto.

`getLineByNum` enumera el mapa de claves del panel; las etiquetas en blanco
preceden a Total Weight. El orden de llamadas del productor nativo no demuestra
el orden de este acceso. Ahora se copian las filas visibles, se ordenan por la
coordenada vertical del valor y se leen las dos superiores. Se limpian los
espacios de las etiquetas vacías. Guardas de forma exigen el par con barra y la
clasificación en la fila siguiente, con posiciones distintas; si faltan no se
leen Disguise ni sus guiones como si fueran pesos. El log vuelca posición y
captions para poder cotejarlos con la pantalla. No se guardan widgets.

1.461 comprobaciones temporales ejecutan las funciones reales anterior y actual
con panel/ventana simulados: la anterior reproduce la omisión, la actual conserva
20/16 y la clasificación en las 720 permutaciones de seis filas, en dos idiomas.
Incluye ocultación, filas ausentes, posiciones ambiguas, actualización, formatos,
cero, excepciones y objetos ausentes. Pendiente nueva prueba en Kenshi con NVDA.

Compilación final Release x64 v100 /W4 /WX sin errores ni avisos. Instalada por
dev-install con Kenshi cerrado; DLL/español comprobados por SHA-256 y 16 archivos
protegidos conservados. Sin commit; la nueva lectura aún necesita prueba en juego.

## Confirmación del jugador y revisión final

El jugador confirma el funcionamiento y autoriza el commit de todos los cambios
pendientes. Sesión 11 sep, 11:21:49–11:23:31: NVDA disponible, inventario visible
a 11:22:10.834. El panel registra `Total Weight: 20/16` en y=104 y
`-Lightweight` en y=122, seguido de Disguise en y=141. El anuncio de 11:22:10.898
incluye exactamente ambos datos; la repetición de 11:22:18.520 también.
Tolk devuelve éxito. A 11:22:21 se detecta el cierre nativo, termina la lista,
se devuelven controles y se reanudan favoritos. No aparecen excepciones,
fallos de voz ni errores registrados en la sesión revisada.

Esta evidencia no comprueba por separado todos los cierres con I/Retroceso,
ambas pausas, cambios de peso, animales, bolsas ni idiomas. Guardar/cargar forma
parte del commit por autorización expresa, pero esta sesión no valida su flujo.
