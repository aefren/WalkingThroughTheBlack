# Tooltips de las opciones avanzadas de inicio

Implementación del 30 de septiembre de 2026, pendiente de comprobar con NVDA
dentro de Kenshi.

## Uso

En **Nuevo juego > Opciones avanzadas**, las flechas recorren los controles
reales de cada fila. Los deslizadores anuncian su nombre y el valor numérico
visible; las casillas anuncian su nombre y estado. La tecla de descripción
configurada, D de forma predeterminada, lee el tooltip nativo de la fila.

Ocho ajustes tienen descripción en Steam 1.0.65: tiempo de hambre, probabilidad
de muerte, multiplicador de daño global, velocidades de producción,
investigación y construcción, multiplicador de nidos y saqueo de bandidos.
Prospección sencilla no recibe tooltip en el constructor nativo y anuncia
«Sin descripción».

Retroceso conserva el cierre anterior mediante el botón nativo que alterna la
ventana. La implementación no altera valores, callbacks, pausa ni propiedad del
teclado.

## Implementación

`NewGameOptionsWindow` se registra con un perfil propio. Al reconstruir la lista,
el lector toma prestado `optionsPanel`, recorre las `DataPanelLine` de la categoría
vigente y reutiliza el lector tipado de Options. Cada control recibe la descripción
de su fila, obtenida de `tooltip_type` y `tooltip_text` mediante
`Panels::Description`.

Esto evita mostrar el tooltip con ratón, esperar su temporizador o leer contenido
residual del panel compartido. D se resuelve con `Keys::GameplayOf`, por lo que
respeta la asignación configurable. El log registra la fila solicitada y si había
texto nativo.

La inspección del constructor real `NewGameOptionsWindow`, RVA `0x914300` del
ejecutable Steam 1.0.65, confirma que crea `TooltipPanel`, un `ToolTipStatic`, las
nueve filas y ocho llamadas virtuales a `DataPanelLine::setToolTip`. No hay llamada
de tooltip después de crear Prospección sencilla.

## Verificación pendiente

Release x64 v100 con `/W4 /WX` compila y enlaza sin errores ni avisos. DLL SHA-256:
`1DAF8C09420CB684799E73994E85739F3D5DDA0F575BA4EE53F520B570BA780C`.

La compilación no ejecuta MyGUI ni Tolk. Falta instalar y comprobar con NVDA:

1. que D lee las ocho descripciones desde el deslizador y el campo numérico;
2. que Prospección sencilla anuncia «Sin descripción»;
3. que una asignación personalizada de descripción sustituye a D;
4. que cambiar valores, cerrar con Retroceso y volver conserva el comportamiento
   nativo.
