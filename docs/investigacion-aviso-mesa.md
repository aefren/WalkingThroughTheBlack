# Investigación del aviso de mesa ausente

20 sep 2026. Investigación del ejecutable Steam 1.0.65, MyGUI instalado,
código del lector y log de la partida. El jugador confirma que ya puede
depositar libros y pregunta por qué Investigación sigue diciendo que no tiene mesa.
Esta nota conserva el diagnóstico inicial y documenta después la corrección solicitada.

## Corrección aplicada el 20 sep 2026, pendiente NVDA

### Revisión posterior en partida, 20 sep 2026

El jugador comunica «Parece que ahora ya no hay bugs» y solicita revisar el log.
La DLL instalada coincide por SHA-256 con la corregida:
`D1A6577EE1960B7EE372FAAA51FB2333A38ECD3EDF978177C7C50BA2719EC949`.
La sesión registra el aviso con `own_visible=no`, `inherited_visible=yes` y
`spoken=no`; las guías conservan título y sección sin la frase de mesa ausente.
Muros Improvisados pasa de 0,5 % a las 02:46:55 a 3,5 % a las 02:47:14 y
54,8 % a las 02:48:19. Se observan aperturas y cierres posteriores.
No aparecen errores, excepciones ni devoluciones falsas de Tolk en el log revisado.
Evidencia preservada en `build/research-bench-investigation-20260920/verification.log`.
Esto corrobora la corrección en esta sesión; no verifica todos los escenarios
ni el aviso legítimo en una partida sin mesa. Sin commit solicitado.

`ResearchAccess::Guide` exige ahora visibilidad propia y heredada del aviso.
La misma comprobación protege la pestaña y las filas de planos del lector.
Al leer la guía se registra si existe el mensaje, su visibilidad propia/heredada
y si se incorpora a la voz. No se añaden claves de localización ni frases nuevas.

El ejecutable no tiene un mensaje de sustitución para este caso: oculta el aviso
y conserva título, secciones y cola. `refreshResearchRate` actualiza el título
con nivel/tasa cuando cambia la tasa; al cambiar pestaña Kenshi puede poner el
título «INVESTIGAR». Se conserva el caption que realmente exista. La cola sigue
leyendo el nombre, tiempo y progreso nativos de cada investigación.

El jugador aportó dos capturas posteriores al diagnóstico. La primera muestra
Muros Improvisados en cola, coste pagado y ningún aviso visible de mesa ausente.
El log confirma el alta a las 02:29:52.805, id `2910-gamedata.base`, cola 1.
La segunda muestra a Caitlin manejando una máquina, Ciencia 2, y la investigación
pagada. El log registra progreso 11,8 % a las 02:34:12.356 y 12,7 % a las
02:34:21.382. El jugador confirma que avanza. Esto valida alta y avance del flujo
anterior; no constituye confirmación auditiva de la corrección aún sin instalar.

La frontera de MyGUI simulada en `build/research-check` mezclaba antes visibilidad
propia y heredada. Se corrige para representar el contrato observado del binario.
220 comprobaciones del código real entre inglés y español pasan: aviso oculto con padres
visibles, aviso visible, padre oculto, cambios al repetir, título/nivel/tasa,
cola/progreso y regresiones de navegación/acciones/pausa/cierre. Restaurar solo
la condición anterior del aviso produce tres fallos por idioma. La frontera
simula Kenshi y voz; no ejecuta la partida ni acredita NVDA.

Release x64 v100 /W4 /WX compilada y enlazada sin avisos ni errores finales.
El primer paso de recursos falló al localizar `rc.exe`; se completaron recursos,
enlace y manifiesto con `RCToolPath` y `MtToolPath` del SDK 7.1, reutilizando
los objetos recién compilados. Logs: `build/research-visibility-release.log` y
`build/research-visibility-final.log`. DLL en `build/x64/Release`.
No se instala ni se hace commit; pendiente confirmación con NVDA de este aviso.

## Resultado

Hay un defecto concreto en `ResearchAccess::Guide`: lee `ResearchBenchMessage`
si `getInheritedVisible()` devuelve true, sin consultar `getVisible()`.
En el MyGUI instalado esos campos son distintos: el primero describe a los
antecesores y el segundo al propio widget. El mensaje oculto conserva su caption.

Kenshi muestra ese mensaje únicamente cuando `Research::getResearchDeskLevel()`
es cero. La primera apertura del log ya tiene el título nativo **nivel 1**,
pero el lector le añade el aviso de mesa ausente. La condición nativa, el título
y el fallo de visibilidad explican esa contradicción. El aviso hablado no
acredita que Kenshi haya rechazado la mesa.

No se ha capturado el valor del widget vivo en esta sesión. El diagnóstico se
basa en el flujo del ejecutable y el código que produjo el log; la futura
corrección debe registrar ambos estados y verificarse con NVDA.

## Evidencia de la partida

Copia conservada en `build/research-bench-investigation-20260920/evidence.log`.

- 02:16:06: primer depósito de Libro, resultado nativo 0 y recibo confirmado.
  El personaje conserva una unidad y la mesa recibe una.
- 02:16:09: segundo depósito, resultado 0 y recibo confirmado. Desaparece la
  fila del personaje y la unidad se fusiona con la pila de la mesa.
- 02:16:16: solicitud de la acción nativa Usar, tarea 87, sobre la misma mesa.
  Solicitarla no acredita que el personaje haya llegado y empezado a trabajar.
- 02:16:18: título nativo «INVESTIGACIÓN - NIVEL 1 (TASA ACTUAL: 0,00x)»;
  el lector añade «Actualmente no tienes un centro de investigaciones».
- 02:17:34: reapertura, de nuevo con el aviso. El título pasa a «INVESTIGAR»;
  el texto del título por sí solo no es un detector estable del nivel.
- 02:22:32: inventario de la misma mesa con Libro, cantidad 2.

No hay ninguna entrada `Research: action research.added` en esta copia del log.
No consta un intento de añadir una tecnología, ni un rechazo de sus requisitos.
Una tasa cero no equivale a falta de mesa y no prueba por sí sola su causa.

## Contrato nativo comprobado

Direcciones RVA resueltas con las exportaciones de KenshiLib y la tabla
`RE_Kenshi/RVAs/Steam_1.0.65.br`. Los comentarios RVA del SDK no son la tabla
de direcciones del ejecutable instalado. Los desensamblados se conservan junto
a la evidencia del log.

| Productor | Evidencia |
|---|---|
| `ManagementScreen::refreshResearchList`, RVA `0x499a30` | En `0x499e45–0x499e65` obtiene `researchBenchMessage`, compara el nivel con cero y llama a `setVisible(nivel == 0)`. |
| `Research::getResearchDeskLevel`, RVA `0x4a6a40` | Devuelve el mismo campo nativo usado para esa comparación. |
| `ManagementScreen::refreshResearchRate`, RVA `0x494060` | Genera el título con ese nivel y la tasa nativa. |
| `MyGUI::Widget::getVisible`, RVA `0x1bbfb0` | Lee el estado propio del widget. |
| `MyGUI::Widget::getInheritedVisible`, RVA `0x1bc0c0` | Lee otro campo, el estado heredado. |
| `MyGUI::Widget::_updateVisible`, RVA `0x1c29d0` | Calcula lo heredado desde el padre y combina estado propio y heredado al renderizar. |
| `ManagementScreen::addButtonPress`, RVA `0x496c30` | Comprueba cola, costes y requisitos antes de iniciar y refrescar la investigación. |
| `Research::canPayCosts`, RVA `0x831f80` | Consulta los materiales/cantidades exigidos por cada tecnología. |
| `Research::hasArtifact`, RVA `0x82d940` | Obtiene las mesas con `getAllResearchBenches` y cuenta el material en sus inventarios. |

El SDK se publica en [KenshiLib](https://github.com/KenshiReclaimer/KenshiLib),
que enlaza al repositorio actual de su autor. Para este diagnóstico prevalece
el binario local: el comentario del SDK sobre visibilidad heredada no describe
con precisión la separación de estados observada en esta versión de MyGUI.

## Solución propuesta

Corregir la lectura del aviso en `ResearchAccess.cpp`, exigiendo ambos estados:

```cpp
if (message != NULL && message->getVisible() && message->getInheritedVisible())
    text = Join(text, Widgets::Caption(message));
```

Registrar al abrir la pantalla los estados propio/heredado del aviso, su texto
y la cantidad de investigaciones en cola. No ocultar siempre el mensaje:
cuando falta realmente una mesa debe continuar siendo accesible. No deducir
el estado desde el título, el color de una tecnología o la presencia de libros.

Conservar el flujo existente para investigar: Intro sobre una tecnología llama
a `addButtonPress`, que verifica los costes/requisitos nativos. Se comprueba
después la presencia del identificador en la cola. No hay que crear otro
sistema de investigación, cambiar la partida ni conceder tecnologías.

## Recorrido para comprobarlo con los controles existentes

1. Abrir T. Elegir una categoría con arriba/abajo y pulsar Intro para entrar
   en sus planos.
2. Elegir una tecnología. D lee sus requisitos y coste; dos libros no garantizan
   que se puedan pagar todos los proyectos.
3. Pulsar Intro sobre el plano. Debe anunciar su incorporación; derecha permite
   consultar la cola. Si Kenshi rechaza la petición, conservar el motivo nativo.
4. Cerrar T con Retroceso, solicitar Usar sobre la mesa para el personaje que
   investigará y dejar avanzar el tiempo. Volver a T para comprobar progreso.

La corrección debe comprobar tanto una partida con mesa como una sin mesa,
y después un alta real en la cola y su progreso. Esta investigación no acredita
que se haya completado ninguno de esos últimos pasos en el juego.

## Integridad y alcance

Solo lectura de la instalación. Sin cambios de código, compilación, instalación
ni commit en esta investigación. Los cambios anteriores del repositorio se conservan.

SHA-256 de las fuentes locales:

- Ejecutable `RE_Kenshi/Kenshi_x64.exe`:
  `504B362CDE850D56AFB1CEA6F5B7B0EE014D9DD7B47E188599D91C804502CD3E`.
- `MyGUIEngine_x64.dll`:
  `FEA6F1F935703812485BD6606FF4D3CEEA172ECE131ED4C6DCBF7A7E25B083A8`.
- Copia del log:
  `9FE9C905FF40FB4A0F766EDB0DA575C0395A7145F1810907AED397FF200857F0`.
