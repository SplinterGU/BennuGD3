# BennuGD 3

**English** · [Español](README.es.md)

**[⬇ Download the latest release](https://github.com/SplinterGU/BennuGD3/releases/latest)**: the ready-made SDK is `bgd3-sdk-linux-x86_64.tar.gz`.

BennuGD 3 (BGD3) is a redesign of BennuGD2: a C engine (`libbgd3core`) with a BGDScript compiler and interpreter on top of
it, plus a native mode that translates a `.prg` to C and builds it for each platform.

- **One language, two paths:** `bgd3c x.prg` produces a `.dcb3` that `bgd3i` runs; `bgd3c -t c x.prg` produces C.
- **Platforms:** desktop, mobile, consoles and the web (see the table below).
- **Rendering:** Vulkan where the platform has it, with OpenGL as a fallback (see below).
- **Modules:** graphics, input (keyboard, mouse, gamepads with sensors, touch), sound, networking, ads, in-app purchases,
  debugging.

## Platforms

| Platform | `bgd3c -t` | Interpreter | Native program | Tested on |
|---|---|---|---|---|
| Linux 64-bit | `linux`, `appimage` | yes | yes | PC |
| Windows 64 and 32-bit | `windows` | yes | yes | Wine (64-bit) |
| macOS, Intel and Apple Silicon | `macos` | yes | yes | Intel Mac |
| Android | `android` | yes | yes | arm64 phone and emulator |
| Nintendo Switch | `switch` | yes | yes | emulator |
| PlayStation 3 | `ps3` | yes | yes | emulator (RPCS3) |
| PlayStation 4 | `ps4` | no | yes | console |
| Web browser (WebAssembly) | `web` | no | yes | Chromium |

Consoles need their homebrew toolchains; no file of the console makers is included. What each platform needs:
[Installing and building](docs/manual/00-building.md).

## Building the engine

```bash
git clone --recursive https://github.com/SplinterGU/BennuGD3.git
cd BennuGD3                                        # cloned without --recursive: git submodule update --init
```

Dependencies (Arch names; use the equivalents elsewhere): `git cmake gcc zlib sdl2 sdl2_image sdl2_mixer libtheora
libogg libvorbis vulkan-headers`.

```bash
cd vendor && ./build-sdl-gpu.sh linux && cd ..     # SDL_gpu (Windows and Android also build glslang)
./build.sh linux                                   # binaries end up in build/linux-gnu/bin
```

`./build.sh` takes `linux`, `linux32`, `windows`, `windows32`, `android`, `switch`, `macosx`, `ps3`, `ps4` and `web`
(`./build.sh <platform> clean` to clean). The 64-bit versions are the tested ones. `dependencies/` ships prebuilt SDL_gpu
for several platforms. Requirements and status of each one: `docs/bgd3/CROSS.md`.

To use the tools:

```bash
export PATH=$PATH:$PWD/build/linux-gnu/bin
```

Setting up the whole kit (requirements, environment variables, per-platform builds):
[Installing and building](docs/manual/00-building.md).

## A program

```bash
bgd3c examples/01-helloworld/01-helloworld.prg        # writes the .dcb3 next to the .prg
bgd3i examples/01-helloworld/01-helloworld.dcb3
```

There are more than twenty examples in `examples/` (mouse, keyboard, gamepads and sensors, sprites, sound, shaders,
collisions, scrolling, networking, processes, errors, rendering) and a complete game in `games/core`.

The `bgd3` command wraps the two above:

```sh
bgd3 build game.prg      # = bgd3c game.prg
bgd3 run game.dcb3       # = bgd3i game.dcb3
```

Names do not clash with BGD2 (`bgd3c`, `bgd3i`, `libbgd3*`, `libmod3_*`; `import "libmod_x"` is unchanged). BGD3 reads
BGD2 `.dcb` files; BGD2 rejects BGD3 ones. The file header decides, not the extension.

## Native programs and packages

```bash
bgd3c -t c --platform linux --project out/ game.prg  # C project; --platform all for every platform
cd out && ./build-linux.sh                           # also build-windows.sh, build-android.sh...
bgd3c -t windows game.prg                            # leaves the package in out/windows/ (see docs/bgd3/DEVKIT.md)
bgd3c -t android game.prg                            # APK; --release signs APK and AAB (docs/bgd3/ANDROID.md)
```

Options and generated files: `docs/bgd3/PROYECTO_C.md`; native mode: `docs/bgd3/NATIVE.md`.

`bgd3c -t` runs on Linux and macOS hosts. On Windows, use WSL (not tested yet).

## Rendering backend (Vulkan / OpenGL)

Vulkan comes first where the platform has it (Linux, Windows 64/32, Android; PS4 is Vulkan only). If it fails to start,
OpenGL is used and a warning goes to stderr (automatic mode). More in `docs/bgd3/RENDER.md`.

```
set_mode( 1280, 720 );                  // automatic: Vulkan and, if it cannot start, OpenGL
set_mode( 1280, 720, MODE_VULKAN );     // force Vulkan; fails (returns -1) if unavailable
set_mode( 1280, 720, MODE_OPENGL );     // force OpenGL; fails if unavailable
say( get_renderer() );                  // "vulkan", "opengl", or "" if there is no window yet
```

From outside, overriding the program: `VIDEO_RENDERER=auto|vulkan|opengl bgd3i program.dcb3`. The example
`examples/22-render` shows it. Changing the backend requires a restart.

## Tests

The core tests run with ctest (see `bgdcore/README.md`):

```bash
cmake -S bgdcore -B build-core && cmake --build build-core && ctest --test-dir build-core --output-on-failure
```

## Documentation

The **[manual](docs/manual/README.md)** (in English) covers installing, the language, every function and constant,
programming in C, the tools and the platforms. The other documents under `docs/` are internal notes, in Spanish:

- `docs/bgd3/`: design (`CAPAS.md`, `INSTANCES.md`), building (`NATIVE.md`, `PROYECTO_C.md`, `CROSS.md`,
  `HERRAMIENTAS.md`), `RENDER.md`, `SHADERS.md`, `ONERROR.md`, `MODULOS_USUARIO.md`.
- `bgdcore/README.md`: the low-level library.

## License

MIT, see `LICENSE.md`.

## Support the project

If BennuGD is useful to you, you can [support its development with a PayPal donation](https://www.paypal.com/donate/?hosted_button_id=FWQEW9A29VVAN).
