# Focus 6 y Focus 7 para marcadores

16 sep 2026. Pendiente de confirmación auditiva con NVDA.

Alt+F ofrece Focus 1 a Focus 7. Para un favorito existente, Desactivar marcador
ocupa la octava posición. Los identificadores guardados 1–5 conservan su
significado; el lector de favoritos y la recuperación de campañas admiten 1–7.
Instalación de desarrollo y empaquetado incluyen ambos archivos nuevos.

Focus 6 se conserva: PCM mono de 16 bits, 48.000 Hz, 420 ms. Focus 7 se adapta
con FFmpeg de estéreo a mono, conservando PCM de 16 bits, 44.100 Hz y su duración
de 937,506 ms. Original local: `build/focus67-originals/focus7.wav`.

Por indicación del jugador, el radar de neutrales usa ahora `unit1.wav` en lugar
de `units.wav`. El archivo aportado es PCM mono de 16 bits, 44.100 Hz, 90 ms;
se distribuye sin conversión.

La comprobación del reproductor real con controlador simulado y WAV reales pasa
63 casos: siete Focus, controles espaciales, aislamiento entre propietarios,
recuperación y rechazo de identificadores inválidos. No acredita percepción
auditiva ni entrada de teclado en Kenshi.

Prueba pendiente: asignar Focus 6 y Focus 7 desde Alt+F a dos objetivos, oírlos
en el mundo, guardar/cargar y comprobar que conservan el sonido; desactivar
desde la octava opción. Comprobar también el nuevo sonido de Alt+U.

Once comprobaciones de almacenamiento pasan con el código real: lectura/escritura
de los siete tags y rechazo de 0 y 8. Sintaxis de los tres scripts PowerShell
comprobada. Evidencia local: build/focus67-check.

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante
tools/dev-install.ps1. DLL, español, Focus 6/7 y unit1 coinciden por SHA-256;
20 archivos protegidos conservan sus hashes. Log: build/focus67-build.log;
inventario previo: build/focus67-preinstall.json. Sin commit; pendiente NVDA.
