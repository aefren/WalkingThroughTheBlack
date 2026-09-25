# Menú navegable del tooltip de objetos

26 sep 2026. Funcionamiento confirmado en inventario por el jugador y el log.
Release x64 v100 `/W4 /WX` compilada sin errores ni avisos e instalada mediante
dev-install; DLL y español instalados coinciden con desarrollo por SHA-256. DLL:
`C9592A749DD1528416A8B9A668498A9C3CD616798BC06570EA7803D4207DFF9E`.

## Problema observado

La tecla D enviaba el tooltip entero a NVDA como una sola intervención. El log
de las 03:27–03:30 muestra el efecto con munición, arma, armadura y alimento. En
`Flechas [Normales]`, por ejemplo, `Disparos, 4/30` llegaba después de todo el
párrafo descriptivo, nombre, clase y daños. Tolk aceptó el texto; el retraso era
el orden y la granularidad de la lectura.

## Comportamiento implementado

D copia el tooltip y abre una lista accesible. La primera posición es una guía
con el nombre del objeto. Abajo llega primero al párrafo descriptivo solicitado
por el jugador y después recorre, una por una y en orden nativo, las parejas que
producen `Item::getTooltipData1` y `Item::getTooltipData2`. Los separadores hechos
solo de guiones no forman posiciones. Las cabeceras, etiquetas y valores del
juego se conservan.

Arriba/abajo recorren circularmente, Inicio vuelve a la guía, Fin va a la última
parte, F1 repite y Retroceso cierra el tooltip. Cada parte usa voz interruptora,
por lo que una flecha corta inmediatamente una descripción larga. El cierre
devuelve el teclado al inventario, comercio, saqueo, sonar, explorador o favorito
que abrió el menú.

La lista conserva únicamente texto. El objeto y los vectores con asignador de
Ogre se consultan y liberan durante la pulsación de D; ningún `Item*`, widget ni
almacenamiento nativo queda retenido. Si el menú inferior ya posee `Modal`, el
tooltip toma prestadas su pausa y captura de teclado. Desde una selección del
mundo adquiere su propia sesión y la devuelve al cerrar. La reconstrucción del
HUD, la pérdida del menú propietario o un estado no consultable invalidan la
lista.

## Evidencia de partida y cobertura

El log de las 04:04–04:07 registra nueve aperturas, 130 anuncios del menú
aceptados por Tolk y ningún error. Recorre munición completa y usada, sierra,
botiquines, kit de reparación y Porra de Hierro. `Flechas [Normales]` expone
`Disparos, 30/30` y `Disparos, 4/30` como filas alcanzables directamente; la
porra conserva modelo, fabricante y su segundo párrafo descriptivo. El jugador
indica que parece funcionar bien y autoriza el commit.

Una inspección visual adicional del tooltip nativo mediante el ratón comparó
Flechas [Normales], Comando, Casco Con Púas, Pescado Seco y Porra de Hierro.
Nombre, clase, cifras, cabeceras, cobertura, bonificaciones, valores y párrafos
coinciden con las filas accesibles registradas. No se encontró texto omitido.

Release x64 v100 compiló con `/W4 /WX`, cero errores y cero avisos. Quedan sin
prueba específica las mismas rutas compartidas fuera del inventario:

1. Repetir con un objeto del suelo y, cuando resulte alcanzable, en comercio y
   saqueo.
2. Cerrar cada ventana nativa durante el tooltip y comprobar que libera la lista
   y el control sin dejar el mundo pausado por el mod.

La compilación prueba ABI, avisos y enlace; no prueba el orden auditivo ni el
comportamiento del teclado de Kenshi en esas rutas aún no recorridas.
