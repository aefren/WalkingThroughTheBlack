# Traslado a la mochila: falso aviso de inventario modificado

21 sep 2026. Funcionamiento confirmado por el jugador; commit autorizado.

El log de las 07:50:47 y 07:51:00 rechaza mover una unidad de Material de
Construcción de Manko san a la Mochila de Madera
`34905-3103149312-0-0-46`: `rejected destination ownership`. Reabrir el
inventario reproduce el rechazo. El lector enumera la mochila en
`backpack_attach` y tres pilas en `backpack_content`; la captura aportada muestra
ambas ventanas. La operación se interrumpe antes de retirar el objeto de origen.

`Pack::ExecuteChoice` comprobaba la mochila con `Inventory::hasItem(Item*)`.
En Steam 1.0.65 (RVA 0x7453F0), esa función exige primero el indicador de ítem
`isInInventory` y después busca en la lista agregada del inventario. No equivale
a consultar las secciones que usa el lector. `InventorySection::hasItem(Item*)`
(RVA 0x746210) compara el puntero con los elementos actuales de la sección.
El log no distingue cuál de las dos condiciones agregadas falló.

Ahora `CarriesContainer` recorre las secciones nativas actuales del personaje
y comprueba presencia mediante el getter de cada sección. Se aplica al contenedor
de origen y de destino. No recurre a contenidos anidados ni acepta filas guardadas
al abrir el lector. Registra el identificador de la mochila y la sección donde
la encuentra. Se conservan las comprobaciones de personaje seleccionado, objeto
de origen, compatibilidad, capacidad y la operación de traslado existente.

La frontera simulada extrae el helper real de Pack.cpp y comprueba siete casos:
mochila equipada pese al rechazo agregado, inventario nulo, mochila nula,
mochila ajena, mochila retirada, mochila llevada en main e inventario vacío.
Pasan con v100 `/W4 /WX`; sustituir el helper por la guarda anterior reproduce
el rechazo de la mochila equipada (salida 1). No ejecutan el traslado nativo
ni validan NVDA.
Evidencia local: `build/backpack-membership-check/` y
`build/inventory-range-native/_hasItem_Inventory*.txt`.

Release x64 v100 `/W4 /WX` compilada sin errores ni avisos; registro en
`build/backpack-membership-build.log`. La DLL compilada y la instalada coinciden:
SHA-256 `09E056419F0631755AED5B52C90B1913FD204EAB1DED68D7D322FCDE6A71356A`.

El jugador confirma que funciona bien. El log 08:05:37–08:05:52 acredita dos
traslados de Material de Construcción desde el inventario principal a la mochila.
En ambos, `CarriesContainer` encuentra la misma mochila en `backpack_attach`, no
aparece el rechazo y se anuncia el éxito. La pila de la mochila pasa de 2 a 3 a
las 08:05:40 y de 3 a 4 a las 08:05:45; el inventario principal baja de cuatro
filas a tres y después a dos. Todos los `Tolk_Output` de Pack devuelven `true`.
No hay excepciones ni fallos de Pack durante la sesión.

Esta prueba no contiene un traslado desde la mochila hacia el inventario
principal ni valida por separado la comprobación de un contenedor de origen.
