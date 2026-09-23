# Editor al reclutar personajes

23 sep 2026. Funcionamiento confirmado con NVDA; commit autorizado.

La captura muestra el editor de Zan tras aceptar su reclutamiento. El log de
10:11:08 registra la despedida, el diálogo de archivos que construye el editor
y el pago de 3.000 cats. No registra `screen.character`; a las 10:11:08.286
el cursor devuelve el control de juego al desaparecer la conversación.
Evidencia conservada en `build/recruit-editor/before.log`.

`CharacterEditHook` registraba únicamente `EDIT_NEWGAME`. El SDK distingue
también `EDIT_MIDGAME` y `EDIT_DEBUG`. Se registra ahora `EDIT_MIDGAME` con
la misma raíz, prioridad y lector genérico del editor inicial. El modo de
depuración sigue excluido. El log distingue la entrada inicial y la de partida.
No se invoca Confirmar automáticamente ni se modifican los datos del personaje.

Controles: arriba/abajo recorren el panel; Re/Av Pág cambian de panel;
izquierda/derecha ajustan valores; Intro activa el control seleccionado.
Para terminar, recorrer hasta Confirmar y pulsar Intro.

El jugador confirma que el editor de reclutamiento funciona y autoriza el
commit. La confirmación acredita el acceso general a esta pantalla con NVDA;
no detalla por separado cada panel, ajuste, importación ni la creación inicial.

Release x64 v100 `/W4 /WX` compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1`. DLL y español instalados coinciden por SHA-256;
177 archivos protegidos conservados. DLL:
`6B65FC816DCC5C7DEAC819A31F0C3B8A9E2782231C02915BB54E2F919091191B`.
