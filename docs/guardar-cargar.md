# Guardar y cargar partidas

Implementación del 10 sep 2026. Pendiente de prueba auditiva con NVDA; sin commit.

## Lectura previa

Se leyó el log de la sesión 21:50–21:52 antes de modificar el código. A las
21:52:17 aparece `screen.pause` con los seis botones nativos y a las 21:52:21
la respuesta `pause-scope`. La captura adjunta muestra ese menú de pausa.
No contiene una prueba previa de las ventanas de guardar/cargar.

`Cursor::Activate` solo permitía Options y Resume. `OpenSaveFileDialog` es
otro diálogo, usado para personajes. Las partidas usan `LoadSaveWindow`,
cuyos layouts instalados contienen `GamesList`, `InfoPanel`, `CancelButton`
y SaveButton/LoadButton. Guardar añade SaveEditBox; cargar, ResetTickBox.
El lector genérico reconocía MultiListBox pero no leía ni seleccionaba sus filas.

Se contrastaron las cabeceras del SDK con el ejecutable de RE_Kenshi Steam
1.0.65 y su tabla local de RVA. `LoadSaveWindow::keyPressed`, RVA 0x47f490,
interpreta Suprimir y Retroceso como borrar partida. El constructor de guardar
conecta el filtro de caracteres en eventKeyButtonPressed y el guardado en
eventEditSelectAccept. `MessageBoxManager::hideMessageBox`, RVA 0x6e7690,
elige el primer botón con Intro y el último al cancelar. Los offsets se
comprobaron compilando las cabeceras MyGUI: aceptación de EditBox 0x4b8;
cambio de selección MultiListBox 0x4f8. Los callbacks nativos usan aquí la
firma antigua de EventPair; se conservan ambas firmas.

## Uso

- Escape → Save Game o Load Game → Intro. Load también desde el título.
- Arriba/abajo seleccionan partidas, leyendo nombre y columnas nativas de fecha.
  Inicio/Fin van a los extremos. Intro selecciona y pasa a los controles.
- Re/Av Pág recorren partidas, controles y detalles disponibles.
- Guardar: Intro sobre Nombre de la partida selecciona el texto entero.
  Escribir, Intro para terminar, bajar a Save e Intro para guardar.
  Escape durante la edición o pérdida de primer plano recupera el nombre anterior.
  Tab termina la edición y avanza; Retroceso borra texto mientras se escribe.
- Cargar: casilla Reset squad positions, botón Load y Cancel. Intro los activa.
- D lee InfoPanel de la selección; F1/numérico 5 repite. Retroceso cierra.
- Las confirmaciones leen mensaje y opciones: flechas e Intro para elegir,
  Retroceso para la cancelación nativa. Se espera a soltar las teclas entre acciones.

No se expone la eliminación de partidas. New Game y Exit siguen fuera del
alcance de la navegación operable del menú de pausa.

## Implementación y límites

`LoadSaveWindow::_CONSTRUCTOR` registra exclusivamente los layouts de guardar
y cargar, prioridad 85, título lbTitle y cierre CancelButton. Import no se
registra. Se reutilizan la propiedad compartida de GameplayInput, el foco
MyGUI y el unlinker; la pausa sigue bajo control nativo.

`SaveLoad::Scan` crea filas lógicas de la tabla y secciones de controles y
detalles. Las columnas y la selección usan siempre el mismo índice público
de MyGUI. Es el orden lógico de inserción, que puede diferir del orden visual
por fecha. No se reconstruyen fechas ni metadatos leyendo las partidas.
La selección emite el cambio nativo, sin doble clic ni carga implícita.
El cursor recuerda widget y fila antes del callback, porque actualizar
InfoPanel puede destruir widgets e invalidar su lista durante esa llamada.

Al editar el nombre se presta temporalmente eventEditSelectAccept al mod;
no se invoca al terminar. Su restauración espera a soltar las teclas para
evitar que el mismo Intro guarde. El filtro de caracteres del juego permanece.
Destruir el editor descarta los delegates prestados sin invocarlos.

Los mensajes registrados tienen perfil Confirmation y barrera de entrada.
El hook de hideMessageBox inhibe la aceptación por OIS mientras una
confirmación accesible está visible; el jugador activa el botón recorrido
mediante su clic nativo. La cancelación nativa y los mensajes fuera de ese
perfil conservan su ruta. Esta protección también alcanza confirmaciones
anteriores, por lo que conviene repetir una del flujo de nueva partida.

No se llama directamente a saveGame/loadGame desde el menú accesible. Los
botones conservan comprobaciones, sobrescritura, carga y asociación de favoritos
del juego y de los hooks existentes. El mod no anuncia éxito por haber pulsado
un botón: el resultado debe comprobarse en el juego y su log.

## Comprobaciones

- Release x64 v100 `/W4 /WX`, sin errores ni avisos.
- 1.131 comprobaciones temporales ejecutan SaveLoad.cpp y funciones reales de
  Cursor con widgets/foco/Kenshi simulados y delegates MyGUI reales: listas
  vacías y múltiples, columnas, límites, callback antiguo/moderno, reconstrucción
  de detalles, fila obsoleta/deshabilitada, sustitución del nombre, Intro mantenido,
  cancelación, Tab, restauración de callbacks y destrucción. Se recorren ambos
  modos e idiomas simulados; no equivalen a ejecutar el lector de traducciones.
- 209 comprobaciones de funciones reales de selección de pantalla, OnKey,
  Back y HideMessageBoxHook con frontera simulada: prioridades, teclas mantenidas,
  activación propia, cancelación, foco y conservación de la ruta nativa ajena.
- Nueve claves de inglés/español y sus parámetros coinciden.
- Instalada con Kenshi cerrado mediante `tools/dev-install.ps1`. DLL y español
  coinciden por SHA-256. Los 202 archivos protegidos registrados antes de instalar
  conservan sus hashes, incluidas partidas de ambas ubicaciones, configuración,
  favoritos y los tres archivos externos. Manifiesto de comprobación local:
  `%TEMP%\wttb-saveload-20260910\installed.json`.

Los archivos de comprobación y la copia previa del log quedan en
`%TEMP%\wttb-saveload-20260910`, fuera del repositorio. No sustituyen la
ejecución en Kenshi ni validan el orden real de los eventos de teclado.

Prueba pendiente: guardar con nombre nuevo, cerrar/reabrir, encontrar esa
partida, cancelar una sobrescritura, comprobar las opciones de carga y cargar
la partida elegida. Verificar voz, retorno de controles, pausa, favoritos,
ambos accesos a Load y una confirmación de nueva partida.

El 11 sep el jugador autoriza incluir todos los cambios pendientes en el commit
tras confirmar el inventario. La sesión revisada de 11:21–11:23 no ejercita
guardar/cargar; se conserva la lista de verificaciones anterior.
