# Otros / Misc: cobertura del sonar y el explorador

22 sep 2026. Funcionamiento confirmado por el jugador en Kenshi con NVDA.

## Motivo y alcance

La revisión del commit `521c4ca` encontró que el filtro genérico seguía ocultando
edificios físicos sin uso, interior o tienda, y todos los carteles. La lista
«Cerca» del explorador no usaba la clasificación completa del sonar y excluía
expresamente los yacimientos. Las escaleras dependían de trece modelos exactos.

El log instalado de 05:08–05:10 solo contiene la prueba del radar aliado. El
anterior, de 04:13–04:20, confirma muros, puerta defensiva y rampa, con hasta trece
estructuras de navegación. No conserva descartes de Inicio/Fin: no demuestra
cuántos objetos ausentes había alrededor del jugador.

## Comportamiento

- **Otros**, **Misc** en inglés, es la decimotercera categoría, después de Objetos
  recogibles. Aparece en Inicio/Fin, Alt+Mayús+E, el resumen de Alt+Fin y los ajustes de
  Alt+Mayús+L. Re/Av Pág y las acciones del objetivo conservan sus rutas.
- Recibe edificios físicos que no tienen otra categoría, incluidos carteles.
  Una asignación explícita permite reclasificarlos por ID FCS o nombre exacto.
  Los IDs tienen prioridad sobre los nombres; las reglas de categorías anteriores
  tienen prioridad si se repite la misma identidad en `sonar_misc`.
- Se conservan las exclusiones explícitas de marcadores invisibles, la validez
  de los objetos, las puertas abiertas sin colisión y las categorías funcionales.
  Las asignaciones explícitas anteriores también conservan su precedencia sobre
  el indicador físico. El ingreso automático en Otros exige un objeto físico.
- Otros devuelve hasta **500 elementos**, ordenados por distancia. Tiene su
  propio ajuste `sonar_misc_max_results`, de 1 a 500, predeterminado 500. Las demás
  listas conservan `sonar_max_results`, predeterminado 200. El radio sigue siendo
  `sonar_radius_metres`, predeterminado 100 metros.
- `sonar_misc` admite asignaciones explícitas y está vacío por defecto: la captura
  de objetos sin clasificación no necesita una lista previa. Para mover un objeto
  a otra categoría, añadir su ID al `sonar_*` de destino.
- `sonar_buildings_interactable_only` se sigue leyendo por compatibilidad, pero
  los objetos físicos sin clasificación van a Otros con cualquiera de sus valores.
- «Cerca» usa `BuildingCategory`, incluidos recursos, carteles, rampas y reglas
  personalizadas. Conserva sus filtros espaciales, piso, deduplicación y exclusión
  del objeto enfocado y del personaje observador.

## Límites y diagnóstico

Los barridos de edificios usan un conjunto común de candidatos, hasta diez veces
el mayor de los dos límites: 5.000 con la configuración predeterminada. La lista
se ordena y después se limita por categoría. Alcanzar el límite nativo, recortar
la lista o no poder completar la consulta de escaleras produce estado parcial.
Las cabeceras del sonar lo anuncian, también cuando el resultado es cero; Inicio/Fin
no presenta una consulta incompleta como una categoría vacía confirmada.

Al solicitar una categoría con Inicio/Fin o los atajos directos, el log registra
las decisiones de clasificación, nombres e IDs FCS, agrupados en una escritura.
Las selecciones individuales de Otros añaden `Sonar misc identity` con el ID,
para que los objetos que el jugador revise puedan reclasificarse sin depender
del idioma del juego. Los límites y el estado parcial también quedan registrados.
`log_screens` controla la auditoría de clasificación.

Esto no enumera arbitrariamente todas las mallas del escenario: Otros recoge
objetos que Kenshi devuelve como edificios. Una pieza integrada en otro edificio,
un terreno o una colisión sin objeto propio no recibe un objetivo ficticio. Los
puentes/pasarelas que sean edificios físicos sin otra categoría entran en Otros;
las piezas sin identidad independiente siguen necesitando su propia investigación.

## Revisión de muros interiores y carteles (22 sep 2026)

El log 06:04:04 registra 199 candidatos: 52 en Otros y 147 asignados a otras
categorías, sin recorte. Incluye seis Muro Interior con ID
`5431-new_furniture_otto.mod`. Ese ID se añade al valor predeterminado de
`sonar_navigation_structures`; no se depende del nombre ni se reclasifican
repisas por contener la palabra «muro». Las listas personalizadas conservan su
precedencia. La configuración instalada no define esta lista explícitamente.

Los carteles `3436-otto.mod` (sign3_bar), `3438-otto.mod`
(sign3_mechanical) y `3441-otto.mod` (sign3_sleep) tienen el campo FCS
`Description` vacío en `gamedata.base` (longitud de valor cero). Sus registros
en `Newwworld.mod` y `rebirth.mod` modifican indicadores/valores numéricos,
sin añadir descripción. No hay otro mod de contenido habilitado en `mods.cfg`.
No se inventa texto a partir del nombre o de la imagen del cartel. No se cambia
la lectura de D: el lector actual busca `description` en minúsculas; estos tres
registros tampoco aportan texto en el campo con mayúscula, por lo que añadir esa
variante no permitiría describirlos. Una descripción visual accesible sería
un trabajo distinto de leer una descripción nativa existente.

Dos comprobaciones adicionales por ejecución verifican el ID de muro interior
con nombres español e inglés: pasan 221 comprobaciones en total con frontera
simulada, incluidas persistencia y límites personalizados. Pendiente verificar
con NVDA que los muros aparecen en
Estructuras de navegación y desaparecen de Otros tras reiniciar Kenshi.

Release x64 v100 `/W4 /WX` compilada con cero errores y avisos e instalada
mediante `tools/dev-install.ps1`. DLL y traducción instalada verificadas;
280 archivos protegidos conservan sus hashes. DLL de esta revisión:
`FF30E7ED569FA4A9C84E5B2FDCC971CE7AD48B880A57C35FE6CAB0DA0160F8C4`.
La compilación intermedia queda sustituida por la verificación final descrita
abajo.

## Modelos de escaleras

Se añaden quince modelos exactos, hasta un total de veintiocho: familias moor,
dos piezas adicionales de Storm House 09, dos escaleras de Outpost y una de
Vast Factory Shed. Se comprobó que existen como archivos y que están referenciados
en `gamedata.base` o `Newwworld.mod` de la instalación. No se usan coincidencias
por fragmentos como `stairs`, ni se renombran puentes como escaleras.

Se conservan la lectura de piezas cargadas, sus volúmenes y su identidad. Detectar
la escalera sigue sin acreditar una entrada o una ruta transitable. Un interior
sin colección física disponible marca la consulta como incompleta. Los modelos y
sus posiciones todavía requieren contraste en partida; una configuración propia
de `stair_models` sigue sustituyendo los predeterminados.

## Verificación y prueba real

Frontera simulada en `build/misc-sonar-check`: compila los predicados, la consulta,
el ordenado/recorte y el colector de cercanos extraídos del código real. Comprueba
los rechazos antiguos, las reclasificaciones, los límites independientes, la
saturación nativa, el estado parcial, recursos en el explorador y las exclusiones.
El lector y escritor reales de SonarSettings comprueban Otros en ambos idiomas,
conservación de preferencias anteriores y persistencia en un proceso nuevo.
No simula que el motor real haya devuelto todos los objetos del escenario.

Pasan 79 comprobaciones por idioma, dos de persistencia por idioma, 58 con límites
personalizados y una de rechazo de un límite superior a 500: 221 en total. Pasan
también 48 comprobaciones de los atajos Alt+1–8 existentes y 171 regresiones de
acción predeterminada por idioma. La Release final x64 v100 `/W4 /WX` compila
sin errores ni avisos. Los veintiocho modelos tienen archivo y referencia local;
el valor documentado de `stair_models` coincide con el compilado.

Instalado mediante `tools/dev-install.ps1`; DLL y español coinciden por SHA-256.
Los 276 archivos protegidos de configuración, marcadores y partidas conservan
sus hashes. DLL instalada:
`96EFB8B1BD92B9F44DE807BA716B0BEF45F434F6E1D3ED7761E4292A1FF7907E`.
Traducción española:
`4B4336543CA2DDF50E3084A501F83E5435CF21CE4FCF7976A0DBBD47890EE7EF`.

El log 06:55:07 anuncia 46 objetos misceláneos, sin recorte ni consulta parcial.
Entre 06:55:09 y 06:55:17 Re/Av Pág recorre Tienda de Mercado, Alfombra,
Estantería, Tienda de Mercado Larga/Pequeña, `sign3_sleep`, Tanque Hervidor,
Repisa de Muro 1/2 y `sign3_bar`; cada fila conserva su ID FCS y solicita voz y
pulso espacial correctamente. La auditoría aparta seis Muro Interior hacia
Estructuras de navegación. La sesión posterior conserva accesos directos,
acciones y demás radares, sin excepciones ni fallos de Tolk/audio asociados.
El jugador confirma que todo funciona bien y autoriza el commit.

La prueba no fuerza un recorte de 500, una consulta parcial, configuraciones
personalizadas ni cada una de las veintiocho escaleras; esas fronteras conservan
la cobertura simulada descrita arriba.
