# Desmontaje de edificios: investigación para accesibilidad

13 sep 2026. Investigación documental, revisión del ejecutable e implementación
del aviso de éxito para la orden de desmontaje de personajes, confirmado por el jugador.
Por decisión del jugador, el desmontaje instantáneo queda fuera del trabajo:
necesitará otro sistema de combinaciones de teclas para acciones de interfaz.

Se revisaron el historial reciente, el commit de construcción
`3645735787fa4d0651160589af70341dbd600f1a`,
`docs/construccion-accesibilidad.md`, el menú de acciones de Sonar, sus entradas
desde Explorer y Markers, las confirmaciones de Cursor/Hooks y las cabeceras
locales de KenshiLib. La construcción de Torch Post consta como confirmada por
el jugador; eso no confirma ninguna de las dos operaciones de desmontaje.

## Diferencia para el jugador

| Aspecto | Orden de desmontaje al personaje | Desmontaje instantáneo de la interfaz |
|---|---|---|
| Entrada nativa | Menú contextual al mantener clic derecho sobre el objetivo | Seleccionar la estructura y pulsar Dismantle en el panel inferior izquierdo |
| Ejecutor | Personajes que reciben la orden | Acción de gestión sobre el edificio seleccionado |
| Desplazamiento | El personaje necesita alcanzar el objetivo para trabajar | No requiere enviar un trabajador hasta el edificio |
| Desarrollo | Reduce progresivamente la condición; termina eliminando la construcción | Retira la construcción mediante la acción de UI y su confirmación |
| Interrupción | Puede detenerse antes de acabar, si queda condición | Se puede cancelar la confirmación; después de aceptar no hay fase de trabajo que detener |
| Uso en el mod | Orden contextual existente y nuevo aviso de éxito pendiente de NVDA | Fuera de este cambio por decisión del jugador |

La [guía de entrenamiento de la wiki, apartado Engineer](https://kenshi.fandom.com/wiki/Guide_to_Training_Statistics#Engineer)
distingue explícitamente la opción contextual del botón del panel. Documenta
experiencia de Engineer al desmontar mediante trabajo y la posibilidad de
interrumpir y reparar. También advierte que el primer avance puede bastar para
eliminar objetos con poca condición: gradual no significa que siempre dé tiempo
a cancelar. No conviene usar una antorcha para demostrar una interrupción parcial.

El [testimonio sobre el botón instantáneo](https://www.reddit.com/r/Kenshi/comments/1g9e2jc/)
describe la retirada inmediata, sin contacto de un personaje y con recuperación
de materiales. La [petición de un atajo para Dismantle en Steam](https://steamcommunity.com/app/233860/discussions/0/1649919326316167477/)
describe selección, botón y confirmación, precisamente para Torch Post y por
dificultades de acceso con el ratón. Son observaciones de jugadores, no contratos
de API. La ausencia de trabajo en la vía instantánea permite esperar que no
entrene Engineer; no se ha medido su experiencia en nuestra versión instalada.

No hace falta abrir B para gestionar una construcción existente. El catálogo,
la cancelación de un plano provisional y el desmontaje de un edificio del mundo
deben conservar operaciones y mensajes distintos.

## Materiales y restricciones

Desmontar instantáneamente no debe anunciarse como borrar sin devolución.
Lo-Fi documentó el aumento del material recuperado y su ajuste global de FCS en
las [notas que incluyen 0.96.26 y 0.96.27](https://lofigames.com/update-0-96-27/).
La [wiki de ajustes globales](https://kenshi.fandom.com/wiki/Global_Game_Settings)
identifica `min dismantle materials percent` y explica el caso de un único
material y el redondeo. Esa página declara como referencia Kenshi 1.0.68;
el ejecutable investigado anteriormente en este proyecto es Steam 1.0.65.

No se ha establecido aquí una fórmula exacta de devolución para ambas rutas,
todos los tipos y construcciones incompletas. Tampoco una ventaja de materiales
de una sobre otra. El mod debe dejar el cálculo y la aparición de objetos al
juego, sin prometer un porcentaje fijo ni añadir recursos al inventario.

Hay informes de bloqueo por
[muebles dentro de un edificio](https://steamcommunity.com/app/233860/discussions/0/1639789306551575039/)
y por [elementos montados en una pared](https://steamcommunity.com/app/233860/discussions/0/1694918539663517257/).
Las [notas oficiales 1.0.19](https://lofigames.com/update-1-0-19-out-now/)
también registran una corrección de la visibilidad del botón en contenedores vacíos.
Estos antecedentes justifican comprobar las condiciones reales del botón y leer
los motivos nativos. No bastan para fabricar una tabla universal de permisos.
Ser propiedad del jugador no debe tomarse por sí solo como autorización nativa.

## Qué existe en el mod

`src/WalkingThroughTheBlack/Sonar.cpp` contiene estas rutas comprobadas en código:

- `BuildActions`: cuando `building->canDismantle()` devuelve verdadero,
  añade `DISMANTLE` con `order.dismantle`.
- `ActivateAction`: la acción ordinaria acaba en
  `PlayerInterface::addOrderSelectedCharacters(indoors, option.task, target,
  false, false, waypoint)`. Es una orden para los seleccionados. Los dos booleanos
  se llaman `shift` y `addDontClear` en la cabecera; esta ruta no solicita
  deliberadamente un trabajo permanente ni conservar la cola anterior.
- `ActionOption` ya distingue la apertura del inventario de recursos de las
  órdenes mediante `resourceInventory`. Hay un precedente para acciones de UI
  que no deben convertirse en un `TaskType` ficticio.
- Explorer y Markers llaman a `Sonar::OpenTargetActions`: una integración común
  puede servir a sonar, explorador y favoritos, sin tres implementaciones.

La etiqueta actual es `Dismantle` / `Desmontar`. No se encontró una llamada del
mod a `dismantleButton` o `confirmDismantle`. La orden existente no es la
implementación del botón instantáneo. Además, su activación no vuelve a comprobar
específicamente `canDismantle()` después de abrir la lista: conviene revalidarla
al ampliar esta función, pues el objetivo puede haber cambiado entre pulsaciones.

Las cabeceras distinguen `Building::dismantleButton(DataPanelLine*)`,
`confirmDismantle(int)`, `getGUIDestroyButton` y `WallBuilding::dismantleButton_all`.
Son referencias para la investigación de UI aplazada; este cambio no las llama
ni añade entradas, confirmaciones o teclas para el desmontaje instantáneo.

## Lo que mostró el log de Torch Post

Sesión del 13 sep, 00:40:10–00:40:29:

- A las 00:40:10.321 se envía Dismantle contra Torch Post, tarea 96.
- El personaje pasa de 96,559 a 8,695 metros a las 00:40:23.675.
- Hobbs dice «I can't afford that.» a las 00:40:23.846. Es un diálogo de Hobbs;
  el log no lo identifica como rechazo del desmontaje de alffredin.
- El favorito de Torch Post pierde presencia en el sonar a las 00:40:24.226;
  alffredin cambia de Demolishing a Aimless a las 00:40:24.248.
- A las 00:40:29.195 Torch Post ya no está disponible.

La secuencia es compatible con un desmontaje terminado, pero ese log no guardaba
el evento de finalización. Ni Aimless ni la desaparición del sonar bastan como
prueba: también pueden ocurrir al cancelar, alejarse o descargar un objetivo.
La navegación de las 00:31 no llegó a enviar una orden de desmontaje.

## Contrato nativo comprobado

Se inspeccionó el ejecutable instalado Steam 1.0.65, SHA-256
`504B362CDE850D56AFB1CEA6F5B7B0EE014D9DD7B47E188599D91C804502CD3E`.
Las direcciones se resolvieron mediante las exportaciones de KenshiLib.dll y
la tabla instalada `RE_Kenshi/RVAs/Steam_1.0.65.br`, no las RVA de las cabeceras.
RTTI y la tabla virtual identifican `Task_Dismantle::runAction`.

| Punto observado | RVA en el ejecutable instalado | Evidencia |
|---|---|---|
| `Task_Dismantle::runAction` | `0x351860` | Llama al avance virtual del edificio; al devolver verdadero notifica al cuerpo del personaje |
| `Building::addDismantleProgress` | `0x2A2820` | Marca `ConstructionState::isDismantled` al agotar el progreso; también devuelve verdadero si ya estaba desmontado o la cantidad no es positiva |
| `CharBody::notifyBodyTaskComplete` | `0x5C5FD0` | Delega en el sistema de tareas; la tarea actual y su sujeto siguen presentes al entrar |
| `AITaskSytem::_notifyBodyTaskComplete` | `0x50BCA0` | Marca pendiente la finalización |
| `AITaskSytem::bodyTaskComplete` | `0x50CD40` | Posteriormente termina y libera la tarea |

`Building::notifyConstructionDismantling`, RVA `0x548990`, recorre construcciones
montadas; no es por sí solo una señal de finalización atribuible a un personaje.
La tarea nativa también contiene rechazos por muebles y edificios montados. El
mod conserva esas decisiones y no genera materiales ni modifica el progreso.

## Aviso implementado y confirmado por el jugador

Antes de enviar la orden contextual existente se registra la identidad completa
del objetivo (`type`, `container`, `containerSerial`, `index`, `serial`) y su
nombre, solo si tiene estado de construcción y todavía no está desmontado.
Sonar, Explorer y Markers comparten esta ruta. No se guardan punteros prestados
a edificios, personajes ni tareas entre llamadas.

`Dismantle.cpp` instala mediante KenshiLib un hook no virtual sobre
`CharBody::notifyBodyTaskComplete`. Antes de delegar comprueba que la tarea actual
sea DISMANTLE, el ejecutor sea propio y el sujeto solicitado conserve identidad
y estado nativo desmontado. Copia los nombres y la identidad; después llama una
vez al original y emite el aviso usando únicamente esa copia. Un cambio de mundo
o una petición posterior invalidan una copia pendiente. Las excepciones del
original no se ocultan. Si el hook falla, las órdenes siguen funcionando sin aviso.

La petición se consume antes de hablar, también con callbacks repetidos o dos
trabajadores seleccionados. Se anuncia el nombre del personaje que completa la
tarea, no el que esté seleccionado en ese momento:

- Inglés: **«Alffredin has dismantled Torch Post.»**
- Español: **«Alffredin ha desmontado Torch Post.»**

El texto procede de `order.dismantled` en L10n. Por indicación expresa del jugador,
usa la cola de voz común con **`Speech::Interrupt` (`interrupt=true`)** y etiqueta
`dismantle-complete`. **No llama a Journal y no se conserva en Alt+D.** Watcher
sigue anunciando Aimless con `interrupt=false`; el cambio no altera sus entradas
ni las de otros módulos en el historial.

Carga y reinicio del mundo vacían las peticiones y suspenden el seguimiento,
incluidas cargas anidadas. La pantalla de título también las descarta. Reconstruir
el HUD en el mismo mundo conserva las órdenes pendientes. Cancelar una orden no
anuncia nada: una petición sin finalizar puede quedar registrada hasta el cambio
de mundo, pero nunca se confirma por tiempo, ausencia del sonar o cambio de tarea.
No se restauran peticiones al cargar una partida con una tarea ya guardada.

## Verificación

124 comprobaciones temporales del código real con frontera de Kenshi y recepción
de voz simuladas pasan: 61 en inglés, 61 en español y dos con hook indisponible.
Incluyen falta de estado/sujeto/actor, tarea distinta, cantidad no positiva sin
desmontaje, identidad reutilizada, dos objetivos con igual nombre, repetición,
dos trabajadores, callbacks concurrentes, destrucción de tarea por el original,
excepción nativa, invalidación durante el callback y cargas anidadas. L10n real
produce las dos frases y el canal comprobado es Interrupt. La frontera no enlaza
Journal. Estas comprobaciones no reproducen una partida completa de Kenshi.

Release x64 v100 /W4 /WX compilada y enlazada con cero errores y avisos; instalada
mediante `tools/dev-install.ps1`. DLL y español instalados coinciden por SHA-256.
Los 150 archivos protegidos registrados antes, incluidas partidas, preferencias,
favoritos y ajustes externos, conservan sus hashes.

El 13 sep el jugador confirma que funciona bien y autoriza el commit. El log
corrobora la orden contra Torch Post a las 13:31:09.807, la finalización nativa
a las 13:31:20.412 y una única salida de voz `dismantle-complete` a las
13:31:20.421, con `interrupt` y retorno verdadero de Tolk. La frase registrada
es «alffredin has dismantled Torch Post.». A las 13:31:20.430 la tarea cambia de
Demolishing a Aimless; su voz llega a las 13:31:20.440 como `queued`.

No se documenta por separado la consulta de Alt+D ni pruebas reales de varios
trabajadores, cancelación/carga durante el trabajo, muebles, construcciones
montadas o paredes con estado compartido. La confirmación no valida todos esos
tipos ni demuestra una devolución concreta de materiales.
