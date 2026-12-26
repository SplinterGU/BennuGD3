# 4. Tools and platforms

| Tool | What it does |
|---|---|
| `bgd3c` | Compiler: from `.prg` to `.dcb3`, to C, or to a package for a platform |
| `bgd3i` | Interpreter: runs a `.dcb3` (or a BGD2 `.dcb`) |
| `bgd3` | Launcher: `bgd3 build` and `bgd3 run` |

After `./build.sh linux` they are in `build/linux-gnu/bin`, and find their libraries next to them: adding that folder to `PATH` is enough.

A program runs in two ways: interpreted, or translated to C and compiled, which is faster and what the packages contain. Both behave the same: see [4.8](#48-interpreted-or-native).

## 4.1 bgd3c

```sh
bgd3c hello.prg                  # writes hello.dcb3
bgd3i hello.dcb3
```

| Option | Effect |
|---|---|
| `-o file` | Output file |
| `-t target` | `dcb` (default), `c`, or a platform (see [4.5](#45-packages)) |
| `-D name=text` | Define a macro: `-DGREETING=\"hi\"` |
| `-i dir` | Add a folder where files and modules are searched |
| `-p`, `--pedantic` | Every variable must be declared (`-Ca` allows automatic declaration) |
| `-v` | Warn also when an implicit conversion loses decimals |
| `-g` | Keep debugging information (see [4.6](#46-debugging)) |
| `-q` | Quiet: only warnings and errors, without the credits and the summary |
| `-z` | Compressed DCB |
| `-f file`, `-a` | Store a file, or every file the program uses, inside the DCB |
| `-s stub` | Make an executable from an interpreter and the DCB |
| `--libmode`, `-L lib.dcl` | Build a library, or use one |
| `-l language` | Locale |
| `-d` | Debug output of the compiler |

**One executable.** The stub is `bgd3i`; the result needs execute permission.

```sh
bgd3c -s build/linux-gnu/bin/bgd3i -o hello hello.prg && chmod +x hello
```

It still uses the libraries of BGD3: to give it to someone else, make a [package](#45-packages).

**Libraries.** A file of functions and processes compiled apart. Give `-L` the whole file name:

```sh
bgd3c --libmode mylib.prg            # writes mylib.dcl
bgd3c -L mylib.dcl game.prg
```

## 4.2 bgd3i

```
bgd3i [-d] [-i dir] program[.dcb3] [arguments of the program]
```

`-i` adds a folder to search; `-d` prints debugging messages, more with each repetition. The arguments reach the program in `argc` and `argv`.

`bgd3 build game.prg` and `bgd3 run game.dcb3` call the compiler and the interpreter.

## 4.3 The generated C

```sh
bgd3c -t c -o hello.c hello.prg
```

The C file only needs `libbgd3core`; compile it as any program of [part 3](03-c.md#31-build-a-program). It does not depend on the platform: generate it once and compile it with the compiler of each target.

## 4.4 A C project

```sh
bgd3c -t c --project proj --platform linux game.prg
cmake -S proj -B proj/build && cmake --build proj/build
```

| Option | Effect |
|---|---|
| `--project dir` | Write the C and what is needed to build it: CMake, Makefile, scripts |
| `--platform p` | `linux` (default), `appimage`, `windows`, `macos`, `android`, `switch`, `ps3`, `ps4`, `web`, `all` |
| `--bgdcore dir` | Where `libbgd3core` is (an installed prefix or a build folder) |
| `--data dir` | Folder of the resources, if not the one of the `.prg` |

## 4.5 Packages

One command builds what you distribute. It needs the engine built for that platform (`./build.sh <platform>`) and, for consoles and Android, its toolchain: see [part 0](00-building.md).

```sh
bgd3c -t windows game.prg        # out/windows/game-windows.zip
```

| `-t` | In `out/<platform>/` |
|---|---|
| `linux` | Folder `game/` (`start.sh`, `lib/`, `data/`) and `game-linux.zip` |
| `appimage` | `game-x86_64.AppImage` |
| `windows` | Folder `game/` and `game-windows.zip` |
| `macos` | `game.app` and `game-macos.zip` |
| `android` | `game.apk`; with `--release`, also `game.aab` ([Android](00-building.md#03-android)) |
| `switch` | `game.nro` |
| `ps3` | `game.pkg` and `game.self` |
| `ps4` | `game.pkg` |
| `web` | `index.html` with its files, and `game-web.zip` ([web](00-building.md#08-web)) |

`out/` is created next to the `.prg` (`--out dir` changes it), and the intermediate work in `.bgd3c-<platform>/`.

**Resources.** The folder is never copied whole. A package takes every string of the program that names a file of its folder, plus what `resources.list` lists (files, folders or patterns such as `img/*.png`), minus what `resources-ignore.list` lists. **Names built while running** (`"level" + n + ".png"`) must be in `resources.list`. Paths are relative to the program and must not leave its folder.

**package.ini.** Name, version and icons of the package, in the folder of the game (`<game>.package.ini` if it has several programs). For consoles and Android it is created the first time; empty values take the default.

| Keys | For |
|---|---|
| `title`, `author`, `version` | All |
| `android_package`, `android_version_code`, `android_icon`, `android_abis`, `android_keystore`, `android_keyalias`, `android_admob_app_id` | Android |
| `switch_icon` | Switch |
| `ps3_title_id`, `ps3_content_id`, `ps3_version`, `ps3_icon`, `ps3_background`, `ps3_pkg` | PS3 |
| `ps4_title_id`, `ps4_version`, `ps4_icon` | PS4 |

Set your own `android_package` and title ids before publishing, and do not change them afterwards.

**Platforms.** PS4 has no interpreter: only packages. Ads and in-app purchases are for Android; Steam for Linux, Windows and macOS.

An empty key takes: `title` the name of the program, `version` 1.0, `android_package` `com.bgd3.<game>`, `android_version_code` 1, `android_abis` `arm64-v8a,armeabi-v7a,x86_64`, `android_admob_app_id` the test one of Google, and `android_icon` the icon of the template (a PNG of 512x512).

**Notes by platform.** A Linux package or AppImage needs a glibc at least as new as that of the machine that built it: for old distributions, build in a container with a stable Debian. An AppImage runs in `~/.local/share/<name>/`, with links to the resources, and saved games stay there; a program cannot rewrite a file that came in the package. A `.app` built on a Mac carries the Homebrew libraries it uses and is signed for local use only; distributing it with a Developer ID and notarization is a separate step.

## 4.6 Debugging

`say` writes to the terminal (on Android, `adb logcat -s bgd3`; on Windows packages set `BGD_CONSOLE=1` when packaging to keep the console). `onerror` catches run time errors (see [part 1](01-language.md)).

**Debugger.** Interpreted programs only. Import `libmod_debug`, compile with `-g` and run:

```
import "libmod_debug";
```

| Keys | Action |
|---|---|
| Left Alt + C | Open and close the console |
| Left Alt + X | Quit the program |
| F1 | Help |
| F5, F7, F8, F10, F11 | Go, trace one instruction, step over, next frame, next process |
| F2, Shift + F2 | List the processes |

In the console: `INSTANCES`, `GLOBALS`, `LOCALS p`, `PRIVATES p`, `PUBLICS p`, `BREAK p`, `DELETE p`, `SHOW expression`, `KILL p`, `SLEEP p`, `WAKEUP p`, `FREEZE p`, `RUN p`. `trace(n)` sets the level of the messages of `-d` from the program; in C it does nothing.

## 4.7 Modules of your own

A module adds functions written in C, which may use another library. It has two parts that give the same result:

| Part | Used by |
|---|---|
| A shared library `libmod3_name`, with the table of its functions | `bgd3i` |
| A file `libmod_name.bgdn`, which says how to translate each call and what to compile and link | `bgd3c -t c` and the packages |

The program says `import "libmod_name";`. [Modules of your own](04-modules.md) explains how to write one, with a complete example.

## 4.8 Interpreted or native

The same `.prg` can be run by `bgd3i` or translated to C and compiled (**native**). There is one compiler: both start from the same intermediate code, so syntax, types, errors and behaviour are the same.

| | Interpreted | Native |
|---|---|---|
| How | `bgd3c game.prg`, `bgd3i game.dcb3` | `bgd3c -t c`, or a package with `-t <platform>` |
| You need | The BGD3 tools | Also a C compiler, or the toolchain of the platform |
| What runs | The `.dcb3`, on `bgd3i` and the module libraries | A program that links only `libbgd3core` |
| Speed | Slower | Faster |
| Debugger (`libmod_debug`) | Yes | No |
| Making a library (`--libmode`) | Yes | No; a program that uses one (`-L`) can be translated |
| Modules of your own | The shared library | The `.bgdn` file |
| BGD2 `.dcb` files | Runs them | No: it needs the sources |
| PS4 | No | Yes |
| Web | No | Yes |

Work interpreted, which is quicker to try and can be debugged, and distribute packages, which are native.
