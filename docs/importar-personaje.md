# Importar personaje desde el editor inicial

17 sep 2026. Funcionamiento confirmado por el jugador; commit autorizado.

## Evidencia

Las capturas del jugador muestran la ventana Importar personaje con archivos
.bod2, ruta, flecha de carpeta superior e Importar/Cancelar. El log de las
00:02:53 reconoce screen.character_file, pero solo enumera CurrentFolder,
ButtonOpenSave y ButtonCancel. A las 00:03:59, Cancelar devuelve el lector al
editor. El hook y la prioridad de la ventana ya estaban implementados.

El layout original Kenshi_OpenSaveFileDialog.layout contiene ListFiles (ListBox)
y ButtonUp (Button), sin captions. Widgets::Walk descarta un control cuando su
texto primario coincide con el texto heredado vacío; una lista sin selección
también queda sin texto primario. OwnsItsChildren impide recorrer sus filas como
widgets independientes. El estado «sin selección» por sí solo no evita el filtro.

## Cambio y controles

Widgets asigna etiquetas L10n a Archivos, Carpeta actual, Carpeta superior y
Nombre de archivo. Se exige la combinación ListFiles/CurrentFolder/ButtonOpenSave
y el tipo del control; no se modifica el filtro general ni se etiquetan flechas
de otras pantallas. La ruta actual y el nombre editable conservan su caption.
El campo de nombre solo aparece si Kenshi lo hace visible, también en exportar.
Seis claves en inglés y español; lista vacía y recuento sin selección explícitos.

Arriba/abajo recorren controles. En Archivos, izquierda/derecha seleccionan
una entrada, la desplazan a la vista y notifican eventListChangePosition una vez.
La voz lee el nombre nativo y posición. Intro conserva eventListSelectAccept:
Kenshi decide cómo aceptar archivos y directorios. El botón Importar conserva
su callback nativo. Carpeta superior usa el botón original; Retroceso usa Cancelar.
No se cambia la selección al abrir, ni se importa al recorrer con izquierda/derecha.

Se reutilizan visibilidad, prioridad, relectura, IUnlinkWidget y retorno al editor
de Cursor. No se añaden hooks ni se leen offsets nuevos del SDK, ni se escriben
archivos .bod2 desde el mod. El desplazamiento visual se aplica a los ListBox
que ya admitían navegación, antes de sus callbacks que pueden cambiar la UI.

## Comprobaciones y alcance de la confirmación

Seis claves bilingües y sus parámetros coinciden. Revisión del layout instalado,
de la condición que omitía los controles y del despacho existente de eventos.
Estas comprobaciones no ejecutan la importación ni prueban widgets reales.

Escenarios propuestos (la confirmación no acredita cada uno por separado): abrir Importar desde el editor; llegar a Archivos sin selección previa;
recorrer ambos sentidos y el final de una lista larga; aceptar una carpeta y
subir; importar un .bod2 y comprobar el regreso al editor; cancelar con Retroceso;
reabrir y probar una carpeta vacía. Comprobar que seleccionar no importa todavía,
que el resaltado acompaña a la voz y que una pulsación no confirma dos veces.
Exportar comparte el diálogo y requiere comprobar que el nombre editable conserva
su contenido. La confirmación de importación no verifica por separado exportar.

## Compilación e instalación

Release x64 v100 /W4 /WX: cero errores y cero avisos. Log:
build/character-import-build.log. Instalada mediante tools/dev-install.ps1.
DLL y español coinciden por SHA-256; 22 archivos de configuración y favoritos
conservan sus hashes. Los seis controles esperados coinciden en nombre y tipo
con el layout instalado. El jugador confirma funcionamiento y autoriza el commit.

## Prueba de Nikki, 17 sep 2026

Log 00:26:02: seis controles, lista con 14 entradas sin selección. A las
00:26:23 se acepta Files y a las 00:26:42 el botón Importar; ambos vuelven
al editor. Al reabrir a las 00:26:32, EditFileName contiene la ruta de Nikki.bod2.
La captura conserva el nombre Puhat. Los 15 valores corporales contrastados
con Nikki.bod2 coinciden: altura 96, figura 99, postura 20, hombros 59/103,
cuello 46, piernas 106, brazos 109, manos 93, pecho 84/89/72/110, estómago 112
y cintura 109. Esto acredita la aplicación de esos datos de apariencia; no
verifica por separado pelo/cabeza ni todos los campos del archivo. El jugador
confirma después que funciona. No hay todavía confirmación hablada específica
del resultado de importar: se conserva el retorno normal del lector al editor.
