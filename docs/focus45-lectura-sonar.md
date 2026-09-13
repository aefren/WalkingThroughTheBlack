# Focus 4/5 y orden de lectura del sonar

Cambio solicitado el 13 sep 2026. El jugador confirma que funciona y autoriza
el commit tras probar la versión instalada.

Alt+F ofrece Focus 1 a Focus 5; Desactivar marcador ocupa la sexta posición
cuando ya existe un favorito. Los identificadores persistidos 1–3 conservan
su significado y el lector acepta también 4–5. Desarrollo y empaquetado
incluyen ambos WAV. Los originales aportados se conservan localmente en
`build/focus45-originals/`; FFmpeg adapta las copias distribuidas a PCM mono
de 16 bits y 48.000 Hz, sin recortar duración.

Re Pág/Av Pág lee ahora nombre, tarea/estado, facción identificada como tal,
rumbo, distancia y posición. Ejemplo en inglés:

> Barman. Stand at node, faction, Trade Ninjas. 11 o'clock. 2 metres. 2 of 25.

La fila compartida de Alt+A usa el mismo orden. Se conservan los datos nativos,
las prioridades de estado y los detalles de pisos, escaleras y tipos. Si no hay
facción, solo se dice el estado; si no hay estado, solo «faction, nombre»;
si faltan ambos, no se añade texto. El formato de estado/facción compartido
también se aplica en favoritos y objetos del explorador, conservando allí
su posición respecto al rumbo.

Comprobaciones: formatos WAV compatibles, paridad de las cuatro claves
afectadas en inglés/español y sus parámetros, sintaxis de ambos scripts de
distribución y revisión de diferencias. No sustituyen la escucha en Kenshi.

Release x64 v100 /W4 /WX compilada con cero errores y cero avisos e instalada
mediante `tools/dev-install.ps1`. DLL, español y ambos Focus coinciden por
SHA-256; 151 archivos protegidos, incluidas partidas y preferencias, conservan
sus hashes. Evidencia local: `build/focus45-build.log` y
`build/focus45-preinstall.json`.

La confirmación del jugador cubre el funcionamiento solicitado de los sonidos
y el nuevo orden de lectura. No documenta por separado guardar/cargar,
desactivar un marcador ni todos los casos de estado/facción ausentes.
