# Soltar personajes

13 sep 2026. Funcionamiento confirmado por el jugador; commit autorizado.

## Problema observado

La sesión registra Carry sobre Hungry bandit a las 16:00:58.511,
16:01:11.737 y 16:01:17.617. Las reaperturas conservan cinco opciones:
Go to, First aid, Carry, Loot y Take their weapons. El jugador confirma que
lo está cargando, pero falta la acción inversa. El log acredita las solicitudes,
no registra por separado la transición física de levantarlo.

## Comportamiento

Mayús+Intro sobre el pasajero abre las acciones habituales del sonar,
explorador o favoritos. Carry aparece para un personaje caído que nadie
esté cargando. Si lo lleva el personaje propio seleccionado, Put down ocupa
su misma posición, entre First aid y Loot. Si lo lleva otro, se omiten ambas
acciones. Put down también está disponible si el pasajero despierta.

Intro revalida portador y pasajero. Exige personaje propio, distinto del
objetivo, capaz de actuar y con los dos enlaces de transporte concordantes.
Carry también se revalida: no se ejecuta desde una lista antigua si el objetivo
ya está siendo cargado o se ha recuperado. Si cambia el estado, se anuncia que
hay que reabrir las acciones; no se convierte silenciosamente una orden en otra.

La solicitud usa PUT_DOWN_OBJECT mediante Character::addOrder sobre el
portador validado, con su posición actual y el interior correspondiente.
No se difunde a toda la selección: eso podría soltar pasajeros ajenos al
objetivo elegido. Se mantienen las comprobaciones, la cola y la ejecución
nativas; no se escribe carryingObject ni se llama directamente a getDropped
o dropCarriedObject. No se solicita un trabajo permanente.

La voz anuncia la solicitud, no la finalización. Se cierra la lista y se
restaura la pausa anterior mediante el flujo existente. Si el jugador había
pausado manualmente, debe reanudar para que Kenshi ejecute la orden.

## Contrato nativo contrastado

Inspección del ejecutable Steam 1.0.65 instalado mediante las exportaciones
de KenshiLib y RE_Kenshi/RVAs/Steam_1.0.65.br. Estas direcciones solo sirven
para investigación; el plugin llama al SDK y no contiene direcciones fijas.

- Character::isBeingCarried, RVA 0x14aa60, consulta el indicador de pasajero.
- Character::getCarryingObject, RVA 0x33a220, copia el enlace de transporte.
  El mismo campo guarda el pasajero en el portador y el portador en el pasajero.
- ContextMenu::showContextMenu, RVA 0x7a6020, comprueba el indicador del
  pasajero y resuelve su enlace de transporte (0x7a69c5–0x7a69f8), antes de
  ofrecer la tarea 69, PUT_DOWN_OBJECT, en 0x7a69fa.
- ContextMenuGUI::optionSelected, RVA 0x7a7370, delega en
  PlayerInterface::newPlayerTaskSelectedCharacters, RVA 0x7f9ab0.
  Esta ruta llega a addOrderSelectedCharacters, RVA 0x7f9280, que llama a
  Character::addOrder, RVA 0x5d1640. Para una orden nueva sin Mayús y con
  addDontClear=false, los argumentos de Character son shift=false y clear=true.
- Character::addOrder conserva checkPlayerOrderForProblems, el estado de
  destino y OrdersReceiver::addOrder. Se reutiliza para limitar la orden al
  portador, sin modificar temporalmente la selección del jugador.

## Verificación y límites

39 comprobaciones temporales por idioma, en inglés y español, ejecutan las
funciones reales CarryOrder, RequestPutDown, BuildActions y ActivateAction,
extraídas del archivo fuente. La frontera de juego, navegación y voz está
simulada; L10n es real. Cubren sustitución en la tercera posición, portador
ajeno, pasajero despierto/muerto, enlaces ausentes o discordantes, portador
incapacitado, cambios de selección/estado, objetivo desaparecido y una única
orden al portador con los argumentos nativos. La simulación deja pendiente
la orden para comprobar que el mod no afirma que se haya completado.

Release x64 v100 /W4 /WX compilada sin errores ni avisos.
Instalada mediante tools/dev-install.ps1. DLL y español coinciden por SHA-256;
154 archivos protegidos, incluidas partidas, favoritos y preferencias, conservan
sus hashes. Las tres claves nuevas y sus parámetros coinciden en ambos idiomas.

El jugador confirma que funciona y autoriza el commit. La sesión de las
16:20 documenta Put down en la tercera posición a las 16:20:11.514, solicitud
nativa al portador a las 16:20:16.103 y cambio de tarea de alffredin de Aimless
a Putting down a las 16:20:16.124. Se devuelven los controles a las 16:20:16.184.
Al reabrir las acciones del mismo Hungry bandit, Carry vuelve a la tercera
posición a las 16:20:24.486. No se registran excepciones ni fallos de voz en
el log revisado.

Esta prueba no valida por separado distintos terrenos/pisos, varios
seleccionados, pasajero despierto ni guardar/cargar durante la orden.
