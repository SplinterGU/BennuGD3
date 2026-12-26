# 4. Herramientas y plataformas

| Herramienta | Qué hace |
|---|---|
| `bgd3c` | Compilador: de `.prg` a `.dcb3`, a C o a un paquete para una plataforma |
| `bgd3i` | Intérprete: ejecuta un `.dcb3` (o un `.dcb` de BGD2) |
| `bgd3` | Lanzador: `bgd3 build` y `bgd3 run` |

Después de `./build.sh linux` están en `build/linux-gnu/bin` y encuentran sus bibliotecas a su lado: basta con añadir esa carpeta al `PATH`.

Un programa se ejecuta de dos maneras: interpretado, o traducido a C y compilado, que es más rápido y es lo que llevan los paquetes. Ambas se comportan igual: ver [4.8](#48-interpretado-o-nativo).

## 4.1 bgd3c

```sh
bgd3c hello.prg                  # escribe hello.dcb3
bgd3i hello.dcb3
```

| Opción | Efecto |
|---|---|
| `-o archivo` | Archivo de salida |
| `-t destino` | `dcb` (por defecto), `c` o una plataforma (ver [4.5](#45-paquetes)) |
| `-D nombre=texto` | Define una macro: `-DGREETING=\"hi\"` |
| `-i dir` | Añade una carpeta donde se buscan archivos y módulos |
| `-p`, `--pedantic` | Todas las variables deben declararse (`-Ca` permite la declaración automática) |
| `-v` | Avisa también cuando una conversión implícita pierde decimales |
| `-g` | Conserva la información de depuración (ver [4.6](#46-depuración)) |
| `-q` | Silencioso: solo avisos y errores, sin créditos ni resumen |
| `-z` | DCB comprimido |
| `-f archivo`, `-a` | Guarda dentro del DCB un archivo, o todos los que usa el programa |
| `-s stub` | Crea un ejecutable a partir de un intérprete y el DCB |
| `--libmode`, `-L lib.dcl` | Crea una biblioteca, o usa una |
| `-l idioma` | Configuración regional |
| `-d` | Salida de depuración del compilador |

**Un solo ejecutable.** El *stub* es `bgd3i`; el resultado necesita permiso de ejecución.

```sh
bgd3c -s build/linux-gnu/bin/bgd3i -o hello hello.prg && chmod +x hello
```

Sigue usando las bibliotecas de BGD3: para dárselo a otra persona, crea un [paquete](#45-paquetes).

**Bibliotecas.** Un archivo de funciones y procesos compilado aparte. A `-L` se le da el nombre completo del archivo:

```sh
bgd3c --libmode mylib.prg            # escribe mylib.dcl
bgd3c -L mylib.dcl game.prg
```

## 4.2 bgd3i

```
bgd3i [-d] [-i dir] programa[.dcb3] [argumentos del programa]
```

`-i` añade una carpeta de búsqueda; `-d` muestra mensajes de depuración, más con cada repetición. Los argumentos llegan al programa en `argc` y `argv`.

`bgd3 build game.prg` y `bgd3 run game.dcb3` llaman al compilador y al intérprete.

## 4.3 El C generado

```sh
bgd3c -t c -o hello.c hello.prg
```

El archivo C solo necesita `libbgd3core`; compílalo como cualquier programa de la [parte 3](03-c.md#31-compilar-un-programa). No depende de la plataforma: genéralo una vez y compílalo con el compilador de cada destino.

## 4.4 Un proyecto en C

```sh
bgd3c -t c --project proj --platform linux game.prg
cmake -S proj -B proj/build && cmake --build proj/build
```

| Opción | Efecto |
|---|---|
| `--project dir` | Escribe el C y lo necesario para compilarlo: CMake, Makefile, *scripts* |
| `--platform p` | `linux` (por defecto), `appimage`, `windows`, `macos`, `android`, `switch`, `ps3`, `ps4`, `web`, `all` |
| `--bgdcore dir` | Dónde está `libbgd3core` (un prefijo instalado o una carpeta de compilación) |
| `--data dir` | Carpeta de los recursos, si no es la del `.prg` |

## 4.5 Paquetes

Una sola orden genera lo que distribuyes. Necesita el motor compilado para esa plataforma (`./build.sh <plataforma>`) y, para consolas y Android, su *toolchain*: ver la [parte 0](00-building.md).

```sh
bgd3c -t windows game.prg        # out/windows/game-windows.zip
```

| `-t` | En `out/<plataforma>/` |
|---|---|
| `linux` | Carpeta `game/` (`start.sh`, `lib/`, `data/`) y `game-linux.zip` |
| `appimage` | `game-x86_64.AppImage` |
| `windows` | Carpeta `game/` y `game-windows.zip` |
| `macos` | `game.app` y `game-macos.zip` |
| `android` | `game.apk`; con `--release`, también `game.aab` ([Android](00-building.md#03-android)) |
| `switch` | `game.nro` |
| `ps3` | `game.pkg` y `game.self` |
| `ps4` | `game.pkg` |
| `web` | `index.html` con sus archivos, y `game-web.zip` ([web](00-building.md#08-web)) |

`out/` se crea junto al `.prg` (`--out dir` lo cambia), y el trabajo intermedio queda en `.bgd3c-<plataforma>/`.

**Recursos.** La carpeta nunca se copia entera. Un paquete toma cada cadena del programa que nombra un archivo de su carpeta, más lo que enumera `resources.list` (archivos, carpetas o patrones como `img/*.png`), menos lo que enumera `resources-ignore.list`. **Los nombres que se construyen en ejecución** (`"level" + n + ".png"`) deben estar en `resources.list`. Las rutas son relativas al programa y no pueden salir de su carpeta.

**package.ini.** Nombre, versión e iconos del paquete, en la carpeta del juego (`<juego>.package.ini` si tiene varios programas). En consolas y Android se crea la primera vez; los valores vacíos toman el predeterminado.

| Claves | Para |
|---|---|
| `title`, `author`, `version` | Todas |
| `android_package`, `android_version_code`, `android_icon`, `android_abis`, `android_keystore`, `android_keyalias`, `android_admob_app_id` | Android |
| `switch_icon` | Switch |
| `ps3_title_id`, `ps3_content_id`, `ps3_version`, `ps3_icon`, `ps3_background`, `ps3_pkg` | PS3 |
| `ps4_title_id`, `ps4_version`, `ps4_icon` | PS4 |

Pon tu propio `android_package` y tus identificadores de título antes de publicar, y no los cambies después.

**Plataformas.** PS4 no tiene intérprete: solo paquetes. Los anuncios y las compras son para Android; Steam, para Linux, Windows y macOS.

Una clave vacía toma: `title` el nombre del programa, `version` 1.0, `android_package` `com.bgd3.<juego>`, `android_version_code` 1, `android_abis` `arm64-v8a,armeabi-v7a,x86_64`, `android_admob_app_id` el de prueba de Google, y `android_icon` el icono de la plantilla (PNG de 512x512).

**Notas por plataforma.** Un paquete de Linux o un AppImage piden una glibc igual o más nueva que la del equipo que los compiló: para distribuciones antiguas, compila en un contenedor con una Debian estable. Un AppImage se ejecuta en `~/.local/share/<nombre>/`, con enlaces a los recursos, y ahí quedan las partidas; un programa no puede reescribir un archivo que venga en el paquete. Una `.app` creada en un Mac lleva las bibliotecas de Homebrew que usa y va firmada solo para uso local; distribuirla con Developer ID y notarización es un paso aparte.

## 4.6 Depuración

`say` escribe en la terminal (en Android, `adb logcat -s bgd3`; en los paquetes de Windows pon `BGD_CONSOLE=1` al empaquetar para conservar la consola). `onerror` atrapa los errores de ejecución (ver la [parte 1](01-language.md)).

**Depurador.** Solo en programas interpretados. Importa `libmod_debug`, compila con `-g` y ejecuta:

```
import "libmod_debug";
```

| Teclas | Acción |
|---|---|
| Alt izquierdo + C | Abrir y cerrar la consola |
| Alt izquierdo + X | Salir del programa |
| F1 | Ayuda |
| F5, F7, F8, F10, F11 | Continuar, avanzar una instrucción, saltar por encima, siguiente *frame*, siguiente proceso |
| F2, Mayús + F2 | Listar los procesos |

En la consola: `INSTANCES`, `GLOBALS`, `LOCALS p`, `PRIVATES p`, `PUBLICS p`, `BREAK p`, `DELETE p`, `SHOW expresión`, `KILL p`, `SLEEP p`, `WAKEUP p`, `FREEZE p`, `RUN p`. `trace(n)` fija desde el programa el nivel de los mensajes de `-d`; en C no hace nada.

## 4.7 Módulos propios

Un módulo añade funciones escritas en C, que pueden usar otra biblioteca. Tiene dos partes que dan el mismo resultado:

| Parte | La usa |
|---|---|
| Una biblioteca compartida `libmod3_nombre`, con la tabla de sus funciones | `bgd3i` |
| Un archivo `libmod_nombre.bgdn`, que dice cómo traducir cada llamada y qué hay que compilar y enlazar | `bgd3c -t c` y los paquetes |

El programa dice `import "libmod_nombre";`. [Módulos propios](04-modules.md) explica cómo escribir uno, con un ejemplo completo.

## 4.8 Interpretado o nativo

El mismo `.prg` puede ejecutarlo `bgd3i`, o traducirse a C y compilarse (**nativo**). Hay un solo compilador: ambos parten del mismo código intermedio, así que la sintaxis, los tipos, los errores y el comportamiento son los mismos.

| | Interpretado | Nativo |
|---|---|---|
| Cómo | `bgd3c game.prg`, `bgd3i game.dcb3` | `bgd3c -t c`, o un paquete con `-t <plataforma>` |
| Hace falta | Las herramientas de BGD3 | Además un compilador de C, o la *toolchain* de la plataforma |
| Qué se ejecuta | El `.dcb3`, sobre `bgd3i` y las bibliotecas de los módulos | Un programa que solo enlaza `libbgd3core` |
| Velocidad | Más lento | Más rápido |
| Depurador (`libmod_debug`) | Sí | No |
| Crear una biblioteca (`--libmode`) | Sí | No; un programa que usa una (`-L`) sí se puede traducir |
| Módulos propios | La biblioteca compartida | El archivo `.bgdn` |
| Archivos `.dcb` de BGD2 | Los ejecuta | No: necesita las fuentes |
| PS4 | No | Sí |
| Web | No | Sí |

Trabaja interpretado, que se prueba antes y se puede depurar, y distribuye paquetes, que son nativos.
