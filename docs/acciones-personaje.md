# Acciones del personaje propio en V

14 de septiembre de 2026. El jugador confirma la revisión y autoriza los commits
de todos los cambios pendientes. No detalla pruebas individuales de las nueve acciones.

## Uso

V conserva Modificadores como primera sección y Atributos actuales y carga como
segunda. Acciones del personaje es la tercera. Izquierda desde la primera llega
directamente a ella; derecha dos veces también. Arriba/abajo recorre la guía y
las acciones, Inicio/Fin va a los extremos, D explica requisitos e Intro solicita
la acción de la fila. Intro sobre la guía no ejecuta nada. V/Retroceso cierran.
La guía anuncia las teclas configuradas de activar, describir y volver.

Actualización del 14 de septiembre: la primera línea de V empieza por nombre y
facción del personaje propio. Ambos se copian de la lectura nativa al abrir y se
conservan en las guías de sección. Mayús+V incluye también nombre y facción en su
título (docs/estadisticas-objetivo.md). El jugador confirma la revisión posterior
y autoriza el commit.

La orden se dirige únicamente al personaje principal seleccionado, también con
varios miembros seleccionados. Se cierra V y se restaura la pausa previa y la
propiedad de controles mediante Modal, incluida su barrera hasta soltar la tecla.
La respuesta hablada confirma una solicitud; no afirma curación ni liberación.
Mayús/Ctrl/Alt+Intro no crean tareas permanentes.

| Opción | Orden nativa | Condición adicional de identidad/estado |
|---|---|---|
| Primeros auxilios | FIRST_AID_ORDER | Objetivo: propio personaje; excluye animales |
| Reparaciones | FIRST_AID_ROBOT | Igual; daños robóticos y prótesis según menú nativo |
| Entablillar heridas | SPLINT_ORDER | Igual; requisitos médicos gestionados por Kenshi |
| Forzar la cerradura de mis grilletes | PICK_LOCK_ON_SHACKLES | Mismos grilletes equipados |
| Utilizar herramientas en mis grilletes | CUT_SHACKLES | Mismos grilletes equipados |
| Utilizar fuerza en mis grilletes | BRUTE_FORCE_SHACKLES | Mismos grilletes equipados |
| Soltar a nombre | PUT_DOWN_OBJECT | Mismo pasajero y enlaces recíprocos de carga |
| Levantarse | STAND_UP | PS_STAYING_LOW e IN_NOTHING |
| Escapar de mi jaula | GET_OUT_OF_CAGE_ESCAPE | IN_PRISON y misma jaula resuelta |

Todas requieren que la orden aparezca en la consulta contextual nativa actual.
No se deduce disponibilidad de nombres, raza, probabilidades o inventarios propios
del mod. Botiquín, kit robótico, férulas, herramientas, habilidad y cerraduras
siguen bajo las comprobaciones de la orden y la IA de Kenshi. Un menú que ofrece
una orden no garantiza que el personaje tenga material suficiente para terminarla.

## Contrato contrastado

Inspección de solo lectura de `RE_Kenshi/Kenshi_x64.exe` y de la tabla RVA instalada
`RE_Kenshi/RVAs/Steam_1.0.65.br`. Las direcciones siguientes son evidencia de esa
versión, no constantes utilizadas por el plugin:

- `ContextMenu::showContextMenu`, RVA `0x7a6020`, construye la lista `orders`.
  La afirmación histórica en Sonar.cpp de que siempre queda vacía provenía de
  un experimento anterior; no describe el contrato de Steam 1.0.65.
- Constructor `0x793e10` y destructor `0x793ec0`: inicialización y liberación
  nativas de la lista y los dos paneles de menú. Se utiliza una instancia local
  independiente del menú vivo del jugador, destruida antes de volver del manejador
  de UI. No se escriben elementos de `lektor` ni se conservan widgets.
- La rama de grilletes consulta su cerradura real, incluido bloqueo; no basta
  `getChainedModeShackles` para saber si la cerradura sigue bloqueada.
- En prisión, el segundo menú corresponde al prisionero: la orden Escape usa al
  personaje como objetivo y `inWhat` identifica la jaula que se debe revalidar.
- `ContextMenuGUI::optionSelected`, `0x7a7370`, llama al despacho de la selección
  `0x7f9ab0`. Aquí se evita esa difusión usando `Character::addOrder`, `0x5d1640`,
  para el personaje principal, con `shift=false` y `clear=true`. Esa función
  conserva `checkPlayerOrderForProblems` y la lógica posterior del juego.
- `getPlayerTaskProbability` no filtra de forma general las acciones propias.
  Los enumeradores internos de quitar grilletes o escapar de un secuestro no se
  presentan como opciones nuevas sin respaldo del menú contextual.

`SelfActions` conserva texto e identidades completas serializadas. Al confirmar
reconstruye la oferta y exige el mismo actor, objetivo y dependencia. No utiliza
`hand::operator==(hand)`, cuyo despacho virtual es incompatible en este SDK.
Comprueba personaje principal y pertenencia al registro propio, y excluye muertos,
inconscientes y personajes cargados. Para soltar admite pasajeros despiertos y
comprueba ambos extremos de la carga, igual que la acción del sonar ya existente.

`Sheet` conserva las instantáneas de las dos secciones anteriores; las acciones
se actualizan al entrar y al confirmar. Si una acción cambia, se vuelve a la guía
con la lista reconstruida. Si cambia la identidad seleccionada, V se cierra por
el manejador de entrada o por su Tick elegible. Los resets de carga/HUD existentes
descartan la sesión. Una excepción C++ durante la consulta cierra y libera Modal.

## Comprobaciones y límites

Release x64 v100 `/W4 /WX` compilada y enlazada sin errores ni avisos e instalada
mediante `tools/dev-install.ps1`. DLL y español instalados coinciden por SHA-256.
129 archivos protegidos conservan sus hashes, incluidas partidas, preferencias,
marcadores, ejecutables y las configuraciones externas. `mods.cfg` ya habilitaba
el mod y quedó intacto. SHA-256 de la DLL:
`F422984A97E1391C858B5AAEB58E30236C902B81CCFB3D3294CFB71E9326176D`.

172 comprobaciones temporales en inglés y español pasan con v100. Compilan
SelfActions.cpp completo sustituyendo únicamente la frontera de juego; también
compilan las funciones reales de Sheet para construir/leer acciones, manejar
teclas, cerrar y verificar al propietario, con Ring/L10n/KeyValues/Text reales.
Cubren las nueve órdenes, ausencia/retirada de oferta, nombres iguales e identidades
distintas, registro propio, incapacidad, reemplazo de grilletes/jaula, pasajero
inválido, enlaces rotos, orden solo al principal, guía vacía, tres secciones,
instantáneas conservadas, teclas modificadas, cierre, repetición de Intro y
destrucción del menú simulado incluso con excepción. Las descripciones se validan
como textos y por su despacho; no se simula la voz de NVDA.

La frontera simulada no demuestra que el menú temporal cree/destruya sus widgets
sin efectos de foco en una sesión real, ni que los kits y las tareas de cada caso
se ejecuten correctamente. La inspección del ejecutable orienta esos contratos;
el jugador ha confirmado la revisión y autorizado el commit. Esa confirmación
no documenta por separado cada tarea, requisito ni transición de estado.

## Investigación previa

La selección de acciones se contrastó con la documentación comunitaria de
[salud](https://kenshi.fandom.com/wiki/Guide_to_Health), las
[acciones propias con clic derecho](https://steamcommunity.com/app/233860/discussions/0/1694922345928365491/)
y la [guía de esclavitud](https://steamcommunity.com/sharedfiles/filedetails/?id=2588054559).
La disponibilidad y el despacho implementados se basan en el ejecutable y SDK
instalados; las guías no se usan como tabla fija de permisos.
