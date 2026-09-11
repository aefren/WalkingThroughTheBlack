# Modifiers: atributos actuales y carga

11 sep 2026. Funcionamiento confirmado por el jugador; commit autorizado
tras revisar el log.

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
tools/dev-install.ps1. DLL y español coinciden por SHA-256; 200 archivos
protegidos, incluidas configuración, favoritos y partidas, conservan sus hashes.

V abre la sección original Modifiers. Izquierda/derecha alternan entre ella
y «Current attributes and encumbrance» («Atributos actuales y carga»). Cada
cambio vuelve a la guía, que anuncia sección, personaje y número de filas.
Arriba/abajo recorren datos; Inicio/Fin, D, repetición y cierre con V/Retroceso
conservan su comportamiento. Ambas secciones son instantáneas de la misma
apertura; cambiar de sección no vuelve a consultar al personaje.

La nueva sección copia Encumbrance de la tercera fila visual de StateText y
las filas de StatsText: en la captura del jugador, Attack, Defense, Strength,
Dexterity, Toughness y Dodge. Los paneles se refrescan mediante getGUIData
con su categoría nativa; se leen captions y tooltips, sin calcular atributos.
Las filas se ordenan por coordenada vertical, no por las claves del mapa.
Se conservan filas vacías durante la selección geométrica de Encumbrance;
una fila incompleta o posiciones ambiguas impiden identificarla. Los paneles
ausentes no impiden leer la otra sección. No se retienen punteros del HUD.

325 comprobaciones temporales pasan. La prueba extrae ReadHudRows,
BuildDerived y la rama de cambio de
sección del código real, con frontera de juego/MyGUI simulada. Cubre las 24
permutaciones del panel de estado, orden inverso de estadísticas, valores y
tooltips, cambio en ambos sentidos, instantánea, campos vacíos, posiciones
ambiguas y paneles/personaje ausentes. No demuestra el contrato nativo de
los paneles ni el funcionamiento auditivo dentro del juego.

La sesión de 11:58:55–12:00:24 confirma apertura de V a las 11:59:18 y
cambio a la nueva sección a las 11:59:21. Se recorren las siete filas:
Encumbrance 19%, Attack 0 (-1), Defense 0 (-1), Strength 1, Dexterity 1,
Toughness 1 y Dodge 0. D lee las descripciones nativas de Attack, Defense,
Strength y Dodge; todas las llamadas a Tolk devuelven éxito. El cierre a
las 12:00:24 devuelve los controles y reanuda favoritos y vigía. No aparecen
excepciones ni fallos de voz/audio registrados en la sesión revisada.

La confirmación general del jugador no documenta por separado el cambio
en ambas direcciones, D en las otras tres filas, ambas teclas de cierre,
la pausa en ambos estados, cambios de carga/equipo/personaje, panel plegado
ni C. Las pruebas simuladas no sustituyen esas comprobaciones en Kenshi.
