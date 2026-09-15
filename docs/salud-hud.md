# H: etiquetas y valores de salud

## Estado: funcionamiento confirmado (16 sep 2026)

El jugador confirma «Funciona» y solicita el commit de la revisión instalada.
Quedan confirmados de forma general el anuncio de salud y el orden solicitado;
no detalla pruebas separadas de cada personaje, negativos, filas ocultas ni
cargas. Las secciones siguientes conservan el diagnóstico y las verificaciones
anteriores, incluidos los pendientes que había antes de esta confirmación.

## Corrección del 15 sep 2026, pendiente NVDA

La captura del jugador muestra sangre 75, siete partes del cuerpo a 100 y
hambre 184. El log de las 21:58:08 reproduce exactamente el anuncio denunciado:
dos 100 sueltos al principio, pecho y pierna izquierda sin valor, y una coma
vacía en sangre y el indicador `>` en hambre.

`Hunger and health` era la cabecera añadida por el mod, no una medida de hambre
a 100. Los dos valores sueltos procedían de `LifeBar4Value` y `LifeBar7Value`.
El lector genérico agrupaba por bandas de píxeles y secciones; las etiquetas
viven detrás de las barras y los valores en otro panel superpuesto. Ese orden
no conserva las parejas de las filas. La sesión anterior también muestra que
la posición de pecho/estómago puede variar; no se fijan sus nombres por índice.

## Cambio

H empareja la etiqueta renderizada bajo `LifeBarNDatapanel` con el caption de
`LifeBarNValue`, para las nueve filas del layout instalado de Kenshi. Conserva
los nombres y valores del juego, incluidos negativos, miembros y traducciones;
no calcula porcentajes ni presupone máximos. Omite los captions de solo color
y los indicadores `<`/`>` del datapanel. La cabecera pasa a `Health summary`
o `Resumen de salud`, según el idioma configurado del mod.

Las filas ocultas no se leen. Una etiqueta ausente o ambigua, o un valor
ausente/oculto, no toma datos de otra fila: se anuncia que faltan valores si
queda una lectura parcial. Sin datos se conserva el aviso de indisponibilidad.
S conserva el estado general; la selección propia y el canal de voz de H no
cambian. Todos los widgets son préstamos locales a la consulta.

## Comprobación

43 comprobaciones por idioma pasan con el código de H y su lector de etiquetas
extraído directamente de Hud.cpp, Text/L10n reales y widgets/voz simulados.
Incluyen el patrón de valores de la captura, nueve valores distintos para
detectar cruces, negativos, etiquetas/valores ausentes, filas ocultas, etiqueta
ambigua y ausencia de personaje/panel visible. Compiladas con v100 /W4 /WX.
No prueban el árbol MyGUI vivo ni la salida de NVDA. Evidencia temporal:
`build/health-check/`, incluido el log original.

Pendiente confirmar en Kenshi que H dice cada nombre seguido de su valor,
sin números sueltos al principio, y que hambre aparece una vez con su valor
actual. Sin commit hasta la confirmación auditiva del jugador.

## Instalación

Release x64 v100 /W4 /WX compilada sin errores ni avisos e instalada mediante tools/dev-install.ps1. DLL y español coinciden por SHA-256; los ocho archivos de configuración protegidos conservan sus hashes. Pendiente NVDA.

## Revisión: indicador de hambre y orden (15 sep 2026)

El jugador confirma mejora, pero comunica avisos de datos parciales y pide
hambre inmediatamente después de sangre. Log 22:09:07–22:09:34: las ocho filas
de sangre/miembros se leen; LifeBar9 tiene valor 159/160 y dos captions aceptados.
La captura muestra `<!` junto a Hambre. El filtro anterior excluía `<` y `>`,
pero aceptaba `<!` como segunda etiqueta y rechazaba toda la fila.

El filtro de captions del datapanel excluye ahora indicadores compuestos solo
por `<`, `>` y `!`, con espacios. Conserva etiquetas con texto y rechaza una
segunda etiqueta real. El orden hablado es 1, 9, 2–8: sangre, hambre y las siete
partes del cuerpo, con sus nombres nativos. El panel visual no se modifica.

60 comprobaciones por idioma pasan, incluidas las variantes del indicador,
texto ambiguo terminado en exclamación, orden solicitado y casos anteriores.
Restaurar únicamente el filtro previo reproduce el aviso y la pérdida del
hambre en el caso `<!`, aunque el valor 159 está presente. La primera simulación
no incluía esa variante; estas comprobaciones siguen simulando widgets/voz.
Evidencia: build/health-check/session-warning.log y regression.cpp.
Pendiente nueva confirmación auditiva, sin commit.

Revisión compilada Release x64 v100 /W4 /WX sin errores/avisos e instalada por tools/dev-install.ps1. DLL/español coinciden por SHA-256; las ocho configuraciones protegidas conservan hashes respecto a la captura tomada tras cerrar esta sesión. Pendiente NVDA.
