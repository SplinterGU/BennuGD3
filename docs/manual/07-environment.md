# Environment variables

## When a program runs

| Variable | Effect |
|---|---|
| `VIDEO_RENDERER` | `auto`, `vulkan` or `opengl`; overrides the program |
| `SCALE_RESOLUTION` | As `screen.scale_resolution`: `width * 10000 + height`; overrides the program |
| `SCALE_RESOLUTION_ASPECTRATIO` | As `screen.scale_resolution_aspectratio` (0, 1 or 2) |
| `OS_ID` | Value that `os_id` takes, to try the code of another platform (only `bgd3i`) |

```sh
VIDEO_RENDERER=opengl OS_ID=1003 bgd3i game.dcb3
```

## When compiling

| Variable | Effect |
|---|---|
| `BGDN_PATH` | Folders of the `.bgdn` files, separated by `:`; replaces the default one |
| `LANG` | Locale of the compiler, unless `-l` is given |

## When building a package

Read by `bgd3c -t <platform>` and by the scripts of a C project.

| Variable | Effect |
|---|---|
| `BGD_APP_NAME`, `BGD_VERSION`, `BGD_ICON` | Name, version and icon; they win over `package.ini` |
| `BGD_ANDROID_PACKAGE`, `BGD_VERSION_CODE`, `BGD_ADMOB_APP_ID` | Android identifiers; they win over `package.ini` |
| `BGD_KEYSTORE`, `BGD_KEYALIAS` | Android signing key and its alias |
| `BGD_KEYSTORE_PASS`, `BGD_KEY_PASS` | Its passwords, to avoid being asked |
| `ANDROID_ABI` | Build only that ABI, for example `arm64-v8a` |
| `BGD_CONSOLE` | `1` keeps the console window of a Windows package |
| `ARCH` | `i686` for a 32-bit Windows package |
| `BGDN_OUT` | Folder where the package is left |
| `APPIMAGETOOL`, `APPIMAGE_RUNTIME` | Where the AppImage tools are |
| `BGDCORE_ROOT_WINDOWS`, `BGDCORE_ROOT_ANDROID`, `BGDCORE_ROOT_SWITCH`, `BGDCORE_ROOT_PS3`, `BGDCORE_ROOT_PS4`, `BGDCORE_ROOT_MACOS`, `BGDCORE_ROOT_WEB` | Another `libbgd3core` for that platform |
| `OSXCROSS_ARCH` | `x86_64` (default) or `arm64`: the macOS target with osxcross |
| `RCODESIGN` | Where `rcodesign` is, when it is not in the `PATH` |

## Toolchains

`JAVA_HOME`, `ANDROID_HOME`, `ANDROID_NDK`, `DEVKITPRO`, `PS3DEV`, `PSL1GHT`, `OSXCROSS` and `SDKROOT`: see [installing and building](00-building.md#02-other-platforms). For PS4, `OPENORBIS` and `BGD_PS4_KIT` when they are not in their usual place.
