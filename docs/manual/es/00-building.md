# 0. Instalar y compilar BGD3

BGD3 se compila desde sus fuentes en **Linux x86_64** (probado en Manjaro); las demás plataformas se compilan de forma cruzada desde él. macOS también puede compilar para sí mismo. **Para hacer juegos no hace falta compilarlo:** ver [el SDK ya armado](#09-el-sdk-ya-armado).

| Pieza | Qué es | Dónde está |
|---|---|---|
| `bgd3c` | Compilador; siempre se ejecuta en tu equipo | `build/linux-gnu/bin` |
| `bgd3i` | Intérprete | `build/<triplete>/bin` |
| `bgd3` | Lanzador | `build/linux-gnu/bin` |
| `libbgd3core` | El motor; lo único contra lo que enlaza un programa nativo | `build/<triplete>/bin` |

Cada plataforma necesita su propia `libbgd3core`, así que hay que compilarla una vez.

## 0.1 Linux

```sh
git clone --recursive https://github.com/SplinterGU/BennuGD3.git
cd BennuGD3                       # si clonaste sin --recursive: git submodule update --init
sudo pacman -S git cmake make gcc pkgconf curl zlib sdl2 sdl2_image sdl2_mixer libtheora libogg libvorbis vulkan-headers
cd vendor && ./build-sdl-gpu.sh linux && cd ..
./build.sh linux
export PATH=$PATH:$PWD/build/linux-gnu/bin
```

Los nombres de los paquetes son los de Arch; usa los equivalentes de tu distribución. `scripts/bgd3/setup.sh` dice qué falta, y con `--install` lo instala (`scripts/bgd3/setup.sh --install linux windows`).

La primera compilación en Linux descarga y compila su propio SDL2 (`vendor/build-sdl2.sh`), porque muchas distribuciones solo ofrecen `sdl2-compat`. SDL2_image y SDL2_mixer son los del sistema.

Compruébalo:

```sh
printf 'import "libmod_misc";\nprocess main()\nbegin\n    say("hello BGD3");\nend\n' > hello.prg
bgd3c hello.prg && bgd3i hello.dcb3
```

## 0.2 Otras plataformas

Compila primero Linux: aporta `bgd3c`. Ejecuta las órdenes desde la raíz del repositorio.

| Plataforma | Antes, SDL_gpu | Motor | Salida |
|---|---|---|---|
| Windows 64 | `build-sdl-gpu.sh windows` | `./build.sh windows` | `build/x86_64-w64-mingw32` |
| Windows 32 | `build-sdl-gpu.sh windows32` | `./build.sh windows32` | `build/i686-w64-mingw32` |
| Android (4 ABI) | ver [0.3](#03-android) | `./build.sh android` | `build/<triplete>` |
| Switch | `build-sdl-gpu.sh switch` | `./build.sh switch` | `build/aarch64-none-elf` |
| PS3 | lo compila `build.sh` | `./build.sh ps3` | `build/powerpc64-ps3-elf` |
| PS4 | lo compila `build.sh` | `./build.sh ps4` | `build/x86_64-ps4-elf-vulkan` |
| Web (navegador) | `build-sdl-gpu.sh web` | `./build.sh web` | `build/wasm32-emscripten` |
| macOS (en un Mac) | no se usa | `./build.sh macosx` | `build/macos-arm64` |
| macOS (osxcross) | `build-sdl-gpu.sh macosx` | `OSXCROSS=/opt/osxcross ./build.sh macosx` | `build/x86_64-apple-darwin14` |
| macOS arm64 (osxcross) | `OSXCROSS_ARCH=arm64 build-sdl-gpu.sh macosx` | `OSXCROSS_ARCH=arm64 ./build.sh macosx` | `build/arm64-apple-darwin21.4` |

En PS3 se dibuja con SDL_gpu sobre OpenGL (RSXGL). `./build.sh ps3 use_sdl2` compila en su lugar la versión con `SDL_Renderer`, sin shaders ni la mayoría de los modos de *blend*; necesita en los portlibs la SDL2 con `vendor/patches/sdl2-psl1ght-teclado-pantalla-completa.patch`.

`build-sdl-gpu.sh` se ejecuta dentro de `vendor/` (`cd vendor && ./build-sdl-gpu.sh windows && cd ..`), una vez por plataforma y de nuevo cuando cambie `vendor/sdl-gpu`.

Qué necesita cada plataforma:

| Plataforma | Requisitos |
|---|---|
| Windows | `mingw-w64-gcc` y los paquetes mingw de SDL2, SDL2_image, SDL2_mixer, libtheora, libvorbis, libogg, zlib y pkg-config; `wine` para probarlo |
| Android | NDK 27.0.12077973, SDK (`android-36`, build-tools 35.0.0 (otra versión: `BUILD_TOOLS=<versión>`), platform-tools) y JDK 17 |
| Switch | devkitPro: devkitA64, libnx y los portlibs de Switch (SDL2, image, mixer, ogg, vorbisidec, zlib, GLESv2/EGL) |
| PS3 | ps3dev/PSL1GHT con los portlibs del PPU (SDL2, SDL2_mixer, SDL2_image), `git`, `curl`, autotools y `g++` del PC. La primera vez, `build.sh` descarga y compila RSXGL (OpenGL), la SDL2 de PS3 con los parches de `vendor/patches` y SDL_gpu, en `vendor/ps3-gl` |
| PS4 | OpenOrbis y ps4-kit: ejecuta una vez `sh scripts/bgd3/native/ps4_vulkan/setup_kit.sh` (descarga más de 1 GB) |
| Web | Emscripten (`emcc`, `emcmake`); descarga sus *ports* (SDL2, image, mixer, zlib) la primera vez |
| AppImage | [`appimagetool`](https://github.com/AppImage/appimagetool/releases) en el `PATH`; usa el [runtime](https://github.com/AppImage/type2-runtime/releases) de `~/.local/share/appimage/runtime-x86_64` o lo descarga |
| macOS (en un Mac) | Las herramientas de línea de órdenes de Xcode y `brew install cmake pkgconf sdl2 sdl2_image sdl2_mixer theora libogg libvorbis readline` |
| macOS (osxcross) | osxcross con el SDK 10.10 (arm64: 12.3) y los paquetes de MacPorts de SDL2, image, mixer, ogg, vorbis y theora; [`rcodesign`](https://github.com/indygreg/apple-platform-rs) para firmar |

**PS4 y los archivos de Sony.** Un `.pkg` de PS4 lleva tres archivos que son de Sony: `sce_module/libc.prx`, `sce_module/libSceFios2.prx` y `sce_sys/about/right.sprx`. BGD3 no los incluye ni los distribuye: el paquete los toma de la instalación de OpenOrbis de quien compila (`$OPENORBIS/samples/piglet`). Sin ellos no hay un paquete que funcione, y obtenerlos y el uso que se haga de ellos son responsabilidad del usuario.

Variables, solo para las *toolchains* que tengas (en `~/.profile`, con tus rutas):

```sh
export JAVA_HOME=/usr/lib/jvm/java-17-openjdk      # Android: JDK 17, aunque el predeterminado sea otro
export PATH=$JAVA_HOME/bin:$PATH
export ANDROID_HOME=$HOME/Android/Sdk
export ANDROID_NDK=$ANDROID_HOME/ndk/27.0.12077973
export DEVKITPRO=/opt/devkitpro
export PS3DEV=/usr/local/ps3dev
export PSL1GHT=$PS3DEV
export PATH=$PATH:$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin
export OSXCROSS=/opt/osxcross
export SDKROOT=$OSXCROSS/target/SDK/MacOSX10.10.sdk
export PATH=$PATH:$OSXCROSS/target/bin
```

**macOS para Apple Silicon desde Linux.** Necesita su propia instalación de osxcross, con el SDK 12.3 y los paquetes de MacPorts para macOS 12. Con ella:

```sh
export OSXCROSS=/opt/osxcross-arm64 OSXCROSS_ARCH=arm64
export SDKROOT=$OSXCROSS/target/SDK/MacOSX12.3.sdk MACOSX_DEPLOYMENT_TARGET=12.0
export PATH=$OSXCROSS/target/bin:$PATH
(cd vendor && ./build-sdl-gpu.sh macosx) && ./build.sh macosx
```

macOS en Apple Silicon no ejecuta un programa con la firma inválida, y al empaquetar fuera de macOS la firma se rompe. Los paquetes (`bgd3c -t macos` y `./build.sh macosx packages`) se firman con `rcodesign`, que debe estar en el `PATH` o indicado en `RCODESIGN`; para arm64 es obligatorio.

**Preparar AppImage.** Las dos herramientas van en tu carpeta, sin `sudo`:

```sh
mkdir -p ~/.local/bin ~/.local/share/appimage
curl -fL -o ~/.local/bin/appimagetool https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
curl -fL -o ~/.local/share/appimage/runtime-x86_64 https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64
chmod +x ~/.local/bin/appimagetool        # ~/.local/bin tiene que estar en el PATH
```

## 0.3 Android

Los componentes del SDK se instalan con `sdkmanager "platforms;android-36" "build-tools;35.0.0"`.

En este orden, una vez, y de nuevo cuando cambien las fuentes:

```sh
./vendor/build-android-deps.sh        # SDL2, image, mixer, ogg, vorbis, theora
cd vendor
for t in armv7a-linux-androideabi aarch64-linux-android i686-linux-android x86_64-linux-android; do
    ./build-sdl-gpu.sh $t vulkan
done
cd ..
./build.sh android
./build.sh linux
```

Después:

```sh
bgd3c -t android game.prg             # APK de depuración
bgd3c -t android --release game.prg   # APK y AAB firmados
adb install -r out/android/game.apk
```

* **Firma.** La primera vez con `--release` sin `android_keystore` se crea `~/.config/bgd3/android.keystore` y se pide una contraseña. Guarda copia de ambas: sin ellas no se puede actualizar lo ya publicado. La contraseña puede darse en `BGD_KEYSTORE_PASS` (`BGD_KEY_PASS` si la de la clave es otra).
* **En el juego.** La pantalla es siempre completa; el botón atrás llega como `_ESC` (BGDScript) / `BGC_KEY_ESC` (C); `say` sale en `adb logcat -s bgd3`; pon `screen.scale_resolution_aspectratio = SRA_PRESERVE` para mantener las proporciones.
* **ABI.** Los APK llevan `arm64-v8a`, `armeabi-v7a` y `x86_64`; `ANDROID_ABI=arm64-v8a` compila solo una, para probar más rápido.
* **Gradle** se usa con anuncios, compras o `--release`; la primera vez descarga sus dependencias.
* **Tu propia clave.** `android_keystore` (ruta absoluta o relativa al juego) y `android_keyalias` en `package.ini` eligen otra, que debe existir:

  ```sh
  keytool -genkeypair -keystore game.keystore -alias bgd3 -keyalg RSA -keysize 2048 -validity 10000
  ```

  No hace falta cuenta de Google para firmar ni para instalar un APK. No subas una clave a un repositorio.
* **Dentro del APK.** Un juego nativo lleva el motor dentro de `libmain.so`; SDL y las bibliotecas de imagen, sonido y vídeo van aparte. Solo entran los recursos del programa (ver [paquetes](04-tools.md#45-paquetes)).
* **Android 15 o posterior.** La ventana deja libre el sitio de las barras del sistema y del recorte de la cámara. El gesto atrás mantiene `_ESC` (BGDScript) / `BGC_KEY_ESC` (C) durante 100 ms.
* **Publicar en Google Play** exige una cuenta de desarrollador (pago único). Pon tus `android_package`, `title`, icono, `android_version_code` (mayor en cada versión) e ID de AdMob, y sube el `.aab` de `--release`.

| Problema | Causa |
|---|---|
| Falta la plataforma `android-36` | Instálala con `sdkmanager` |
| Falla la compilación | El detalle está en `build.log` del proyecto generado |
| El juego no encuentra un archivo | Añádelo a `resources.list` |
| `INSTALL_FAILED_UPDATE_INCOMPATIBLE` | Cambió la clave (depuración y `--release` usan distintas): desinstala antes, se pierden sus datos |

## 0.4 El motor para otros usos

**Un programa en C para otra plataforma.** El C de `bgd3c -t c` no depende de la plataforma: genéralo una vez y compílalo con el compilador de destino, usando el `config.h` y la `libbgd3core` de esa plataforma.

```sh
bgd3c -t c -o game.c game.prg
x86_64-w64-mingw32-gcc -O2 -Ibgdcore/include -Ibuild/x86_64-w64-mingw32/bgdcore/include game.c -o game.exe \
    -Lbuild/x86_64-w64-mingw32/bin -lbgd3core -lm
```

**Un SDK instalado.** `bgdcore` puede compilarse solo e instalarse (cabeceras, `config.h`, biblioteca y `bgdcore.pc`), que es lo que necesita un proyecto externo. El `pkg-config` de mingw ignora `PKG_CONFIG_PATH`: usa `PKG_CONFIG_PATH_CUSTOM`.

```sh
cmake -S bgdcore -B tmp/core_win64 -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/Toolchains/Toolchain-cross-mingw32-linux.cmake \
      -DTARGET=x86_64-w64-mingw32 -DCOMPILER=-MINGW -DBGDCORE_BUILD_TESTS=OFF -DBGDCORE_BUILD_EXAMPLES=OFF \
      -DBGDCORE_SHARED=ON -DBGDCORE_GFX_BACKEND=SDL_GPU -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$PWD/tmp/sdk_win64
cmake --build tmp/core_win64 -j8 && cmake --install tmp/core_win64
PKG_CONFIG_PATH_CUSTOM=$PWD/tmp/sdk_win64/lib/pkgconfig \
    x86_64-w64-mingw32-gcc game.c -o game.exe $(x86_64-w64-mingw32-pkg-config --cflags --libs bgdcore)
```

**Otra biblioteca.** `BGDCORE_ROOT_WINDOWS`, `BGDCORE_ROOT_ANDROID`, `BGDCORE_ROOT_SWITCH`, `BGDCORE_ROOT_PS3` y `BGDCORE_ROOT_MACOS` hacen que `bgd3c -t` use la `libbgd3core` de otra carpeta.

**Probar programas de Windows con wine.**

```sh
cp build/x86_64-w64-mingw32/bin/*.exe build/x86_64-w64-mingw32/bin/*.dll dir/
scripts/bgd3/cross/mingw_deps.sh x86_64-w64-mingw32 dir     # añade las DLL que piden
cd dir && wine bgd3c.exe game.prg -o game.dcb3 && wine bgd3i.exe game.dcb3
```

## 0.5 Volver a compilar

```sh
./build.sh linux clean                # borra build/linux-gnu y lo compila de nuevo
```

CMake guarda las rutas de cada *toolchain*: si las cambias, compila con `clean` (en PS4, borra `build/x86_64-ps4-elf-vulkan`). Después de editar un `.bgdn` o una plantilla de paquete, ejecuta otra vez `./build.sh linux`: `bgd3c` usa las copias de su compilación.

## 0.6 Límites

* Las carpetas `build/<triplete>` solo funcionan junto a las fuentes. Para llevar el motor a otro sitio, instálalo con `cmake --install` o arma un SDK ([0.7](#07-un-sdk-en-una-carpeta)).
* En un equipo Windows no se admite `bgd3c -t`; usa WSL.
* Los paquetes de Linux necesitan una glibc al menos tan nueva como la del equipo que los compila.

## 0.7 Un SDK en una carpeta

`scripts/bgd3/sdk/setup.sh` hace los pasos de este capítulo para las plataformas que le indiques: descarga lo que se puede descargar, compila el motor y deja en una carpeta todo lo necesario para hacer juegos.

```sh
scripts/bgd3/sdk/setup.sh --packages linux windows android     # --packages: instala los paquetes de la distribución (sudo)
. ~/bgd3-sdk/env.sh                                            # en cada terminal nueva, o desde ~/.profile
bgd3 build -t windows juego.prg                                # el paquete queda en out/windows
```

| Opción | Qué hace | Por defecto |
|---|---|---|
| `--sdk DIR` | Dónde se arma el SDK; no debe existir | `~/bgd3-sdk` |
| `--toolchains DIR` | Dónde se descargan los *toolchains* | `~/bgd3-toolchains` |
| `--source DIR` | Fuentes de BGD3; se descargan ahí si faltan | el árbol donde está el script |
| `--packages` | Instala antes los paquetes de la distribución (Arch y derivadas de Debian) | desactivado |

Plataformas: `linux` (siempre se compila), `windows`, `windows32`, `android`, `switch`, `ps3`, `ps4`, `macos`, `web`. Si una falla queda fuera, las demás siguen, y el registro de cada una está en `<toolchains>/logs`.

| Plataforma | Qué descarga el script | Qué pones tú |
|---|---|---|
| Linux, Windows | nada más | los paquetes de la distribución |
| Android | herramientas de línea de comandos, SDK, NDK | JDK 17; las licencias de Google las aceptas tú cuando se pregunten |
| Switch | los paquetes de Switch, con `--packages` | devkitPro instalado |
| PS3 | ps3toolchain (compila el compilador: tarda mucho), RSXGL, SDL2 | las herramientas que pide ps3toolchain |
| PS4 | paquetes de OpenOrbis, libtheora, SDL2, ps4-kit, Mesa | clang, lld y llvm 21 y las herramientas que pide ps4-kit; los archivos de Sony |
| macOS | osxcross y las librerías de MacPorts | el SDK de Apple: `OSXCROSS_SDK_TARBALL=<archivo>` |
| Web | Emscripten (emsdk), si no encuentra `emcc` | nada más |

Un *toolchain* que ya tengas se usa si su variable apunta a él (`ANDROID_HOME`, `ANDROID_NDK`, `DEVKITPRO`, `PS3DEV`, `OPENORBIS`, `BGD_PS4_KIT`, `OSXCROSS`, `EMSDK`). Con `OPENORBIS`, el script recompila su SDL2 para teclado y ratón si no los tiene, y guarda el original como `libSDL2.a.orig`.

El SDK no lleva ningún *toolchain* ni archivos de Sony o de Apple: usa los *toolchains* donde estén, así que consérvalos.

Sigue en: [el lenguaje](01-language.md), [programar en C](03-c.md) o [herramientas y paquetes](04-tools.md).

## 0.8 Web

Un juego para el navegador se compila a WebAssembly con Emscripten. Una vez, y de nuevo cuando cambien las fuentes:

```sh
cd vendor && ./build-sdl-gpu.sh web && cd ..
./build.sh web
```

Y para cada juego:

```sh
bgd3c -t web juego.prg                           # out/web/index.html y juego-web.zip
python3 -m http.server -d out/web 8000           # después abre http://localhost:8000
```

La página tiene que servirse por HTTP; abrir `index.html` como archivo no funciona. `juego-web.zip` lleva `index.html` en la raíz, como piden sitios como itch.io.

* **Datos guardados.** Los archivos bajo [`get_pref_path`](02-files.md#get_base_path-get_pref_path) se conservan en el navegador: se leen antes de que arranque el programa y se escriben al cerrar cada archivo. Los que se escriben en otro sitio se pierden al cerrar la página.
* **FRAME.** El navegador dibuja y lee la entrada solo entre frames. Un bucle sin `FRAME` congela la página.
* **Velocidad.** El programa va como mucho a la frecuencia de refresco de la pantalla, también con `set_fps(0, 0)`.
* **El sonido** empieza después del primer clic o tecla del jugador.
* **Los shaders** son GLSL ES (`#version 100`, con la precisión declarada); el GLSL de escritorio, como `#version 130`, se rechaza. `shader_get_language()` devuelve `SHADER_LANGUAGE_GLSLES`.
* **Los módulos en C** se compilan con el juego. No hay ensamblador, tampoco `__asm__` con `.incbin`.
* **No disponible:** vídeo, *sockets* TCP y `exec`. La carga en segundo plano se hace al momento.

## 0.9 El SDK ya armado

Para hacer juegos no hace falta compilar BGD3. Cada [*release*](https://github.com/SplinterGU/BennuGD3/releases) con binarios trae `bgd3-sdk-linux-x86_64.tar.gz`: las herramientas y el motor de cada plataforma en una carpeta.

```sh
tar xf bgd3-sdk-linux-x86_64.tar.gz
bgd3-sdk/bin/bgd3c juego.prg           # compilar
bgd3-sdk/bin/bgd3i juego.dcb3          # ejecutar
bgd3-sdk/bin/bgd3 build -t windows juego.prg
```

La carpeta puede estar en cualquier sitio. Para llamar a las herramientas por su nombre, ejecuta `. <carpeta>/bgd3-sdk/env.sh` en bash o añádelo a `~/.profile`.

Funciona en Linux x86_64 con un sistema igual o más nuevo que Ubuntu 24.04. No incluye los compiladores; instala los de las plataformas que quieras:

| `-t` | Qué instalas |
|---|---|
| `linux`, `appimage` | cmake, gcc, pkg-config y los paquetes de desarrollo de SDL2, SDL2_image, SDL2_mixer, theora, vorbis, ogg, Vulkan y zlib |
| `windows` | cmake y mingw-w64 |
| `android` | JDK 17, el SDK de Android (plataforma 36, build-tools 35.0.0) y el NDK 27 |
| `switch` | devkitPro con `switch-dev` y `switch-portlibs` |
| `macos` | osxcross con el SDK de Apple, las librerías de MacPorts y `rcodesign` ([0.2](#02-otras-plataformas)) |
| `web` | Emscripten: `emcc` en el `PATH`, o [emsdk](https://github.com/emscripten-core/emsdk) en `~/emsdk` |

`env.sh` busca cada uno en su sitio habitual (`~/Android/Sdk`, `/opt/devkitpro`, `/opt/osxcross`, `~/emsdk`). Si el tuyo está en otro, define antes su variable (`ANDROID_HOME`, `DEVKITPRO`, `OSXCROSS`, `EMSDK`).

PS3 y PS4 no van en este paquete: usa [`setup.sh`](#07-un-sdk-en-una-carpeta).
