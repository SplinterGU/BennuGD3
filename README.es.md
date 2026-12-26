# BennuGD 3

[English](README.md) · **Español**

**[⬇ Descargar el último release](https://github.com/SplinterGU/BennuGD3/releases/latest)**: el SDK ya armado es `bgd3-sdk-linux-x86_64.tar.gz`.

BennuGD 3 (BGD3) es un rediseño de BennuGD2: un motor en C (`libbgd3core`) con un compilador y un intérprete de BGDScript
encima, y un modo nativo que traduce el `.prg` a C y lo compila para cada plataforma.

- **Un solo lenguaje, dos caminos:** `bgd3c x.prg` genera un `.dcb3` que ejecuta `bgd3i`; `bgd3c -t c x.prg` genera C.
- **Plataformas:** escritorio, móvil, consolas y web (ver la tabla siguiente).
- **Render:** Vulkan donde la plataforma lo tiene, con OpenGL de reserva (ver más abajo).
- **Módulos:** gráficos, input (teclado, ratón, mandos con sensores, táctil), sonido, red, anuncios, compras, depuración.

## Plataformas

| Plataforma | `bgd3c -t` | Intérprete | Programa nativo | Probado en |
|---|---|---|---|---|
| Linux 64 bits | `linux`, `appimage` | sí | sí | PC |
| Windows 64 y 32 bits | `windows` | sí | sí | Wine (64 bits) |
| macOS, Intel y Apple Silicon | `macos` | sí | sí | Mac Intel |
| Android | `android` | sí | sí | teléfono arm64 y emulador |
| Nintendo Switch | `switch` | sí | sí | emulador |
| PlayStation 3 | `ps3` | sí | sí | emulador (RPCS3) |
| PlayStation 4 | `ps4` | no | sí | consola |
| Navegador web (WebAssembly) | `web` | no | sí | Chromium |

Las consolas necesitan sus *toolchains* de *homebrew*; no se incluye ningún archivo de los fabricantes. Lo que pide cada
plataforma: [Instalar y compilar](docs/manual/es/00-building.md).

## Compilar el motor

```bash
git clone --recursive https://github.com/SplinterGU/BennuGD3.git
cd BennuGD3                                        # ya clonado sin --recursive: git submodule update --init
```

Dependencias (Arch; en otras distribuciones, los equivalentes): `git cmake gcc zlib sdl2 sdl2_image sdl2_mixer libtheora
libogg libvorbis vulkan-headers`.

```bash
cd vendor && ./build-sdl-gpu.sh linux && cd ..     # SDL_gpu (Windows y Android compilan también glslang)
./build.sh linux                                   # deja los binarios en build/linux-gnu/bin
```

`./build.sh` acepta `linux`, `linux32`, `windows`, `windows32`, `android`, `switch`, `macosx`, `ps3`, `ps4` y `web`
(`./build.sh <plataforma> clean` para limpiar). Se prueban las versiones de 64 bits. `dependencies/` trae SDL_gpu ya compilado
para varias plataformas. Requisitos y estado de cada una: `docs/bgd3/CROSS.md`.

Para usar las herramientas:

```bash
export PATH=$PATH:$PWD/build/linux-gnu/bin
```

Montar el kit completo (requisitos, variables de entorno y build de cada plataforma): `docs/bgd3/DEVKIT.md`.

## Un programa

```bash
bgd3c examples/01-helloworld/01-helloworld.prg        # genera el .dcb3 junto al .prg
bgd3i examples/01-helloworld/01-helloworld.dcb3
```

Hay más de veinte ejemplos en `examples/` (ratón, teclado, mandos y sensores, sprites, sonido, shaders, colisiones,
scroll, red, procesos, errores, render) y un juego completo en `games/core`.

También con un solo comando, `bgd3`, que llama a los dos anteriores:

```sh
bgd3 build juego.prg      # = bgd3c juego.prg
bgd3 run juego.dcb3       # = bgd3i juego.dcb3
```

Los nombres no chocan con BGD2 (`bgd3c`, `bgd3i`, `libbgd3*`, `libmod3_*`; el `import "libmod_x"` no cambia). BGD3 lee los
`.dcb` de BGD2; BGD2 rechaza los de BGD3. Manda la cabecera del fichero, no su extensión.

## Programa nativo y paquetes

```bash
bgd3c -t c --platform linux --project out/ juego.prg  # proyecto C; --platform all para todas
cd out && ./build-linux.sh                           # también build-windows.sh, build-android.sh...
bgd3c -t windows juego.prg                            # deja el paquete en out/windows/ (ver docs/bgd3/DEVKIT.md)
bgd3c -t android juego.prg                            # APK; --release firma APK y AAB (docs/bgd3/ANDROID.md)
```

Detalle de opciones y de lo que se genera: `docs/bgd3/PROYECTO_C.md`; el modo nativo: `docs/bgd3/NATIVE.md`.

## Backend de render (Vulkan / OpenGL)

Vulkan es lo primero donde la plataforma lo tiene (Linux, Windows 64/32, Android; PS4 es solo Vulkan). Si no arranca,
se usa OpenGL y se avisa por stderr (modo automático). Más en `docs/bgd3/RENDER.md`.

```
set_mode( 1280, 720 );                  // automático: Vulkan y, si no arranca, OpenGL
set_mode( 1280, 720, MODE_VULKAN );     // fuerza Vulkan; si no existe, falla (devuelve -1)
set_mode( 1280, 720, MODE_OPENGL );     // fuerza OpenGL; si no existe, falla
say( get_renderer() );                  // "vulkan", "opengl", o "" si aún no hay ventana
```

Desde fuera, y mandando sobre el programa: `VIDEO_RENDERER=auto|vulkan|opengl bgd3i programa.dcb3`. El ejemplo
`examples/22-render` lo muestra. Cambiar de backend exige reiniciar.

## Pruebas

Los tests del núcleo se ejecutan con ctest (ver `bgdcore/README.md`):

```bash
cmake -S bgdcore -B build-core && cmake --build build-core && ctest --test-dir build-core --output-on-failure
```

## Documentación

- `docs/bgd3/`: diseño (`CAPAS.md`, `INSTANCES.md`), compilación (`NATIVE.md`, `PROYECTO_C.md`, `CROSS.md`,
  `HERRAMIENTAS.md`), `RENDER.md`, `SHADERS.md`, `ONERROR.md`, `MODULOS_USUARIO.md`.
- `bgdcore/README.md`: la librería de bajo nivel.

## Licencia

MIT, ver `LICENSE.md`.

## Apoya el proyecto

Si BennuGD te resulta útil, puedes [apoyar su desarrollo con una donación por PayPal](https://www.paypal.com/donate/?hosted_button_id=FWQEW9A29VVAN).
