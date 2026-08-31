# P0-3 — El primer mod: decir el nombre y la versión

> Entregable: al arrancar Kenshi, NVDA dice **«Walking Through the Black, version 0.1.0»**.
> Nada más. Complemento de [`pasos-iniciales.md`](pasos-iniciales.md) §8.

---

## 1. Por qué este es el primer paso, y por qué no es un juguete

Una frase parece poco entregable. Es, en realidad, el hito que más incógnitas cierra
de una vez: recorre **la cadena entera** de `pasos-iniciales.md` §2, de punta a punta.

| Si se oye la frase, queda probado que… | …y con ello se cierra |
|---|---|
| Ogre carga RE_Kenshi en Kenshi **1.0.68** | El riesgo nº 1 (P0-2) |
| RE_Kenshi encuentra y carga **nuestro** DLL desde `mods\` | El §3.2: la forma de instalación |
| El toolset `v100` produce un binario que el juego acepta | El riesgo nº 4 |
| Tolk carga **dentro** del proceso del juego y habla | El §2.1: **no hace falta `play.bat`** |

Ese último es el que decide la arquitectura del instalador. Hasta que se oiga la
frase, el `.bat` no se puede escribir sin condicionales.

Y no es andamiaje que se tira: **el anuncio se queda**. Es la única forma que tiene un
jugador ciego de saber que el mod cargó, y de saber **qué versión** está oyendo cuando
reporta un fallo. En Battle Brothers la compañera anuncia su versión al arrancar por
exactamente esta razón.

---

## 2. Requisitos previos, en orden

### 2.1 El toolset `v100` — y por qué este paso salió adelante sin él

> **Resuelto de otra manera (1 sep 2026).** Este apartado planteaba `v100` como el
> único requisito que faltaba. Resultó ser a la vez peor y menos urgente de lo que
> parecía: **no se puede instalar** —Microsoft ya no distribuye VS 2010 ni el SDK
> 7.1— y **no hacía falta**, porque el plugin no enlaza nada de KenshiLib. El único
> platform toolset de esta máquina es **`v145`** (ver la corrección en
> `pasos-iniciales.md` §1.1), y con él el DLL exporta `?startPlugin@@YAXXZ` byte por
> byte, que es todo lo que el cargador de RE_Kenshi mira. Sigue siendo obligatorio el
> día que se toquen hooks, MyGUI o estructuras del juego: eso es la Fase 1, y es el
> riesgo nº 4 del documento principal.

Lo que decía el plan original: VS Community 2026 con el workload de
C++ está instalado. **Falta `v100`**, el compilador
VC++ 2010 x64, que KenshiLib exige sin alternativa.

La vía que la guía de [`weisspure`](https://github.com/weisspure/re_kenshi-working-solution)
da por probada: del ISO de **Visual Studio 2010**, instalar **solo**
`Visual C++ → X64 Compilers and Tools`. No hace falta el IDE de 2010 ni nada más.

> **Incógnita a resolver aquí mismo:** que **VS 2026 (v18) siga ofreciendo `v100`** en
> el desplegable *Platform Toolset*. Microsoft va retirando toolsets antiguos, y esta
> combinación (VS 2026 + v100) no está probada por nadie que sepamos — la guía habla de
> «Visual Studio 2019 or newer». Se sabe en cuanto se abre el desplegable.
>
> Si `v100` no aparece: (a) compilar por línea de órdenes con MSBuild apuntando al
> toolset de 2010, o (b) instalar VS 2019 como IDE de compilación y dejar VS 2026 para
> editar. Ninguna de las dos invalida el proyecto; solo cuestan una tarde.

### 2.2 Dependencias, con la trampa de Git LFS

```bash
git clone https://github.com/BFrizzleFoShizzle/KenshiLib_Examples
git clone https://github.com/BFrizzleFoShizzle/KenshiLib_Examples_deps
cd KenshiLib_Examples_deps && git lfs pull
```

**`git lfs pull` no es opcional.** `KenshiLib.lib` viaja por LFS: sin él, en disco
queda un puntero de texto de 0 KB y el enlazador falla con un error de «librería
corrupta» que **no menciona LFS** por ningún lado. Git LFS 3.7.1 ya está instalado
aquí. Comprobación de un vistazo: si al abrir `KenshiLib.lib` con el bloc de notas se
lee `version https://git-lfs.github.com/spec/v1`, no está descargado.

Después:

- **Extraer Boost bien.** Deben existir *ambos*: `boost_1_60_0\boost\unordered_map.hpp`
  y `boost_1_60_0\stage\lib\libboost_thread-vc100-mt-1_60.lib`. El `stage\lib` hace
  falta para enlazar, no solo las cabeceras. Cuidado con el anidado accidental
  `boost_1_60_0\boost\boost\...` que dejan algunos descompresores.
- **Ejecutar el `.bat` de setup** que viene con los deps: fija `KENSHILIB_DIR` y
  `BOOST_INCLUDE_PATH`. Sin él, VS enseña las variables pero no resuelve nada.
  Cerrar y reabrir VS después. `BOOST_INCLUDE_PATH` apunta a la **raíz** de Boost,
  no a la subcarpeta `boost`.

### 2.3 RE_Kenshi instalado (P0-2)

Este paso depende de P0-2, que va antes: RE_Kenshi v0.3.5 instalado y el juego
arrancando con su versión visible en el menú principal. Sin él **nada carga nuestro
DLL**; `dev-install.ps1` lo detecta y avisa en vez de dejar un silencio inexplicable.

Descarga verificada el 1 sep 2026 en `plugin\RE_Kenshi_v0.3.5.zip` (gitignorada):

```
origen  https://github.com/BFrizzleFoShizzle/RE_Kenshi/releases/download/v0.3.5/RE_Kenshi_v0.3.5.zip
bytes   11.862.588
SHA-256 291BBE13F83AB849A5227400E715CAB574B088C688856457A4B69A9AFC089260
```

Contiene `RE_Kenshi_v0.3.5.exe` (instalador NSIS, **sin firmar**), `Readme.txt` y las
licencias (GPLv3 + terceros).

**Hay que usar el instalador, no copiar archivos**, y la razón está en su `Readme.txt`:
en 1.0.68 «a downgraded version of Kenshi will automatically be created during
RE_Kenshi's installation». Genera un `RE_Kenshi\Kenshi_x64.exe` de 1.0.65 **sin tocar
el `kenshi_x64.exe` original**, que sigue siendo 1.0.68; el paquete *loose* no trae ese
ejecutable generado. Ver `pasos-iniciales.md` §4.4.

Al ejecutarlo, **anotar dos cosas** que necesita el instalador de release: si el
asistente es legible con NVDA, y si admite `/S` con ruta de destino.

Instalado y verificado el 1 sep 2026 con las opciones por defecto (sin compresión de
heightmap, con accesos directos). Dejó `Plugin=RE_Kenshi` **antes** de
`Plugin=RenderSystem_Direct3D11_x64`, tal como manda su README, las tres DLL en la raíz
y la carpeta `RE_Kenshi\`.

Nota lateral útil para el §4.1 del contrato: en esta máquina la carpeta de Steam es
**escribible sin elevación** (Steam relaja las ACL), así que `mods\` y `data\mods.cfg`
se tocan sin UAC. La auto-elevación del `.bat` se queda igualmente: no todas las
instalaciones serán así.

---

## 3. Validar el ejemplo antes de escribir nada propio

La guía de weisspure lo dice y conviene obedecer: **no empezar creando el proyecto
propio.** Primero compilar `HelloWorld` de `KenshiLib_Examples`, instalarlo en
`mods\HelloWorld\` y ver su mensaje en el log de RE_Kenshi. Eso separa «mi código está
mal» de «mi entorno está mal», que es la distinción cara.

Ajustes de proyecto que la guía marca como los que fallan (*Properties → Configuration
Properties → General*):

- **Configuration Type** = `Dynamic Library (.dll)`
- **Platform Toolset** = `v100`
- **Character Set** = `Use Unicode Character Set`
- **Configuration** = `Release` · **Platform** = `x64` (Debug está roto en este stack)

*VC++ Directories → Include Directories*:
`$(KENSHILIB_DEPS_DIR);$(KENSHILIB_DIR)/Include;$(BOOST_INCLUDE_PATH);$(IncludePath)`

*VC++ Directories → Library Directories*:
`$(BOOST_ROOT)/stage/lib;$(KENSHILIB_DIR)/Libraries/;$(LibraryPath)`

---

## 4. El mod

### 4.1 Qué se instala

```
[Kenshi]\mods\WalkingThroughTheBlack\
    WalkingThroughTheBlack.mod    ← 46 bytes, cabecera FCS vacía
    RE_Kenshi.json                ← {"Plugins":["WalkingThroughTheBlack.dll"]}
    WalkingThroughTheBlack.dll    ← nuestro código
    Tolk.dll                      ← de plugin\, x64
    nvdaControllerClient64.dll    ← de plugin\, x64
```

Las dos DLL de voz van **dentro de nuestra carpeta de mod**, no en la raíz del juego.
Ensuciar la raíz sería tocar el juego para nada, y además haría la desinstalación menos
limpia. Tiene un coste, y es el §4.3.

### 4.2 Estructura en el repo

```
src/WalkingThroughTheBlack/
    WalkingThroughTheBlack.vcxproj
    Plugin.cpp          ← startPlugin()
    Speech.h / .cpp     ← Tolk, los dos canales y el hilo de voz (P0-4)
    Text.h / .cpp       ← clean() central + UTF-8 (P0-4)
    L10n.h / .cpp       ← todo lo que el mod dice, traducible (P0-4)
    Config.h / .cpp     ← lo afinable, en un .cfg (P0-4)
    KeyValues.h / .cpp  ← el lector de "clave = valor" que usan los dos (P0-4)
    Log.h / .cpp        ← el log propio, la única prueba cuando no se oye nada
    Paths.h / .cpp      ← nuestra carpeta, nunca el directorio de trabajo
    Version.h           ← WTTB_VERSION, fuente única de la versión
mod/
    WalkingThroughTheBlack.mod
    WalkingThroughTheBlack.cfg   ← ajustes del jugador (P0-4)
    lang/es.lang                 ← traducción de ejemplo (P0-4)
    RE_Kenshi.json
```

`Version.h` es **la** fuente de la versión. Todo lo demás (lo que se dice, el
manifiesto de instalación, el nombre del zip de release) se deriva de ahí, y el script
de release avisa si algo se desincroniza — el patrón de `build-release.ps1` de Battle
Brothers, donde la versión vive en un solo sitio.

### 4.3 Cargar Tolk: la parte con trampa

Tolk se carga con `LoadLibrary`/`GetProcAddress` sobre su **API en C**
(`Tolk_Load`, `Tolk_Output`, `Tolk_Unload`), nunca la de C++: así el ABI del toolset de
2010 deja de importar.

La trampa está un nivel más abajo. Internamente, `Tolk_Load()` hace
`LoadLibrary("nvdaControllerClient64.dll")` **con el nombre pelado**. La búsqueda
estándar de Windows mira primero la carpeta del ejecutable — que es la raíz de Kenshi,
no la nuestra. Ahí no está, y Tolk se queda sin NVDA en silencio, sin error.

Solución propuesta, en este orden:

1. Obtener la ruta de **nuestro propio módulo** con `GetModuleHandleExW`
   (`GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS` sobre una función nuestra) +
   `GetModuleFileNameW`, y quedarnos con su carpeta. Nunca asumir el directorio de
   trabajo: no controlamos cuál es.
2. **Precargar** `nvdaControllerClient64.dll` por **ruta absoluta**. Cuando después
   Tolk pida el nombre pelado, el cargador de Windows encuentra el módulo ya cargado
   por su nombre base y devuelve el mismo handle.
3. Cargar `Tolk.dll`, también por ruta absoluta.
4. `Tolk_Load()`, y comprobar con `Tolk_DetectScreenReader()` qué lector hay.

> **Verificar empíricamente el punto 2.** Es el comportamiento documentado del cargador
> (un `LoadLibrary` sin ruta reutiliza un módulo ya cargado con ese nombre base), pero
> no lo hemos probado en este proceso. Si no funciona, el plan B es
> `SetDllDirectoryW(<nuestra carpeta>)` justo antes de `Tolk_Load()` y restaurarlo a
> `NULL` inmediatamente después — funciona seguro, pero toca estado global del proceso
> durante un instante, así que es la segunda opción, no la primera.

Y la trampa ya pagada en Battle Brothers, que aquí aplica igual:
`Tolk_DetectScreenReader` devuelve memoria **propiedad de Tolk**. Se lee copiándola,
jamás se libera ni se deja que un envoltorio la libere. En C++ esto significa tratarla
como `const wchar_t*` prestado.

Todo esto vive detrás de un `Speech` único que **nunca lanza y nunca tira el proceso**:
si algo de lo anterior falla, `Speech` degrada a silencio y lo registra en el log.
Estamos dentro del juego; un fallo nuestro es un crash del juego con la partida sin
guardar.

### 4.4 Hablar dos veces, por dos razones distintas

**Paso A — desde `startPlugin()`.** Lo mínimo que puede funcionar:

```cpp
#include <Debug.h>
#include "Speech.h"
#include "Version.h"

__declspec(dllexport) void startPlugin()
{
    DebugLog("Walking Through the Black " WTTB_VERSION " loaded");
    Speech::init();
    Speech::say("Walking Through the Black, version " WTTB_VERSION);
}
```

**`DebugLog` va siempre, y va primero.** Es la única señal disponible cuando no se oye
nada, y es la que distingue «el DLL no cargó» de «el DLL cargó pero Tolk está mudo».
Es texto en el log de RE_Kenshi: legible con lector, sin depender de la voz. Esa
distinción es el 90 % de la depuración de este paso.

**Paso B — si el paso A no se oye.** `startPlugin()` corre en la carga de plugins de
Ogre, muy temprano: es plausible que el lector aún no esté listo o que la frase se
pierda. Entonces se mueve el anuncio a un hook del constructor de `TitleScreen`, que es
el patrón del ejemplo *Kill Button*, y se dice al aparecer el menú principal.

El paso B no es solo un remedio: prueba de paso que **`KenshiLib::AddHook` funciona**,
que es la pieza de la que dependen todas las fases siguientes. Si el paso A se oye,
merece la pena hacer el B igualmente como P0-3b — pero después, no antes.

### 4.5 La única cadena hardcodeada permitida

La convención dice que **ningún string hablado se hardcodea**: va a `L10n` con inglés
por defecto. Aquí `L10n` todavía no existe, y montarlo entero para una frase es la
manera clásica de no terminar nunca el primer paso.

Excepción explícita y acotada: **esta frase, y solo esta**, puede vivir en el código
con un `TODO` que la mueva a `L10n` en cuanto `L10n` exista (P0-4). Ninguna otra
después de ella.

> **Cerrado en P0-4 (1 sep 2026).** `L10n` existe y la excepción ha caducado: la frase
> es la clave `plugin.loaded` (`"{0}, version {1}"`), y en el código no queda ningún
> string hablado. La deuda duró exactamente lo que dijo que iba a durar, que es la
> única razón por la que este tipo de excepción es aceptable.

---

## 5. `dev_install.bat`, versión mínima

Para iterar sin tocar la carpeta del juego a mano. Lo mínimo que hace falta ahora:

1. Verificar que existe `kenshi_x64.exe` en la ruta esperada; si no, salir sin tocar nada.
2. Crear `mods\WalkingThroughTheBlack\`.
3. Copiar el `.dll` de `build\x64\Release\`, el `.mod`, el `.cfg`, `lang\es.lang` y el
   `RE_Kenshi.json` de `mod\`, y `Tolk.dll` + `nvdaControllerClient64.dll` de `plugin\`.
4. Añadir `WalkingThroughTheBlack.mod` al final de `data\mods.cfg` si no está, con
   copia previa a `mods.cfg.wttb.bak`.

Con P0-4 apareció una regla más, y no es de desarrollo sino de respeto: el `.cfg` es
**del jugador**. Si ya existe uno en la carpeta del juego, no se pisa — ni al
reinstalar en release ni al iterar aquí. `dev-install.ps1` lo marca `KeepExisting`.

La línea de `Plugins_x64.cfg` la pone RE_Kenshi en P0-2; aquí no se toca.
La versión completa del contrato, con manifiesto e idempotencia, es
`pasos-iniciales.md` §4, y se escribe en P0-5 — no ahora.

Iterar = recompilar en Release x64 → `dev_install.bat` → arrancar Kenshi.

---

## 6. Criterio de aceptación — ✅ CUMPLIDO (1 sep 2026)

1. ~~`HelloWorld` compila con `v100`~~ — **no hizo falta**: al no enlazar KenshiLib, el
   plugin se compiló con **v145** (el único toolset de esta máquina) y RE_Kenshi lo
   cargó igual. Ver §2.1 aquí y `pasos-iniciales.md` §1.1.
2. ✅ `WalkingThroughTheBlack.dll` compila (0 warnings, `Level4` + *warnings as
   errors*) y `dev_install.bat` lo deja en `mods\`.
3. ✅ El log trae `Walking Through the Black 0.1.0 loaded.`
4. ✅ `Tolk_DetectScreenReader()` devuelve **NVDA**.
5. ✅ **Con NVDA en marcha, al arrancar Kenshi se oye la frase.** Verificado de oído
   por el usuario.
6. **Pendiente**: comprobar que quitando el mod de `mods.cfg` no se oye nada. Es la
   prueba negativa, y sin ella lo único demostrado es que algo habla — no que hable
   *por nosotros*. Cuesta un arranque; se hace con `dev_uninstall.bat`.

El 5 era el único que contaba como «hecho», y está hecho.

### Lo que costó, para no repetirlo

**Primer arranque: silencio, pero la cadena ya funcionaba.** El log mostraba carga,
Tolk y NVDA detectado — los tres en 31 ms. Lo que faltaba era saber qué devolvía
`Tolk_Output`, que no se registraba. Sin ese dato no se distingue «Tolk se negó» de
«Tolk habló y algo se lo tragó», y costó un arranque de prueba entero.
**Regla: registrar el valor de retorno de toda llamada a la capa de voz, siempre.**

**El diagnóstico real era el momento, no el mecanismo.** RE_Kenshi llama a
`startPlugin` desde `Plugins::Postload()`, que recorre `ou->activeMods`: eso ocurre
**después** del launcher, justo cuando el lector está anunciando la ventana del juego.
La frase salía (`Tolk_Output` devolvía `true` ya en el primer intento) pero se perdía
en ese hueco. Con un anuncio a t+3 s desde un hilo se oye limpio.

**Anunciar tres veces fue instrumental, no el diseño.** Se dejó una sola vez en cuanto
quedó claro cuál era el momento bueno; los reintentos solo se disparaban si Tolk
devolvía `false`. Que te repitan lo mismo tres veces es, en sí, un problema de
accesibilidad.

> **Y en P0-4 se cayeron también esos reintentos.** Nunca llegaron a dispararse: el
> caso que cubrían («Tolk devuelve `false`») no ocurrió ni una vez, y con `Say()`
> asíncrona el bucle era además inalcanzable —si `Speech::Init` falla, el plugin ya ha
> vuelto—. La regla que sí sobrevive intacta es la otra: **registrar siempre lo que
> devuelve Tolk**, ahora desde el hilo de voz y con la etiqueta del sitio que habló.

---

## 7. Fuera de alcance en este paso

Nada de MyGUI, nada de leer widgets, nada de teclas, nada de eventos de juego, nada de
`L10n`, nada del instalador de release. Todo eso tiene su sitio en el roadmap y
adelantarlo aquí solo retrasa la respuesta a la única pregunta que este paso existe
para contestar: **¿habla el juego?**

Contestada que fue —sí—, `L10n` y la capa de voz completa entraron acto seguido en
P0-4 (`pasos-iniciales.md` §8). Lo demás de esta lista sigue fuera: MyGUI, widgets,
teclas y eventos son la Fase 1, y el instalador de release es P0-5.
