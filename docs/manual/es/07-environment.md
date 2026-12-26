# Variables de entorno

## Al ejecutar un programa

| Variable | Efecto |
|---|---|
| `VIDEO_RENDERER` | `auto`, `vulkan` u `opengl`; manda sobre el programa |
| `SCALE_RESOLUTION` | Como `screen.scale_resolution`: `ancho * 10000 + alto`; manda sobre el programa |
| `SCALE_RESOLUTION_ASPECTRATIO` | Como `screen.scale_resolution_aspectratio` (0, 1 o 2) |
| `OS_ID` | Valor que toma `os_id`, para probar el código de otra plataforma (solo `bgd3i`) |

```sh
VIDEO_RENDERER=opengl OS_ID=1003 bgd3i game.dcb3
```

## Al compilar

| Variable | Efecto |
|---|---|
| `BGDN_PATH` | Carpetas de los archivos `.bgdn`, separadas por `:`; sustituye a la predeterminada |
| `LANG` | Idioma del compilador, salvo que se dé `-l` |

## Al crear un paquete

Las leen `bgd3c -t <plataforma>` y los *scripts* de un proyecto en C.

| Variable | Efecto |
|---|---|
| `BGD_APP_NAME`, `BGD_VERSION`, `BGD_ICON` | Nombre, versión e icono; mandan sobre `package.ini` |
| `BGD_ANDROID_PACKAGE`, `BGD_VERSION_CODE`, `BGD_ADMOB_APP_ID` | Identificadores de Android; mandan sobre `package.ini` |
| `BGD_KEYSTORE`, `BGD_KEYALIAS` | Clave de firma de Android y su alias |
| `BGD_KEYSTORE_PASS`, `BGD_KEY_PASS` | Sus contraseñas, para que no las pida |
| `ANDROID_ABI` | Compila solo esa ABI, por ejemplo `arm64-v8a` |
| `BGD_CONSOLE` | `1` conserva la ventana de consola de un paquete de Windows |
| `ARCH` | `i686` para un paquete de Windows de 32 bits |
| `BGDN_OUT` | Carpeta donde queda el paquete |
| `APPIMAGETOOL`, `APPIMAGE_RUNTIME` | Dónde están las herramientas de AppImage |
| `BGDCORE_ROOT_WINDOWS`, `BGDCORE_ROOT_ANDROID`, `BGDCORE_ROOT_SWITCH`, `BGDCORE_ROOT_PS3`, `BGDCORE_ROOT_PS4`, `BGDCORE_ROOT_MACOS`, `BGDCORE_ROOT_WEB` | Otra `libbgd3core` para esa plataforma |
| `OSXCROSS_ARCH` | `x86_64` (por omisión) o `arm64`: el destino de macOS con osxcross |
| `RCODESIGN` | Dónde está `rcodesign`, si no está en el `PATH` |

## *Toolchains*

`JAVA_HOME`, `ANDROID_HOME`, `ANDROID_NDK`, `DEVKITPRO`, `PS3DEV`, `PSL1GHT`, `OSXCROSS` y `SDKROOT`: ver [instalar y compilar](00-building.md#02-otras-plataformas). Para PS4, `OPENORBIS` y `BGD_PS4_KIT` cuando no están en su sitio habitual.
