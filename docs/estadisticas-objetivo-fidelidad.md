# Mayús+V: correspondencia con el HUD de Kenshi

## Corrección del nombre del panel — 21 sep 2026, pendiente NVDA

La instalación anterior seguía omitiendo `[ESCLAVO]` y añadía «Some visible data
could not be read». El log de las 02:02:05 y 02:03:04 registra el aviso visible
pero inaccesible para el lector; las otras 24 filas, incluidas las nueve barras,
se leen. La nueva captura confirma `[ESCLAVO]` y las cifras del HUD.

La causa es una suposición incorrecta del lector: `BountyText` es el widget hijo,
pero el identificador del `DatapanelGUI` es `BountyPanel`. El constructor nativo
de MainBarGUI crea el panel con ese nombre en 0x14072D5B3–0x14072D5DE y lo
registra en su mapa en 0x14072D690–0x14072D6BD. Se consulta ahora
`getDatapanel("BountyPanel")`, conservando `BountyText` para buscar el widget.
Las guardas de identidad/visibilidad y el aviso de datos parciales se mantienen.
El log separa panel ausente, dueño actual/esperado y texto oculto/ausente.

La prueba anterior simulaba erróneamente `BountyText` como clave del mapa.
La frontera corregida devuelve nulo para esa clave y para cualquier identificador
desconocido. Pasa 137 comprobaciones por idioma; reintroducir el nombre equivocado
reproduce 16 fallos y la ausencia de la fila. Captura/log preservados como
`build/slave-banner/wrong-panel-name.*`. Pendiente volver a probar Mayús+V con
el mismo personaje y confirmar la fila Esclavo y su descripción con D.

Release x64 v100 `/W4 /WX` compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1`. Los 45 archivos protegidos conservan sus hashes.
DLL compilada e instalada SHA-256:
`63199B1EC5B51F38C2442D660EFD8CD26CF31D574CD5776C5854CB30F160161E`.
Sin commit; pendiente de confirmación auditiva de esta instalación.

## Aviso de esclavitud — 21 sep 2026, pendiente NVDA

La captura del Jefe de la Polvareda muestra `[ESCLAVO]` encima del nombre.
El log de las 01:48:16 recoge 24 filas de Mayús+V, desde Inconsciente(36) hasta
Pierna Derecha, sin ese aviso. El lector omitía `BountyText`, situado dentro
de `BountyPanel` en `Kenshi_MainPanel.layout` (líneas 321–324).

Mayús+V incorpora ahora las filas visibles de ese panel como primeras filas
después de la cabecera, antes de la salud y el estado. D lee su descripción
nativa. Se conserva el texto que Kenshi muestra, incluidas esclavitud, fuga,
exesclavitud y recompensa cuando aparezcan allí. No se deduce esclavitud del
nombre, la facción ni los grilletes. El productor nativo de la categoría 16
contiene esos estados; la rama «Slave» está documentada en el desensamblado
local, 0x1405D7A7B–0x1405D7B04. No se añaden hooks ni offsets.

Se mantienen las dos actualizaciones de espera tras la selección y la identidad
completa del dueño del panel. La visibilidad propia y heredada se comprueban
en el panel, el contenedor de texto y los widgets de cada fila. Un aviso oculto
se omite; si está visible pero falta su texto o pertenece a otro personaje,
se conserva el resto de estadísticas y se avisa de datos parciales. Edificios
y consultas propias S/V conservan su comportamiento.

`build/target-hud-check/run.ps1` pasa 136 comprobaciones por idioma con el lector
real y widgets/juego simulados: 109 anteriores y 27 nuevas. Incluye aviso de
esclavitud, fuga, exesclavitud, recompensa, D, ocultación, las cinco partes de
la identidad y cambio a un personaje libre. Retirar la nueva lectura reproduce
24 fallos en la misma frontera. Esto no acredita la actualización de los widgets
reales ni la lectura con NVDA. Captura y log conservados en `build/slave-banner/`.

Prueba pendiente: abrir Mayús+V sobre el Jefe de la Polvareda, bajar a la primera
fila y oír «Esclavo»; D debe leer el detalle nativo. Cambiar después a un personaje
libre y comprobar que el aviso anterior no se repite. Sin commit.

Release x64 v100 `/W4 /WX` compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1`, con Kenshi cerrado. Los 45 archivos protegidos,
incluida la traducción española, conservan sus hashes. DLL compilada e instalada
verificadas por SHA-256:
`71DBD2E4D3142435F540802AC4CBFFB869E556BDDF68C4B76E4773A10C06B7FB`.

## Corrección implementada — 16 sep 2026, pendiente NVDA

Mayús+V solicita la selección nativa y espera dos actualizaciones del HUD antes
de copiar su texto. La instantánea conserva nombre/facción de `NameText`,
`HealthText`, las filas visibles de estado, estadísticas y extensión, y las
barras emparejadas por identidad del layout. Desaparece el cálculo paralelo de
ataque, defensa, porcentaje de salud y sangre: las etiquetas, signos, redondeos
y modificadores proceden de Kenshi. Esto incluye artes marciales y ballestas
cuando el juego elige esas presentaciones.

`Panels::ReadHealthBars` comparte con H el emparejamiento de etiquetas y valores:
sangre, hambre y anatomía; edificios conservan su fila Estado, incluido cero.
Filtra marcadores de tendencia y conserva negativos. Los textos de descripción
se copian de los tooltips nativos sin ejecutar botones. La cabecera concentra
nombre y facción; ya no se añade una segunda fila artificial de facción al final.

La salida visible y su barra de progreso solo se leen si coinciden inventario y
objeto dueño de la ventana. El progreso se expresa como porcentaje de la barra
nativa, no como cantidad de cobre. La ventana antigua del recurso no se atribuye
a una choza. Si faltan barras o valores esperados, aparece un aviso de datos
parciales; un dueño de panel incorrecto cancela la lectura.

No se guardan punteros a widgets entre fotogramas. Se conservan identidad completa,
cargas anidadas, cierre por pérdida de foco, redirección a puerta, pausa y sesión
prestada desde Alt+A. Las consultas propias restauran su selección como antes.
V conserva su lector nativo existente; esta corrección cambia Mayús+V y comparte
con H únicamente el lector de barras.

### Comprobaciones

- `build/target-hud-check/run.ps1`: 109 comprobaciones por idioma (inglés y
  español), compilando el código real del lector con una frontera de juego
  simulada. Incluye las cifras de las capturas, objetivo distinto de acción
  corporal, hambre, artes marciales, ballestas, dueño de producción, progreso,
  negativos, datos parciales y ciclo de selección/navegación/cierre/carga.
- `build/health-hud-regression/run.ps1`: las 60 comprobaciones de H por idioma
  pasan con la función compartida real; valores separados de sus etiquetas,
  marcadores compuestos, ocultación y negativos.
- Las simulaciones no validan que cada productor del juego actualice sus widgets
  en la partida ni sustituyen la prueba auditiva. Pendiente repetir Mayús+V con
  animal, propio, neutral, camarero, cobre y choza; recorrer con flechas y D,
  comprobar después H y el retorno desde Alt+A. Sin commit hasta confirmación.

### Compilación e instalación

Release x64, toolset v100, `/W4 /WX`: compilación final terminada sin errores
ni avisos. Instalada mediante `tools/dev-install.ps1`, con Kenshi cerrado.
Nueve archivos de configuración protegidos conservan sus hashes. Se verificó
por SHA-256 que la DLL y la traducción española instaladas coinciden con las
compiladas/distribuidas:

- DLL: `B8A50CAD130A3DFCCAF533B0D53181C0CD8D950501A25DC76CF64A9054BA2A67`.
- Español: `C18AF2A9D0B795074E7E4B2B3C224ED43F8EDA7D69F70301EA95DB2EEE1EE84A`.

## Investigación previa

## Resultado de la investigación — 16 sep 2026

La corrección debe leer la instantánea del HUD del objetivo seleccionado: sus
etiquetas y valores renderizados, conservando los signos y modificadores. El
lector anterior reconstruía la información de personajes con una lista fija y
accesores que no siempre son los utilizados por el panel. En edificios, lee
algunos `DatapanelGUI`, pero omite la cabecera y las barras independientes.

La fase de investigación fue de solo lectura, anterior a la implementación descrita arriba. Se han contrastado
las capturas y el log del jugador con el código actual, los layouts instalados y
el ejecutable de RE_Kenshi. No se ha realizado una nueva prueba interactiva.

## Evidencia de las capturas

Los valores siguientes son referencias de esas capturas, no constantes para el
lector. Deben cambiar cuando el juego cambie el objetivo o sus datos.

| Objetivo y apertura del log | Diferencias relevantes |
|---|---|
| Canhueso, 01:31:01 | Pantalla: Lobos, ataque 15, sangre 179, hambre 300, edad Adulto, fuerza 12, destreza 17 (+2), resistencia 14, esquivar 3. Mayús+V: facción no disponible, ataque 16, sangre 180; omite hambre, edad y los últimos atributos. Las siete partes a 136 y la actividad Durmiendo en el suelo coinciden. |
| Nikki, 01:38:38 | Fue V, no Mayús+V. El lector `Sheet` registra los captions de Estado/Objetivo/Carga/Sigilo y Ataque/Defensa/Fuerza/Destreza/Resistencia/Esquivar correctamente, incluidos −2 (−3). No valida Mayús+V sobre un personaje propio ni su salud. |
| Mercenario Rudo, 01:39:42 | Pantalla: Ataque 35 (−8), Objetivo Relajándose. Mayús+V: Attack −21, modifier −24; Status Manejando una máquina. Defensa 28 (−8), sangre 109, siete partes a 125 y Gremio Mercenario coinciden. Omite hambre 299, fuerza 45, destreza 28, resistencia 45, esquivar 1 (−2). |
| Camarero, 01:43:16 | Pantalla: Artes marciales 8 (+8), Objetivo Tendero. Mayús+V: Attack 9, modifier +8; Status Quedarse en el nodo. Ninjas Comerciantes, sangre 93 y siete partes a 100 coinciden. Omite hambre 299, fuerza 24, destreza 17, resistencia 5, esquivar −2. |
| Recurso de Cobre, 01:43:35 | Las cuatro filas leídas coinciden: calidad 80, trabajadores 2/2, eficacia 80 %, máxima eficacia 80 %. Faltan Sinnombre, Trabajando y Estado 3. La ventana lateral muestra Salida, Cobre y una barra gráfica. |
| Choza Pequeña, 01:44:00 | Coinciden nombre, Público, c.1.500 y El Meollob. Faltan Forajidos de la Nación Sagrada, Normal y Estado 0. La ventana lateral de cobre continúa visible, pero pertenece al recurso anterior. |

La salud global 110 %, 101 % o 99 % añadida por Mayús+V no es el texto
«Normal» de la captura. No se debe corregir limitando ese porcentaje a 100:
es otro dato. Tampoco se deben interpretar Estado 3/0 como porcentaje de
producción, número de objetos o prueba de destrucción.

## Causas comprobadas en el código y en el ejecutable

### Estadísticas y nombres de parámetros

`TargetInfo::Build(Character*)` añade siempre ataque y defensa, convierte los
números con `Text::Decimal(value, 0)` y omite los otros atributos del HUD.
Las etiquetas de esas filas provienen de `target.*` en el idioma del mod.
La sesión está configurada con `language=en`, mientras Kenshi muestra español.
Eso explica también «Attack/Status/Health» frente a las etiquetas españolas.

El productor nativo `CharStats::getGUIDataForMainInfo`, RVA **0x891250**, usa
`getGUIStatsDisplayMode`, RVA **0x883200**, para elegir Ataque, Artes marciales
o Ballestas. Consulta el arma actual y las armas del inventario, con condiciones
de combate y disparo. No equivale a `CharStats::hasWeapon()`.

La rama de ataque del HUD llama a `getMeleeAttack_melee()`; la de artes
marciales usa `getMeleeAttack_unarmed(true)` y `skillBonusUnarmed_forGUI(true)`.
Mayús+V usa el getter general `getMeleeAttack()` y elige la bonificación con
`hasWeapon()`. El getter general decide a partir de `currentWeaponType`;
no reproduce la elección de presentación del HUD. Esto demuestra por qué
no es seguro tratarlo como la fuente del número visible del mercenario.
Los campos crudos de ese mercenario no se guardaron en el log: no se afirma
haber reproducido de nuevo su rama exacta en una partida viva.

El productor convierte los valores de combate con `cvttss2si` (truncamiento
hacia cero), por ejemplo RVA 0x89172a y 0x892544. El mod los redondea al
formatearlos. En sangre el juego usa **floorf(blood + 0.1f)** antes de escribir
el caption (0x889b99–0x889bc6; `floorf` resuelto mediante la importación en
0xed5efc). Por tanto, sustituir todos los redondeos por un cast tampoco copia
fielmente todas las filas. Leer los captions conserva el formato correcto.

### Estado, objetivo y resumen médico

`SonarCategories::CharacterState` consulta estados críticos y después la acción
del cuerpo (`CharBody::getCurrentAction()->getDescription()`). La fila
«Objetivo» del HUD se construye con
`AITaskSytem::getCurrentGoalString()` en RVA **0x5d8e30**, dentro de
`Character::getGUIData`. Son niveles diferentes de la actividad del personaje.

Mayús+V debe leer por separado las filas de `StateText`: Estado, Objetivo,
Carga y las adicionales que el juego muestre. «Tendero» y «Relajándose»
pertenecen al objetivo; no deben reemplazarse por la animación/acción corporal.
No hace falta cambiar el contrato de los avisos automáticos para corregir esta lista.

El texto general de salud/funcionamiento está en **HealthText**, dentro de
`MedicalPanel/StatusPanel`. El productor médico escribe «Normal»; los
productores de edificios escriben «Normal», «Trabajando» u otros estados.
El setter común inspeccionado está en RVA **0x720e30**. El porcentaje de
`getOverallHealthRating()` que añade el mod no sustituye ese caption.

### Nombre y facción

El constructor de `MainBarGUI`, RVA **0x72c880**, crea `NameText` y le asigna
la categoría **5**. La fila contiene el nombre y la facción renderizados.
`Character::getGUIData`, en **0x5d8494–0x5d8500**, rellena esa pareja.
`Building::getGUIName`, RVA **0x2fde60**, hace lo propio para edificios,
teniendo en cuenta su pueblo.

`TargetInfo` no lee `NameText`: para personajes llama a `CharacterFaction`,
que excluye facciones marcadas con `isNotARealFaction()`; para edificios
solo añade el nombre. El productor de la cabecera no aplica ese filtro del mod.
Debe prevalecer la facción de la cabecera, también cuando sea «Lobos» o
«Sinnombre». La investigación no capturó de nuevo el booleano interno de Lobos.

### Sangre, hambre, anatomía y condición de edificios

En `Kenshi_MainPanel.layout`, las etiquetas viven en `LifeBarNDatapanel` y
los valores en `LifeBarNValue`, dentro de otro contenedor superpuesto.
No forman parejas de `DataPanelLine` del panel médico principal.

El constructor médico **0x725f40** localiza esos widgets y crea objetos
para cada barra. Las rutinas **0x726720** y **0x721c90** actualizan esas filas.
`MedicalSystem::getMedicalGUIData` (**0x889a20**) utiliza ese camino para
sangre, partes y hambre. `Building::getGUICondition` (**0x302340**) utiliza
el mismo sistema por la rutina **0x729460**, con la etiqueta «Condition»,
que la captura muestra traducida como «Estado».

Esto explica que el log de Mayús+V no registre Estado 3/0 aunque la imagen
lo muestre: enumerar las líneas del panel médico padre no recorre las barras.

H ya empareja estos widgets por identidad de layout y filtra los indicadores
`<`, `>`, `!` y las combinaciones de estos. Se puede extraer ese lector para
compartirlo, con dos condiciones:

- El lector compartido recibe el panel del objetivo validado. No llama a
  `SelectPlayer()`, pues eso devolvería el HUD al personaje propio.
- Recorre solo filas visibles. Los edificios no tienen nueve filas médicas
  completas: las ausentes no deben producir ocho avisos de datos parciales.

Debe conservar negativos, nombres de patas/brazos, hambre y el valor actual
renderizado. Los máximos, prótesis y detalles adicionales pueden proceder de
los tooltips nativos de la fila; no se deben perder al simplificar la lectura.
Se conserva el orden de salud ya solicitado: sangre, hambre, partes.

### Ventana de salida del cobre

Es una ventana independiente. El layout `Kenshi_GenericBuildingWindow.layout`
contiene `OutputTitleText`, `OutputText` y `OutputProgressBar` (rango inicial
100). Proporciona las etiquetas Salida/Cobre y una fuente de progreso gráfica.

`ForgottenGUI::showInventoryBuilding`, RVA **0x6e5ea0**, crea o recupera la
ventana por identidad del propietario. El código de Loot ya comprueba
`Inventory::getInventoryGUI()`, `InventoryGUI::getInventory()` y
`getCallbackObject()` para asociar una ventana a un dueño.

Si se incluye esta sección en Mayús+V, se debe leer únicamente la ventana
visible del recurso consultado, comprobar ambas identidades y consultar el
valor/rango actuales de su barra. La captura no aporta un porcentaje exacto
ni una cantidad de cobre; no se deducen del icono o de la anchura de la barra.
Al consultar la choza se excluye la ventana de cobre que quedó abierta.
Falta validar en el árbol vivo el objeto concreto que posee esa barra.

## Cambio propuesto para el lector

1. Conservar selección nativa, pausa, identidad completa, redirección a puerta,
   generación de apertura, cierres por carga/foco y préstamo de Alt+A.
2. Completar el refresco nativo y verificar el dueño antes de copiar textos.
   Si el HUD aún está actualizándose, posponer la lectura con la pausa
   conservada. Un puntero válido o un nombre coincidente no bastan.
3. Construir una instantánea común para personajes y edificios: `NameText`,
   `HealthText`, `StateText`, `StatsText` y barras `LifeBar`. Mantener cada
   panel separado y sus filas en orden geométrico, con etiqueta y valor unidos.
4. Usar `ExtendedStatsText` y descripciones nativas para información adicional,
   sin introducir filas ocultas como si fueran parte del panel visible.
5. Añadir salida/producción solo desde la ventana visible del mismo dueño.
6. Registrar en el log panel, identidad, etiqueta, valor y visibilidad para
   que las siguientes capturas puedan contrastarse fila por fila.

La lectura se adapta a los textos que el juego genere en cada momento. No
requiere reglas por nombre «Camarero», «Mercenario», «Cobre» o «Choza», ni
reescribir la traducción del jugador. Las cabeceras y avisos propios del mod
siguen en L10n; las etiquetas del juego conservan el idioma del juego.

## Verificación que debe acompañar a la corrección

- Casos de las capturas, con valores distintos en cada barra para descubrir
  cruces de filas. Datos calculados deliberadamente distintos de los captions
  para impedir que una simulación valide otra vez el lector equivocado.
- Personaje propio mediante **Mayús+V**, no solo V; animal; neutral armado;
  artes marciales; rama de ballestas; negativos y modificadores.
- Cabecera con facción excluida por el filtro antiguo; condición cero;
  hambre oculta; barra incompleta; cambio de humano a recurso a edificio.
- Salida de cobre visible mientras se consulta la choza: no mezclar dueños.
- Apertura/cierre, selección múltiple, retorno a Alt+A, carga y pérdida de foco.

Las comprobaciones existentes con frontera simulada no demuestran fidelidad
visual: el ensayo de selección de edificios rellena solo el panel de estadísticas,
deja vacío el médico y no representa las barras ni la cabecera de facción.
Los getters de personajes también están simulados. La prueba futura debe
representar el reparto real entre cabecera, paneles y barras independientes.
Compilación y simulación no sustituyen la confirmación del jugador con NVDA.

## Material reproducible

Evidencia local temporal en `build/target-hud-investigation/`: `session.log`,
`native.py` (consulta PE, símbolos de KenshiLib, tabla RVA e importaciones) y
los desensamblados anotados de `native/`. Las consultas solo leen archivos del
juego; no inyectan código ni ejecutan funciones de la partida.

SHA-256 de los archivos contrastados:

- `RE_Kenshi/kenshi_x64.exe`: `504B362CDE850D56AFB1CEA6F5B7B0EE014D9DD7B47E188599D91C804502CD3E`.
- `RE_Kenshi/RVAs/Steam_1.0.65.br`: `573C395997ED8D93DD837E27F89A440323089EDD1BA93F68291631B448F9CBD0`.
- `data/gui/layout/Kenshi_MainPanel.layout`: `91716C226C4011EA7A49F7A3A7D29916DD0BF6637993EBDFCF80DB2D6574666D`.

Las RVA documentadas son las resueltas para este ejecutable por la tabla de
RE_Kenshi; no son offsets que deba incorporar el lector. La futura corrección
debe usar la integración existente y los widgets del juego.

## Revisión de las capturas del 21 de septiembre, 02:12–02:13

Las tres capturas se compararon con cada lectura registrada en
`WalkingThroughTheBlack.log`:

- Fedor: V obtuvo Estado defensivo, Objetivo sin objetivo, Carga 15 % y las seis
  estadísticas visibles. La primera sección hablada contenía Recompensa y los
  seis modificadores. Estado y Objetivo no se copiaban a ninguna sección aunque
  `ReadHudRows` los hubiese leído.
- shu-shu: V obtuvo Estado normal, Objetivo sin objetivo, Carga 34 % y las seis
  estadísticas. Los dos trabajos visibles tienen su ruta propia por Mayús+J; las
  barras Aceite, anatomía y Hambre corresponden a H. No son filas de V.
- Mesa de Investigación Pequeña: Mayús+V habló Normal, Pueblo, Desmantelar,
  Trabajadores 0/1, Eficacia 0 %, Máx. eficacia 85 % y Estado 3. La ventana que
  abrió la selección contenía además un Libro con cantidad 3; no apareció en la
  instantánea porque TargetInfo solo consultaba Salida y progreso de producción.

V conserva ahora Estado, Objetivo y Carga, en ese orden, antes de Ataque,
Defensa, Fuerza, Destreza, Resistencia y Esquivar. Se mantiene la posición por
geometría y una fila incompleta no puede desplazar Carga al lugar de otra.

Cuando la selección nativa abre un inventario de edificio, Mayús+V recorre sus
secciones habilitadas, elimina referencias duplicadas y añade nombre y cantidad
renderizable de cada pila. La lectura se admite solo con ventana visible y con
coincidencia simultánea de `InventoryGUI::getInventory()` y
`getCallbackObject()`; la prueba de una casa con la ventana de otra mesa abierta
no incorpora ni el libro ni la salida. Una pila sin nombre o con cantidad no
positiva genera el aviso de datos parciales en lugar de inventar contenido.

Los botones **Mostrar investigación** y **Organizar** son acciones, no datos de
la instantánea, y no se ejecutan desde Mayús+V. T abre la investigación accesible;
la gestión interactiva del inventario conserva su flujo específico.

La frontera de TargetInfo pasa 138 comprobaciones por idioma e incluye Libro x3,
propietario ajeno, salida y progreso. La frontera de secciones de V pasa 373
comprobaciones, incluidas todas las permutaciones de las cuatro filas de
`StateText`, captions vacíos, geometría ambigua y paneles ausentes. Release x64
v100 `/W4 /WX`: cero errores y cero avisos. Instalación mediante dev-install;
DLL compilada e instalada:
`748E5972BAB1D11544BB9E94E39D929E160B7A8465215EE810E318A6437EC8A0`.
El jugador confirma ambas lecturas con NVDA y que todo funciona bien; autoriza
el commit el 21 sep 2026. La confirmación no detalla cada caso por separado.
