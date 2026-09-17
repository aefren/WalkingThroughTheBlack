# Recompensa en V y S

17 sep 2026. Funcionamiento confirmado por el jugador; commit autorizado.

La captura de Fedor muestra «Recompensa: c.20.000». V incorpora esa información
como primera fila tras la cabecera, antes de los modificadores. S la añade al
final del estado, después del objetivo. Sin recompensa no añade ninguna frase.

Ambas lecturas comparten `Panels::ReadBounty`. Consulta `getTotalBounty` y el
productor nativo `BountyManager::getGUIData`, conservando etiqueta y cantidad
localizadas. No conserva widgets ni reutiliza datos del personaje anterior.
No anuncia el tooltip largo. C no cambia.

El desensamblado local de Steam 1.0.65 confirma que `Character::getGUIData`,
categoría 16, llama esos mismos métodos y entrega `StringPair::s1/s2` a
`DatapanelGUI::setLine` (0x1405D82EC–0x1405D8349). La dirección del miembro
`crimes` (+0xF0) y los campos de StringPair (+0x8/+0x30) coinciden con el SDK.
El panel también muestra otros estados: se consulta el productor de recompensa
directamente para evitar confundirlos con una recompensa o leer captions viejos.

Nueve comprobaciones del lector pasan con frontera nativa simulada: español,
inglés, ausencia de recompensa, cantidad negativa, personaje inválido o nulo,
excepción y textos incompletos. Las 35 regresiones de destino de S pasan en
cada idioma. No ejecutan los productores reales de Kenshi.

El jugador confirma que funciona y solicita el commit. No detalla por separado los casos de personaje sin recompensa, cambio de selección y retorno a Fedor.

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
`tools/dev-install.ps1`. DLL y español coinciden por SHA-256; los 24 archivos
protegidos conservan sus hashes. Las 60 regresiones de salud por idioma también
pasan. La confirmación del jugador corresponde a esta instalación.
