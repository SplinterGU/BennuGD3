# PROYECTO_C - `bgd3c -t c --project`: del .prg a un proyecto compilable

`bgd3c -t c prog.prg` escribe `prog.c`. Con `--project <carpeta>` escribe además todo lo necesario para compilarlo
(CMake, Makefile, scripts por plataforma) y volcar en él lo que piden los módulos de terceros
(`MODULOS_USUARIO.md`). El C generado solo enlaza **libbgd3core** (+ `-lm`).

```
bgd3c -t c --project out/ --platform linux prog.prg
cd out && cmake -S . -B build && cmake --build build
```

## Opciones

| opción | efecto |
|---|---|
| `--project <dir>` | genera el proyecto en `<dir>` (implica `-t c`); el .c va a `<dir>/<base>.c` |
| `--platform <p>` | `linux` (por defecto), `appimage`, `windows`, `macos`, `android`, `switch`, `ps3`, `ps4`, `web`, `all` |
| `--bgdcore <raíz>` | dónde está libbgd3core: un prefijo de instalación (`include/bgdcore/native.h` + `lib`/`bin`) o una carpeta de build de BGD3 (`bgdcore/include/bgdcore/config.h`); sin ella se busca junto a bgd3c |
| `--data <dir>` | copia esa carpeta junto al ejecutable (CMake: variable `ASSETS_DIR`) |

Sin `--project`, bgd3c avisa si el programa usa módulos con directivas de construcción (`@source`, `@lib`...).

## Qué se genera

`<base>.c`, `CMakeLists.txt`, `Makefile`, `README-build.txt` (incluye la línea de gcc para compilar a mano) y, según la plataforma:
`build-linux.sh`, `build-appimage.sh`, `package.sh` (arma el distribuible), `build-windows.sh` + `cmake/toolchain-mingw-w64-{x86_64,i686}.cmake`, `build-macos.sh`, `build-android.sh` + `android/README.txt`,
`build-switch.sh`, `build-ps3.sh`, `build-ps4.sh`. Las plantillas (`@NOMBRE@`) viven en `bgdapps/bgdc/templates/` y se copian a `<bin>/templates/`
(`BGDC_TEMPLATES=<dir>` las sustituye).

Variables de CMake: `BGDCORE_ROOT` (prefijo o build), `BGDCORE_INCLUDE_DIRS`, `BGDCORE_LIBRARY` (fichero o nombre),
`BGDCORE_STATIC`, `BGDCORE_EXTRA_LIBS` (dependencias de una libbgd3core estática), `BGDCORE_SDL_INCLUDE_DIRS`, `ASSETS_DIR`.
El .c incluye `<bgdcore/config.h>`: hacen falta las cabeceras de las fuentes **y** la carpeta de build con `config.h`.

## Variables de los scripts

Variables de los scripts: `BGDCORE_ROOT_<PLAT>` (obligatoria; en Android, la carpeta de un triplete, p. ej.
`build/aarch64-linux-android`), `ARCHS` (ABI de Android), `OSXCROSS` (macOS desde Linux), `SDL_GPU_LIBRARY_SWITCH` (la
`libSDL2_gpu.a` de Switch), `SWITCH_EXTRA_LIBS` y `PS3_EXTRA_LIBS` (sustituyen la lista completa de bibliotecas). Si un script
falló al configurar, usar una carpeta de proyecto nueva: CMake guarda lo anterior.

El proyecto se puede mover o copiar: antes de compilar, `fresh.sh` quita la caché de CMake si apunta a otra carpeta. Con una
`libbgd3core` traída de otra máquina se usan las cabeceras de SDL2 de este equipo; las de SDL_gpu viajan en
`bgdcore/include/bgdcore/sdl_gpu/`.

## Android

`bgd3c -t android juego.prg` (depuración) o `--release` (APK y AAB firmados): todo el proceso en `ANDROID.md`.

## Recursos

Las rutas de un programa son relativas a su carpeta y no deben salir de ella (nada de `../`). El `main` generado llama a `bgc_app_start( argv[0] )`:
en Switch monta `romfs`, en PS3 toma la carpeta del `.self` como base y en el resto vale el directorio de trabajo.

**Nunca se copia la carpeta entera.** `bgd3c --project` escribe `resources-auto.list` (carpeta de origen: `--data`, o la del `.prg`):

1. toda cadena del programa que sea un fichero de esa carpeta;
2. más lo de `resources.list`, para los nombres formados en ejecución (`"res/" + nombre`): fichero, carpeta o patrón (`*`, `?`, `[abc]`, `**`);
3. menos lo de `resources-ignore.list` (mismo formato; un patrón sin `/` vale en cualquier carpeta, p. ej. `*.psd`). `#` comenta.

CMake reúne esos ficheros en `bgd_data/` y van junto al ejecutable, o dentro del `.nro`. Si cambian los nombres, hay que volver a generar el proyecto;
los ficheros que se quiten de la lista siguen en un directorio de compilación ya usado hasta compilar en uno nuevo.
`package_all.py` usa la misma lista.

## Paquetes de consola

Salen de `cmake --build` (o de `build-switch.sh` / `build-ps3.sh`), sin scripts aparte: Switch `.nro`; PS3 `.self` (RPCS3, CFW) y `.pkg` instalable.
Los datos (título, autor, versión, iconos, ID de PS3) se rellenan en `package.ini`, en la carpeta del juego (si la carpeta tiene varios `.prg`, en `<programa>.package.ini`, uno por programa). `bgd3c` crea la plantilla al generar para `switch`, `ps3` o `all` si falta
y no la vuelve a tocar; no hay que pasar variables.

PS3 dibuja con SDL_gpu sobre OpenGL (RSXGL): si el `libbgd3core` de PS3 se compiló así (`build.sh ps3`), `build-ps3.sh` enlaza con las bibliotecas que dejó en `ps3-gl/`, junto a él.

## Paquete en un solo paso

`bgd3c -t <plataforma> juego.prg` genera el proyecto en `.bgd3c-<plataforma>/` (junto al fuente), lo compila y deja el
distribuible en `out/<plataforma>/` (`--out` lo cambia; detalle en `DEVKIT.md`). Cada `build-<plataforma>.sh` termina
llamando a `package.sh`, así que ejecutar el script a mano da lo mismo (`BGDN_OUT` cambia la carpeta).
PS4 va con Vulkan (`PS4_RENDERER=software` para SDL_Renderer). Antes, una vez y cuando cambie el motor: `sh scripts/bgd3/native/ps4_vulkan/build.sh`.
