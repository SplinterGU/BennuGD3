# 0. Installing and building BGD3

BGD3 is built from its sources on **Linux x86_64** (tested on Manjaro); the other platforms are cross-compiled from it. macOS can also build for itself. **To make games you do not need to build it:** see [the ready-made SDK](#09-the-ready-made-sdk).

| Piece | What it is | Where |
|---|---|---|
| `bgd3c` | Compiler; always runs on your machine | `build/linux-gnu/bin` |
| `bgd3i` | Interpreter | `build/<triplet>/bin` |
| `bgd3` | Launcher | `build/linux-gnu/bin` |
| `libbgd3core` | The engine; all a native program links against | `build/<triplet>/bin` |

Each platform needs its own `libbgd3core`, and so has to be built once.

## 0.1 Linux

```sh
git clone --recursive https://github.com/SplinterGU/BennuGD3.git
cd BennuGD3                       # cloned without --recursive: git submodule update --init
sudo pacman -S git cmake make gcc pkgconf curl zlib sdl2 sdl2_image sdl2_mixer libtheora libogg libvorbis vulkan-headers
cd vendor && ./build-sdl-gpu.sh linux && cd ..
./build.sh linux
export PATH=$PATH:$PWD/build/linux-gnu/bin
```

The packages are named as in Arch; use the equivalents of your distribution. `scripts/bgd3/setup.sh` tells what is missing, and with `--install` installs it (`scripts/bgd3/setup.sh --install linux windows`).

The first Linux build downloads and builds its own SDL2 (`vendor/build-sdl2.sh`), because many distributions only provide `sdl2-compat`. SDL2_image and SDL2_mixer are those of the system.

Check it:

```sh
printf 'import "libmod_misc";\nprocess main()\nbegin\n    say("hello BGD3");\nend\n' > hello.prg
bgd3c hello.prg && bgd3i hello.dcb3
```

## 0.2 Other platforms

Build Linux first: it provides `bgd3c`. Run the commands from the root of the repository.

| Platform | SDL_gpu first | Engine | Output |
|---|---|---|---|
| Windows 64 | `build-sdl-gpu.sh windows` | `./build.sh windows` | `build/x86_64-w64-mingw32` |
| Windows 32 | `build-sdl-gpu.sh windows32` | `./build.sh windows32` | `build/i686-w64-mingw32` |
| Android (4 ABIs) | see [0.3](#03-android) | `./build.sh android` | `build/<triplet>` |
| Switch | `build-sdl-gpu.sh switch` | `./build.sh switch` | `build/aarch64-none-elf` |
| PS3 | built by `build.sh` | `./build.sh ps3` | `build/powerpc64-ps3-elf` |
| PS4 | built by `build.sh` | `./build.sh ps4` | `build/x86_64-ps4-elf-vulkan` |
| Web (browser) | `build-sdl-gpu.sh web` | `./build.sh web` | `build/wasm32-emscripten` |
| macOS (on a Mac) | not used | `./build.sh macosx` | `build/macos-arm64` |
| macOS (osxcross) | `build-sdl-gpu.sh macosx` | `OSXCROSS=/opt/osxcross ./build.sh macosx` | `build/x86_64-apple-darwin14` |
| macOS arm64 (osxcross) | `OSXCROSS_ARCH=arm64 build-sdl-gpu.sh macosx` | `OSXCROSS_ARCH=arm64 ./build.sh macosx` | `build/arm64-apple-darwin21.4` |

PS3 draws with SDL_gpu on OpenGL (RSXGL). `./build.sh ps3 use_sdl2` builds the `SDL_Renderer` version instead, without shaders or most blend modes; it needs the portlibs SDL2 with `vendor/patches/sdl2-psl1ght-teclado-pantalla-completa.patch`.

`build-sdl-gpu.sh` is run inside `vendor/` (`cd vendor && ./build-sdl-gpu.sh windows && cd ..`), once per platform and again when `vendor/sdl-gpu` changes.

What each platform needs:

| Platform | Requirements |
|---|---|
| Windows | `mingw-w64-gcc` and the mingw packages of SDL2, SDL2_image, SDL2_mixer, libtheora, libvorbis, libogg, zlib and pkg-config; `wine` to try it |
| Android | NDK 27.0.12077973, SDK (`android-36`, build-tools 35.0.0 (another version: `BUILD_TOOLS=<version>`), platform-tools) and JDK 17 |
| Switch | devkitPro: devkitA64, libnx and the Switch portlibs (SDL2, image, mixer, ogg, vorbisidec, zlib, GLESv2/EGL) |
| PS3 | ps3dev/PSL1GHT with the PPU portlibs (SDL2, SDL2_mixer, SDL2_image), `git`, `curl`, autotools and the PC's `g++`. The first time, `build.sh` downloads and builds RSXGL (OpenGL), the PS3 SDL2 with the patches in `vendor/patches` and SDL_gpu, in `vendor/ps3-gl` |
| PS4 | OpenOrbis and ps4-kit: run `sh scripts/bgd3/native/ps4_vulkan/setup_kit.sh` once (downloads more than 1 GB) |
| Web | Emscripten (`emcc`, `emcmake`); it downloads its ports (SDL2, image, mixer, zlib) the first time |
| AppImage | [`appimagetool`](https://github.com/AppImage/appimagetool/releases) in the `PATH`; it uses the [runtime](https://github.com/AppImage/type2-runtime/releases) in `~/.local/share/appimage/runtime-x86_64` or downloads it |
| macOS (on a Mac) | Xcode command line tools and `brew install cmake pkgconf sdl2 sdl2_image sdl2_mixer theora libogg libvorbis readline` |
| macOS (osxcross) | osxcross with the 10.10 SDK (arm64: 12.3) and the MacPorts packages of SDL2, image, mixer, ogg, vorbis and theora; [`rcodesign`](https://github.com/indygreg/apple-platform-rs) to sign |

**PS4 and Sony's files.** A PS4 `.pkg` carries three files that belong to Sony: `sce_module/libc.prx`, `sce_module/libSceFios2.prx` and `sce_sys/about/right.sprx`. BGD3 does not include them or distribute them: the package takes them from the OpenOrbis installation of whoever builds it (`$OPENORBIS/samples/piglet`). Without them there is no working package, and obtaining them and the use made of them are the user's responsibility.

Variables, only for the toolchains you have (in `~/.profile`, with your paths):

```sh
export JAVA_HOME=/usr/lib/jvm/java-17-openjdk      # Android: JDK 17, even if another one is the default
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

**macOS for Apple Silicon from Linux.** It needs its own osxcross installation, with the 12.3 SDK and the MacPorts packages for macOS 12. With it:

```sh
export OSXCROSS=/opt/osxcross-arm64 OSXCROSS_ARCH=arm64
export SDKROOT=$OSXCROSS/target/SDK/MacOSX12.3.sdk MACOSX_DEPLOYMENT_TARGET=12.0
export PATH=$OSXCROSS/target/bin:$PATH
(cd vendor && ./build-sdl-gpu.sh macosx) && ./build.sh macosx
```

macOS on Apple Silicon does not run a program with an invalid signature, and packaging outside macOS breaks the signature. Packages (`bgd3c -t macos` and `./build.sh macosx packages`) are signed with `rcodesign`, which has to be in the `PATH` or given in `RCODESIGN`; for arm64 it is required.

**Setting up AppImage.** Both tools go in your own folder, without `sudo`:

```sh
mkdir -p ~/.local/bin ~/.local/share/appimage
curl -fL -o ~/.local/bin/appimagetool https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
curl -fL -o ~/.local/share/appimage/runtime-x86_64 https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64
chmod +x ~/.local/bin/appimagetool        # ~/.local/bin has to be in the PATH
```

## 0.3 Android

The components of the SDK are installed with `sdkmanager "platforms;android-36" "build-tools;35.0.0"`.

In this order, once, and again when the sources change:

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

Then:

```sh
bgd3c -t android game.prg             # debug APK
bgd3c -t android --release game.prg   # signed APK and AAB
adb install -r out/android/game.apk
```

* **Signing.** The first `--release` without `android_keystore` creates `~/.config/bgd3/android.keystore` and asks for a password. Keep a copy of both: without them what is published cannot be updated. The password can be given in `BGD_KEYSTORE_PASS` (`BGD_KEY_PASS` if the key has another one).
* **In the game.** The screen is always full screen; the back button arrives as `_ESC` (BGDScript) / `BGC_KEY_ESC` (C); `say` goes to `adb logcat -s bgd3`; set `screen.scale_resolution_aspectratio = SRA_PRESERVE` to keep the proportions.
* **ABIs.** APKs carry `arm64-v8a`, `armeabi-v7a` and `x86_64`; `ANDROID_ABI=arm64-v8a` builds only one, to try faster.
* **Gradle** is used with ads, purchases or `--release`; the first time it downloads its dependencies.
* **Your own key.** `android_keystore` (a path, absolute or relative to the game) and `android_keyalias` in `package.ini` choose another one, which must exist:

  ```sh
  keytool -genkeypair -keystore game.keystore -alias bgd3 -keyalg RSA -keysize 2048 -validity 10000
  ```

  No Google account is needed to sign or to install an APK. Do not put a key in a repository.
* **Inside the APK.** A native game carries the engine inside `libmain.so`; SDL and the image, sound and video libraries go apart. Only the resources of the program go in (see [packages](04-tools.md#45-packages)).
* **Android 15 or later.** The window leaves free the room of the system bars and of the camera cutout. The back gesture holds `_ESC` (BGDScript) / `BGC_KEY_ESC` (C) for 100 ms.
* **Publishing on Google Play** needs a developer account (a one time payment). Set your `android_package`, `title`, icon, `android_version_code` (higher in each version) and AdMob ID, and upload the `.aab` of `--release`.

| Problem | Cause |
|---|---|
| The `android-36` platform is missing | Install it with `sdkmanager` |
| The build fails | The detail is in `build.log` of the generated project |
| The game does not find a file | Add it to `resources.list` |
| `INSTALL_FAILED_UPDATE_INCOMPATIBLE` | The key changed (debug and `--release` differ): uninstall first, which loses its data |

## 0.4 The engine for other uses

**A C program for another platform.** The C of `bgd3c -t c` does not depend on the platform: generate it once and compile it with the compiler of the target, using the `config.h` and the `libbgd3core` of that platform.

```sh
bgd3c -t c -o game.c game.prg
x86_64-w64-mingw32-gcc -O2 -Ibgdcore/include -Ibuild/x86_64-w64-mingw32/bgdcore/include game.c -o game.exe \
    -Lbuild/x86_64-w64-mingw32/bin -lbgd3core -lm
```

**An installed SDK.** `bgdcore` can be built alone and installed (headers, `config.h`, library and `bgdcore.pc`), which is what an external project needs. The mingw `pkg-config` ignores `PKG_CONFIG_PATH`: use `PKG_CONFIG_PATH_CUSTOM`.

```sh
cmake -S bgdcore -B tmp/core_win64 -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/Toolchains/Toolchain-cross-mingw32-linux.cmake \
      -DTARGET=x86_64-w64-mingw32 -DCOMPILER=-MINGW -DBGDCORE_BUILD_TESTS=OFF -DBGDCORE_BUILD_EXAMPLES=OFF \
      -DBGDCORE_SHARED=ON -DBGDCORE_GFX_BACKEND=SDL_GPU -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$PWD/tmp/sdk_win64
cmake --build tmp/core_win64 -j8 && cmake --install tmp/core_win64
PKG_CONFIG_PATH_CUSTOM=$PWD/tmp/sdk_win64/lib/pkgconfig \
    x86_64-w64-mingw32-gcc game.c -o game.exe $(x86_64-w64-mingw32-pkg-config --cflags --libs bgdcore)
```

**Another library.** `BGDCORE_ROOT_WINDOWS`, `BGDCORE_ROOT_ANDROID`, `BGDCORE_ROOT_SWITCH`, `BGDCORE_ROOT_PS3` and `BGDCORE_ROOT_MACOS` make `bgd3c -t` use the `libbgd3core` of another folder.

**Trying Windows programs with wine.**

```sh
cp build/x86_64-w64-mingw32/bin/*.exe build/x86_64-w64-mingw32/bin/*.dll dir/
scripts/bgd3/cross/mingw_deps.sh x86_64-w64-mingw32 dir     # adds the DLLs they ask for
cd dir && wine bgd3c.exe game.prg -o game.dcb3 && wine bgd3i.exe game.dcb3
```

## 0.5 Building again

```sh
./build.sh linux clean                # removes build/linux-gnu and builds it again
```

CMake keeps the paths of a toolchain: after changing them, build with `clean` (for PS4, remove `build/x86_64-ps4-elf-vulkan`). After editing a `.bgdn` or a package template, run `./build.sh linux` again: `bgd3c` uses the copies in its build.

## 0.6 Limits

* The `build/<triplet>` folders only work next to the sources. To take the engine elsewhere, install it with `cmake --install` or make an SDK ([0.7](#07-an-sdk-in-one-folder)).
* On a Windows host, `bgd3c -t` is not supported; use WSL.
* Linux packages need a glibc at least as new as that of the machine that builds them.

## 0.7 An SDK in one folder

`scripts/bgd3/sdk/setup.sh` does the steps of this chapter for the platforms you name: it downloads what can be downloaded, compiles the engine and leaves everything needed to make games in one folder.

```sh
scripts/bgd3/sdk/setup.sh --packages linux windows android     # --packages: installs the distribution packages (sudo)
. ~/bgd3-sdk/env.sh                                            # in each new terminal, or from ~/.profile
bgd3 build -t windows game.prg                                 # the package is left in out/windows
```

| Option | Meaning | Default |
|---|---|---|
| `--sdk DIR` | Where the SDK is assembled; it must not exist | `~/bgd3-sdk` |
| `--toolchains DIR` | Where toolchains are downloaded | `~/bgd3-toolchains` |
| `--source DIR` | BGD3 sources; downloaded there if missing | the tree the script is in |
| `--packages` | Install the packages of your distribution first (Arch and Debian based) | off |

Platforms: `linux` (always built), `windows`, `windows32`, `android`, `switch`, `ps3`, `ps4`, `macos`, `web`. A platform that fails is left out, the others go on, and the log of each is in `<toolchains>/logs`.

| Platform | What the script downloads | What you provide |
|---|---|---|
| Linux, Windows | nothing else | the distribution packages |
| Android | command line tools, SDK, NDK | JDK 17; you accept Google's licences when asked |
| Switch | the Switch packages, with `--packages` | devkitPro installed |
| PS3 | ps3toolchain (compiles the compiler: it takes long), RSXGL, SDL2 | the tools ps3toolchain asks for |
| PS4 | OpenOrbis packages, libtheora, SDL2, ps4-kit, Mesa | clang, lld and llvm 21 and the tools ps4-kit asks for; Sony's files |
| macOS | osxcross and the MacPorts libraries | Apple's SDK: `OSXCROSS_SDK_TARBALL=<file>` |
| Web | Emscripten (emsdk), if `emcc` is not found | nothing else |

A toolchain you already have is used if its variable points to it (`ANDROID_HOME`, `ANDROID_NDK`, `DEVKITPRO`, `PS3DEV`, `OPENORBIS`, `BGD_PS4_KIT`, `OSXCROSS`, `EMSDK`). With `OPENORBIS`, the script rebuilds its SDL2 for keyboard and mouse if it lacks them, and keeps the original as `libSDL2.a.orig`.

The SDK holds no toolchain and no file of Sony or Apple: it uses the toolchains where they are, so keep them.

Next: [the language](01-language.md), [programming in C](03-c.md) or [tools and packages](04-tools.md).

## 0.8 Web

A game for the browser is compiled to WebAssembly with Emscripten. Once, and again when the sources change:

```sh
cd vendor && ./build-sdl-gpu.sh web && cd ..
./build.sh web
```

And for each game:

```sh
bgd3c -t web game.prg                            # out/web/index.html and game-web.zip
python3 -m http.server -d out/web 8000           # then open http://localhost:8000
```

The page has to be served over HTTP; opening `index.html` as a file does not work. `game-web.zip` has `index.html` at its root, as sites such as itch.io ask.

* **Saved data.** Files under [`get_pref_path`](02-files.md#get_base_path-get_pref_path) are kept in the browser: they are read before the program starts and written when each file is closed. Files written anywhere else are lost when the page is closed.
* **FRAME.** The browser draws and reads the input only between frames. A loop without `FRAME` freezes the page.
* **Speed.** The program runs at most at the refresh rate of the screen, also with `set_fps(0, 0)`.
* **Sound** starts after the first click or key press of the player.
* **Shaders** are GLSL ES (`#version 100`, with the precision declared); desktop GLSL such as `#version 130` is rejected. `shader_get_language()` returns `SHADER_LANGUAGE_GLSLES`.
* **Modules in C** are compiled with the game. Assembly, including `__asm__` with `.incbin`, is not available.
* **Not available:** video, TCP sockets and `exec`. Background loading is done at once.

## 0.9 The ready-made SDK

To make games you do not need to build BGD3. Each [release](https://github.com/SplinterGU/BennuGD3/releases) with binaries has `bgd3-sdk-linux-x86_64.tar.gz`: the tools and the engine of each platform in one folder.

```sh
tar xf bgd3-sdk-linux-x86_64.tar.gz
bgd3-sdk/bin/bgd3c game.prg            # compile
bgd3-sdk/bin/bgd3i game.dcb3           # run
bgd3-sdk/bin/bgd3 build -t windows game.prg
```

The folder can be anywhere. To call the tools by name, run `. <folder>/bgd3-sdk/env.sh` in bash or add it to `~/.profile`.

It runs on Linux x86_64, on a system as new as Ubuntu 24.04 or newer. The compilers are not included; install the ones of the platforms you want:

| `-t` | What you install |
|---|---|
| `linux`, `appimage` | cmake, gcc, pkg-config and the development packages of SDL2, SDL2_image, SDL2_mixer, theora, vorbis, ogg, Vulkan and zlib |
| `windows` | cmake and mingw-w64 |
| `android` | JDK 17, the Android SDK (platform 36, build-tools 35.0.0) and NDK 27 |
| `switch` | devkitPro with `switch-dev` and `switch-portlibs` |
| `macos` | osxcross with Apple's SDK, the MacPorts libraries and `rcodesign` ([0.2](#02-other-platforms)) |
| `web` | Emscripten: `emcc` in the `PATH`, or [emsdk](https://github.com/emscripten-core/emsdk) in `~/emsdk` |

`env.sh` looks for each one in its usual place (`~/Android/Sdk`, `/opt/devkitpro`, `/opt/osxcross`, `~/emsdk`). If yours is elsewhere, set its variable first (`ANDROID_HOME`, `DEVKITPRO`, `OSXCROSS`, `EMSDK`).

PS3 and PS4 are not in this package: use [`setup.sh`](#07-an-sdk-in-one-folder).
