# Avisos de golpes ranged

## Conducta

Alt+X controla los avisos de combate. `GunClass::shoot` anuncia «Disparo» por cada
proyectil que sale. Si hiere, dice «Impacto N»; si vence su tiempo de vuelo sin
herida, dice «Fallo ranged». «Recibes disparo N» conserva los impactos recibidos.
N es el daño final que deja Kenshi tras aplicar armadura.

El impacto se acepta solo si `MedicalSystem::addWound` recibe un `Harpoon`,
devuelve una parte herida y el atacante sigue seleccionado al llegar el
proyectil. Los tiros pendientes siguen al atacante y usan distancia y velocidad
del arma, con un margen de un segundo y límite de diez. El tiempo se congela en
pausa y sigue la velocidad del juego. El mismo evento marca el aviso recibido y consume después
`CharStats::xpMelee(WAS_HIT)`. Así la víctima no recibe el aviso ranged y el
genérico por el mismo impacto. Ambos usan la cola de voz existente.

## Evidencia y límites

En Kenshi 1.0.65, `GunClass::shoot` es la salida nativa del proyectil;
`Character::iShotYou` llama a `addWound` y después a `xpMelee(WAS_HIT)` con el
daño ya reducido. Release x64 v100 `/W4 /WX` compila sin errores ni avisos.
La DLL compilada e instalada coincide por SHA-256:
`DD4B8200C6E27590C3F6FD2EF2D943B55F37B07C709A16636D7F30C118AF1694`.

Log 12:50–13:02: nueve disparos, cuatro impactos y cinco fallos; cada disparo
terminó en un solo resultado. Tolk aceptó los 18 avisos y no rechazó ninguno.
El jugador confirma que funciona bastante bien y autoriza el commit.

Pendiente comprobar con NVDA: impacto recibido, armadura, fuego amigo, cambio de
selección durante el vuelo, pausa, velocidades y Alt+X por separado.
