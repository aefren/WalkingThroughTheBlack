# Comparación inmediata de estadísticas

## 24 sep 2026: funcionamiento confirmado con NVDA

Mientras la ficha abierta con C posee el teclado, 1–0 seleccionan el puesto
correspondiente del escuadrón actual mediante
`PlayerInterface::selectPlayerCharacter(index, false, false)`. La ficha mantiene
la pausa, el grupo y la fila enfocada. En el HUD siguiente vuelve a obtener los
valores desde `CharStats` y anuncia el nombre del personaje seguido de esa misma
fila; por ejemplo, «Fujita. Carrera, 6». En la cabecera conserva su lectura
normal, que ya incluye el nombre y la habilidad media.

La selección se solicita directamente porque `Modal` bloquea de forma deliberada
la entrada de juego mientras la lista está abierta. No se habilita temporalmente
todo el teclado y no se transmite una segunda pulsación para enfocar la cámara.
Mayús, Ctrl y Alt conservan sus combinaciones existentes y V no cambia: la
comparación se limita a la ficha de C solicitada por el jugador.

La renovación se difiere un HUD para que la selección nativa haya terminado. Si
la ventana visual configurada aún conserva el dueño anterior, se usa su
`autoChangeSelectedObject` nativo y se actualiza el `hand` empleado para cerrarla.
No se guardan punteros a personajes ni filas entre fotogramas. Un puesto vacío o
el puesto ya seleccionado deja la selección como Kenshi la haya resuelto y vuelve
a leer el personaje que realmente permanezca seleccionado.

Release x64 v100 compilada con `/W4 /WX`, sin errores ni avisos, e instalada
mediante `dev_install.bat`. La DLL compilada y la instalada coinciden por SHA-256:
`7BC5BA6310A296DAB42E0CBD55A6F1CE8490A0F507EF19E3A1AB364FFC477401`.
Pasan además 373 comprobaciones existentes de secciones de V, 172 de acciones
propias y 117 por idioma de selección de objetivo. Son regresiones relacionadas;
no simulan `selectPlayerCharacter` ni la ventana C real.

El jugador confirma que funciona bien y autoriza el commit. La confirmación no
detalla por separado la cabecera, 0, un puesto vacío, los modificadores, el cierre
con C/Retroceso ni la selección y el doble enfoque fuera de la ficha.
