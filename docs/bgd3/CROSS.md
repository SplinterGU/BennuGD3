# Compilación cruzada de BGD3

Hay **dos cosas** que se pueden llevar a otra plataforma:

1. **El motor y las herramientas**: `libbgd3core` + `libbgd3rtm` + `libbgd3mod` + `bgd3c` + `bgd3i` (se construyen con `./build.sh`).
2. **El programa del usuario en C**: lo que genera `bgd3c -t c`. Solo necesita `libbgd3core` de la plataforma de destino
   (más `-lm` en Linux/Android/macOS; mingw no lo necesita pero lo acepta).

El `bgd3c` y `bgd3i` que se **ejecutan** son siempre los del host (`build/linux-gnu`); los de otra plataforma sirven para
compilar/ejecutar en ella (`bgd3c.exe` bajo wine, por ejemplo).

## Tabla de plataformas

| Plataforma | `./build.sh ...` | Carpeta de salida |
|---|---|---|
| Linux 64 (host) | `linux` | `build/linux-gnu` |
| Windows 64 | `windows` | `build/x86_64-w64-mingw32` |
| Windows 32 | `windows32` | `build/i686-w64-mingw32` |
| Android (4 ABI) | `android` | `build/<triplete>` |
| Nintendo Switch | `switch` | `build/aarch64-none-elf` |
| PS3 | `ps3` | `build/powerpc64-ps3-elf` |
| PS4 (solo programa nativo, sin `bgd3i`) | `ps4` | `build/x86_64-ps4-elf-vulkan` |
| Web, Emscripten (solo programa nativo) | `web` | `build/wasm32-emscripten` |
| macOS nativo (Apple Silicon) | `macosx` desde macOS | `build/macos-arm64` |
| macOS con osxcross | `macosx` desde Linux o con `OSXCROSS` | `build/x86_64-apple-darwin14` |
| macOS arm64 con osxcross | `macosx` con `OSXCROSS_ARCH=arm64` | `build/arm64-apple-darwin21.4` |

Las salidas van a `build/<triplete>/bin`. Requisitos de cada plataforma: `DEVKIT.md`, sección 2.

Fuera de macOS, `install_name_tool` deja inválida la firma que pone el enlazador, y macOS en Apple Silicon mata un
proceso con la firma inválida. Los paquetes de macOS (`./build.sh ... packages`, `bgd3c -t macos`) se firman ad hoc con
[`rcodesign`](https://github.com/indygreg/apple-platform-rs) (`RCODESIGN=<ruta>` si no está en el `PATH`); para arm64 es
obligatorio.

## Comandos

Desde la raíz del repositorio. Para los destinos que usan SDL_gpu, compílalo antes, una vez por plataforma y cuando cambie:
`cd vendor && ./build-sdl-gpu.sh <plataforma>`.

```bash
./build.sh windows     # Windows 64
./build.sh windows32   # Windows 32
./build.sh android     # los 4 ABI (o uno: aarch64-linux-android, ...)
./build.sh switch      # Nintendo Switch (estático)
./build.sh ps3         # PS3 (estático)
./build.sh macosx      # macOS nativo desde un Mac, osxcross desde Linux
./build.sh ps4         # PS4, motor Vulkan
./build.sh web         # navegador (WebAssembly); antes, cd vendor && ./build-sdl-gpu.sh web
```

`build.sh` configura `build/<triplete>` y compila ahí; no toca `build/linux-gnu`. Si cambias de toolchain o de rutas en un
`build/<triplete>` ya configurado, la caché de CMake guarda lo antiguo: bórrala o limpia solo las entradas
(`cmake -U 'BGC_PC_*' -U 'pkgcfg_lib_*' -U 'OPENGL_*' -U 'ZLIB_*' build/<triplete>`).

### Windows: ejecutar bajo wine

```bash
cp build/x86_64-w64-mingw32/bin/*.exe build/x86_64-w64-mingw32/bin/*.dll <carpeta>/
scripts/bgd3/cross/mingw_deps.sh x86_64-w64-mingw32 <carpeta>   # después: completa las DLL que piden (SDL2, zlib, ogg...)
mkdir -p tmp/cross
export WINEPREFIX=$PWD/tmp/cross/wineprefix_x64 WINEARCH=win64 WINEDLLOVERRIDES="mscoree,mshtml="   # prefijo propio, no ~/.wine
xvfb-run -a wine <carpeta>/bgd3c.exe prog.prg -o prog.dcb3
xvfb-run -a wine <carpeta>/bgd3i.exe prog.dcb3
```

`scripts/bgd3/cross/compare_wine.sh <triplete> <dir> [prg...]` compara, test a test, `bgd3i` de Linux contra `bgd3i.exe` y contra el
`.exe` generado a partir del C (todo bajo wine, con un solo xvfb).

Las DLL de runtime que hacen falta además de las del repo (`dependencies/<triplete>`) salen del sysroot de mingw
(`/usr/<triplete>/bin`); las del repo son de versiones anteriores de SDL2 y no coinciden con las cabeceras que se usan al compilar.

### El C generado, para otra plataforma

El C de `bgd3c -t c` no depende de la plataforma: se genera una vez (en el host) y se compila con el compilador de destino.

```bash
LD_LIBRARY_PATH=build/linux-gnu/bin build/linux-gnu/bin/bgd3c -t c -o prog.c prog.prg

# Windows 64 (contra la DLL cruzada; -lm es opcional en mingw)
x86_64-w64-mingw32-gcc -O2 -Ibgdcore/include -Ibuild/x86_64-w64-mingw32/bgdcore/include prog.c -o prog.exe \
    -Lbuild/x86_64-w64-mingw32/bin -lbgd3core -lm

# Android (libmain.so que carga SDLActivity; main() se renombra a SDL_main al incluir SDL.h)
$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android21-clang -O2 -shared -fPIC \
    -Ibgdcore/include -Ibuild/aarch64-linux-android/bgdcore/include -Ivendor/android/aarch64-linux-android/arm64-v8a/include/SDL2 \
    prog.c -o libmain.so -Lbuild/aarch64-linux-android/bin -lbgd3core -Lvendor/android/aarch64-linux-android/arm64-v8a/lib -lSDL2 -lm -llog
```

`config.h` (con las opciones con que se construyó `bgdcore`: SDL_gpu o SDL_Renderer, audio, video...) está en
`build/<triplete>/bgdcore/include/bgdcore/`, así que **hay que usar el de la plataforma de destino**, no el de Linux.

### Android: APK

Lo normal es `bgd3c -t android` (ver `ANDROID.md`). El empaquetador se puede usar suelto, también con un DCB:

```bash
./build.sh android                                    # una vez (genera build/<triplete> de los 4 ABI)
bgd3c prog.prg                                         # -> prog.dcb3
scripts/bgd3/cross/android_apk.sh arm64-v8a,x86_64 com.miempresa.juego juego prog.dcb3 juego.apk [carpeta_assets]
```

El `.dcb3` va a `assets/game.dcb3` y lo lee `bgd3i`. Para el emulador sin ventana:
`emulator -avd <avd> -no-window -no-audio -no-snapshot -gpu swiftshader_indirect`.

### «SDK» instalable de bgdcore

`bgdcore` también se puede construir solo e instalar (cabeceras + `config.h` + biblioteca + `bgdcore.pc`), que es lo que un proyecto
CMake externo necesita:

```bash
cmake -S bgdcore -B tmp/cross/core_win64 -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/Toolchains/Toolchain-cross-mingw32-linux.cmake \
      -DTARGET=x86_64-w64-mingw32 -DCOMPILER=-MINGW -DBGDCORE_BUILD_TESTS=OFF -DBGDCORE_BUILD_EXAMPLES=OFF -DBGDCORE_SHARED=ON \
      -DBGDCORE_GFX_BACKEND=SDL_GPU -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$PWD/tmp/cross/sdk_win64
cmake --build tmp/cross/core_win64 -j8 && cmake --install tmp/cross/core_win64
PKG_CONFIG_PATH_CUSTOM=$PWD/tmp/cross/sdk_win64/lib/pkgconfig \
    x86_64-w64-mingw32-gcc prog.c -o prog.exe $(x86_64-w64-mingw32-pkg-config --cflags --libs bgdcore)
```

Nota: el wrapper `x86_64-w64-mingw32-pkg-config` ignora `PKG_CONFIG_PATH`; hay que
usar `PKG_CONFIG_PATH_CUSTOM`.

## Problemas conocidos y límites

- **Vídeo en Switch:** `SDL2_mixer` de devkitPro usa `libvorbisidec` (Tremor), que define los mismos símbolos que `libvorbis`; el
  vídeo usa también Tremor (`THEORAPLAY_TREMOR` en `vendor/theoraplay`).
- **Android**: el APK de depuración sin anuncios ni compras se arma solo con el SDK; con ellos o con `--release`, con Gradle.
- **wine**: la primera ejecución crea el prefijo y tarda; cada ejecución de wine tarda varios segundos. Los avisos `MESA-EGL`/`DRI3` son del xvfb.
- Tras cambiar un `.bgdn` hay que volver a construir: el build lo copia a `<bin>/bgdn/` (objetivo `bgdn_files`).
- `dependencies/<triplete>` trae DLL antiguas; para ejecutar usa las del sysroot (`mingw_deps.sh` ya prioriza `/usr/<triplete>/bin`).

## Proyecto para otra plataforma

`bgd3c -t c --project <dir> --platform <p> prog.prg` genera lo necesario para compilar en cada una: `PROYECTO_C.md`.

## Diferencias esperadas en `compare_wine.sh`
Windows de 64 bits bajo wine: `s10_typed` (ve ficheros que dejan otros programas en la carpeta común), `s17` y `s19`
(rutas `Z:\`, mandos y decodificadores de audio de la máquina), `s20_dirs` (orden de `glob`) y `s22_exec` (no hay `sh`).
Cualquier otra diferencia es un fallo.
