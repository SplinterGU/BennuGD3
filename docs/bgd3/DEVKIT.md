# DEVKIT - montar el kit de desarrollo de BGD3

Guía para preparar un equipo, construir el motor para cada plataforma y compilar programas. El equipo de desarrollo es
**Linux x86_64** (probado en Manjaro). Detalle de cada plataforma: `CROSS.md`. Opciones de `bgd3c --project`: `PROYECTO_C.md`.

## 1. Qué es cada cosa

| Pieza | Para qué | Dónde queda |
|---|---|---|
| `bgd3c` | compilador (`.prg` a `.dcb3`, o a C) | `build/linux-gnu/bin` |
| `bgd3i` | intérprete de `.dcb3` | `build/<triplete>/bin` |
| `bgd3` | lanzador (`bgd3 build`, `bgd3 run`) | `build/linux-gnu/bin` |
| `libbgd3core` | el motor; lo único que enlaza un programa traducido a C | `build/<triplete>/bin` |

`bgd3c` se ejecuta siempre en el equipo de desarrollo. Para otra plataforma hace falta la `libbgd3core` **de esa plataforma**.

```
bgd3/
├── bgdcore/include/                  cabeceras (comunes)
├── vendor/                           SDL2 propio, SDL_gpu y dependencias de Android
└── build/<triplete>/
    ├── bgdcore/include/bgdcore/      config.h de esa plataforma
    └── bin/                          binarios y libbgd3core
```

PS4 es la excepción: `build/x86_64-ps4-elf-vulkan/` tiene `libbgd3core.a` en la raíz, sin `bin/`.

## 2. Requisitos

Base (Arch; en otras distribuciones, los equivalentes):

```sh
git clone --recurse-submodules <repositorio> bgd3
sudo pacman -S git cmake make gcc pkgconf zlib sdl2 sdl2_image sdl2_mixer libtheora libogg libvorbis vulkan-headers
```

`scripts/bgd3/setup.sh` revisa qué falta en el equipo; con `--install` instala los paquetes de la distribución y prepara
lo que se puede automatizar (`scripts/bgd3/setup.sh --install linux windows`).

Por plataforma, solo las que se vayan a usar:

| Plataforma | Hace falta |
|---|---|
| Windows | `mingw-w64-gcc` y los paquetes `mingw-w64-{sdl2,sdl2_image,sdl2_mixer,libtheora,libvorbis,libogg,zlib,pkg-config}`; `wine` para probar |
| Android | NDK 27.0.12077973, SDK (plataforma `android-36`, build-tools 35.0.0, u otra indicada con `BUILD_TOOLS`) y JDK 17; dependencias por ABI en `vendor/android/` (`./vendor/build-android-deps.sh`) |
| Switch | devkitPro: devkitA64, libnx y los portlibs de Switch (SDL2, image, mixer, ogg, vorbisidec, zlib, GLESv2/EGL) |
| PS3 | ps3dev/PSL1GHT con los portlibs del PPU y `vendor/patches/sdl2-psl1ght-teclado-pantalla-completa.patch` |
| PS4 | OpenOrbis y ps4-kit: `sh scripts/bgd3/native/ps4_vulkan/setup_kit.sh` (una vez; descarga más de 1 GB) |
| AppImage | [`appimagetool`](https://github.com/AppImage/appimagetool/releases) y [`type2-runtime`](https://github.com/AppImage/type2-runtime/releases) |
| macOS | En Mac: herramientas de Xcode y Homebrew. Para compilación cruzada: osxcross con SDK 10.10 y los paquetes de MacPorts |

Para AppImage, instalar las dos herramientas en la carpeta del usuario (no requiere `sudo`):

```sh
mkdir -p ~/.local/bin ~/.local/share/appimage
curl -fL -o ~/.local/bin/appimagetool https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
curl -fL -o ~/.local/share/appimage/runtime-x86_64 https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64
chmod +x ~/.local/bin/appimagetool          # ~/.local/bin tiene que estar en el PATH
appimagetool --version
```

Detalle por plataforma:
- **Windows**: `mingw-w64-gcc`, `mingw-w64-sdl2`, `mingw-w64-sdl2_image`, `mingw-w64-sdl2_mixer`, `mingw-w64-libtheora`,
  `mingw-w64-libvorbis`, `mingw-w64-libogg`, `mingw-w64-zlib`, `mingw-w64-pkg-config` (Arch/Manjaro). SDL_gpu para mingw ya está
  en `vendor/sdl-gpu/build/{x86_64,i686}-w64-mingw32/SDL_gpu-MINGW`. Para probar: `wine` y `xvfb-run`.
- **Android**: NDK (se usó la 27.0.12077973, `ANDROID_NDK` apuntando a ella) y las dependencias por ABI en
  `vendor/android/<triplete>/<abi>` (SDL2, SDL2_image, SDL2_mixer, ogg, vorbis, theora; las genera `vendor/build-android-deps.sh`).
  SDL_gpu por ABI en `vendor/sdl-gpu/build/<triplete>/SDL_gpu`. API mínima 21.
- **Switch**: devkitPro (`DEVKITPRO=/opt/devkitpro`), `devkitA64`, `libnx` y los portlibs de `switch` (SDL2 2.0.14, SDL2_image,
  SDL2_mixer, ogg, vorbis/vorbisidec, zlib, GLESv2/EGL). Para el `.nro`: `elf2nro` y `nacptool` (en `/opt/devkitpro/tools/bin`).
- **PS3**: ps3dev/PSL1GHT (`PS3DEV=/usr/local/ps3dev`, `PSL1GHT=/usr/local/ps3dev`) con los portlibs del PPU (SDL2 2.0.13, image,
  mixer, ogg, vorbis, theora, pthread). Backend `use_sdl2` (SDL_Renderer): no hay SDL_gpu.
  Requiere el parche de `vendor/patches/sdl2-psl1ght-teclado-pantalla-completa.patch`.
- **PS4**: OpenOrbis y ps4-kit; `scripts/bgd3/native/ps4_vulkan/setup_kit.sh` prepara el equipo y `build.sh` de esa carpeta
  compila el motor. Un programa: `bgd3c -t ps4 juego.prg`.
- **macOS nativo**: instala las herramientas de línea de comandos de Xcode (`xcode-select --install`) y las dependencias con
  `brew install cmake pkgconf sdl2 sdl2_image sdl2_mixer theora libogg libvorbis readline`. Usa SDL_Renderer por defecto.
- **macOS con osxcross**: SDK 10.10 (`SDKROOT=/opt/osxcross/target/SDK/MacOSX10.10.sdk`) y los paquetes de MacPorts en
  `/opt/osxcross/target/macports/pkgs` (SDL2, image, mixer, ogg, vorbis, theora). SDL_gpu en `vendor/sdl-gpu/build/x86_64-apple-darwin14`.
  Para Apple Silicon: `OSXCROSS_ARCH=arm64`, SDK 12.3 y los paquetes de MacPorts para macOS 12 (`MACOSX_DEPLOYMENT_TARGET=12.0`), en
  otra instalación de osxcross. Los binarios arm64 hay que firmarlos después de empaquetarlos o macOS no los ejecuta.

## 3. Variables de entorno

En `~/.profile` (bash) o `~/.zshrc` (zsh). Ajustar las rutas a cada equipo.

```sh
# Herramientas de cada plataforma (solo las instaladas)
export ANDROID_HOME=$HOME/Android/Sdk
export ANDROID_NDK=$ANDROID_HOME/ndk/27.0.12077973
export DEVKITPRO=/opt/devkitpro
export PS3DEV=/usr/local/ps3dev
export PSL1GHT=$PS3DEV
export PATH=$PATH:$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin
export SDKROOT=/opt/osxcross/target/SDK/MacOSX10.10.sdk
export PATH=$PATH:/opt/osxcross/target/bin

# BGD3
export BGD3DEV=$HOME/bgd3
export PATH=$PATH:$BGD3DEV/build/linux-gnu/bin

# Opcionales: solo para usar otra libbgd3core o rutas distintas de las del árbol
export BGDCORE_ROOT_WINDOWS=$BGD3DEV/build/x86_64-w64-mingw32
export BGDCORE_ROOT_ANDROID=$BGD3DEV/build/aarch64-linux-android
export BGDCORE_ROOT_SWITCH=$BGD3DEV/build/aarch64-none-elf
export BGDCORE_ROOT_PS3=$BGD3DEV/build/powerpc64-ps3-elf
export BGDCORE_ROOT_MACOS=$BGD3DEV/build/x86_64-apple-darwin14
export SDL_GPU_LIBRARY_SWITCH=$BGD3DEV/vendor/sdl-gpu/build/aarch64-none-elf/SDL_gpu/lib/libSDL2_gpu.a
export OSXCROSS=/opt/osxcross
```

- **No hace falta `LD_LIBRARY_PATH`:** los binarios buscan sus bibliotecas junto a ellos.
- **Si también está instalado BennuGD2:** BGD3 usa otros nombres (`bgd3c`, `bgd3i`, `libbgd3*`), así que conviven.
- **PS4 no lleva variable:** `build-ps4.sh` la encuentra solo. `BGDCORE_ROOT_PS4` anularía `PS4_RENDERER`.
- Después de editar el fichero hay que abrir una sesión nueva.

## 4. Construir el kit

Desde la raíz del repositorio. Primero SDL_gpu (una vez por plataforma, y cuando cambie `vendor/sdl-gpu`); PS4 lo hace solo:

```sh
cd vendor && ./build-sdl-gpu.sh linux && cd ..     # linux, windows, windows32, switch...
```

Después el motor:

| Plataforma | Comando | Salida |
|---|---|---|
| Linux 64 (obligatoria: trae `bgd3c`) | `./build.sh linux` | `build/linux-gnu` |
| Windows 64 | `./build.sh windows` | `build/x86_64-w64-mingw32` |
| Windows 32 | `./build.sh windows32` | `build/i686-w64-mingw32` |
| Android (4 ABI) | `./build.sh android` | `build/<triplete>` |
| Switch | `./build.sh switch` | `build/aarch64-none-elf` |
| PS3 | `./build.sh ps3` | `build/powerpc64-ps3-elf` |
| macOS nativo (Apple Silicon) | `./build.sh macosx` desde macOS | `build/macos-arm64` |
| macOS con osxcross | `OSXCROSS=/opt/osxcross ./build.sh macosx` | `build/x86_64-apple-darwin14` |
| macOS arm64 con osxcross | `OSXCROSS_ARCH=arm64 OSXCROSS=/opt/osxcross ./build.sh macosx` | `build/arm64-apple-darwin21.4` |
| PS4 | `./build.sh ps4` | `build/x86_64-ps4-elf-vulkan` |
| Web | `./build.sh web` | `build/wasm32-emscripten` |

### Regenerar desde cero

```sh
./build.sh <plataforma> clean     # borra build/<triplete> y vuelve a construir
```

Hay que regenerar así cuando cambien las rutas de una toolchain (CMake guarda las antiguas). PS4 se limpia borrando
`build/x86_64-ps4-elf-vulkan`. `build/ref` no es parte del kit: es el BGD2 de referencia de las pruebas de regresión
(`scripts/bgd3/make_reference.sh`) y por eso usa los nombres de BGD2.

## 5. Compilar un programa

Para interpretar:

```sh
bgd3c juego.prg          # -> juego.dcb3   (igual que `bgd3 build juego.prg`)
bgd3i juego.dcb3
```

Para distribuir, un solo comando por plataforma:

```sh
bgd3c -t windows juego.prg      # -> out/windows/juego-windows.zip
```

| `-t` | Queda en `out/<plataforma>/` |
|---|---|
| `linux` | carpeta `juego/` (`start.sh`, `lib/`, `data/`) y `juego-linux.zip` |
| `appimage` | `juego-x86_64.AppImage` (un solo fichero) |
| `windows` | carpeta `juego/` (`.exe`, DLL, recursos) y `juego-windows.zip` |
| `macos` | `juego.app` y `juego-macos.zip` |
| `android` | `juego.apk`; con `--release`, además `juego.aab` |
| `switch` | `juego.nro` |
| `ps3` | `juego.pkg` y `juego.self` |
| `ps4` | `juego.pkg` |
| `web` | `index.html` con sus archivos y `juego-web.zip` (hay que servirlo por HTTP) |

`out/` se crea junto al `.prg` (`--out <carpeta>` lo cambia); el trabajo intermedio queda en `.bgd3c-<plataforma>/`.
Los recursos que entran son los de `PROYECTO_C.md`. No vale en un host Windows.

- **Windows:** sin ventana de consola; `BGD_CONSOLE=1` la deja (para ver `say`). `ARCH=i686` para 32 bits.
- **Android:** APK de depuración con `arm64-v8a`, `armeabi-v7a` y `x86_64`; `--release` firma APK y AAB con la clave de
  cada usuario. Con anuncios o compras usa Gradle. Datos de la app en `package.ini`. Todo en `ANDROID.md`.
- **Linux:** pide una glibc igual o más nueva que la del equipo que compila; para distribuciones antiguas, compilar en
  un contenedor con una Debian estable.
- **AppImage:** necesita `appimagetool` en el `PATH` (o `APPIMAGETOOL`). El runtime se toma de
  `~/.local/share/appimage/runtime-x86_64` (o `APPIMAGE_RUNTIME`); si no está, `appimagetool` lo descarga al empaquetar.
  El juego corre en `~/.local/share/<nombre>/`, con enlaces a los recursos; ahí quedan las partidas. Un programa no
  puede reescribir un fichero que venga en el paquete. Icono: `BGD_ICON=<png>`. Misma nota de glibc que Linux.
- **macOS:** al empaquetar en macOS, la `.app` incluye las bibliotecas de Homebrew que usa y se firma de forma ad hoc
  para ejecución local. La distribución con Developer ID y notarización es un paso aparte.

Si se quiere el proyecto C para tocarlo: `bgd3c -t c --project dir --platform <p> juego.prg`, y en `dir`,
`./build-<p>.sh` genera el mismo paquete (`BGDN_OUT` cambia la carpeta).

## 6. Comprobar el kit

```sh
printf 'import "libmod_misc";\nprocess main()\nbegin\n    say("hola BGD3");\nend\n' > hola.prg
bgd3c -t linux hola.prg
```

Repetir cambiando `linux` por cada plataforma construida.

## 7. Límites

- Las carpetas `build/<triplete>` solo valen con el árbol de fuentes al lado. Para llevar el runtime a otro equipo hay
  que instalar un prefijo con `cmake --install` (`CROSS.md`, «SDK instalable de bgdcore»).
- **Host Windows:** `bgd3c.exe` y `bgd3i.exe` funcionan bajo wine. Compilar proyectos C desde un Windows real no está
  probado y los scripts `.sh` están pensados para Linux. `bgd3c -t ps4` no está soportado en Windows.
- Android: `build-android.sh` genera `libmain.so` (motor dentro) y el paquete completo (`ANDROID.md`).
