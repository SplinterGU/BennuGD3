#!/bin/bash
# Assembles a BGD3 SDK from the builds of this tree. Usage: make_sdk.sh <new folder> [target...]
# With BGD3_SDK_PARTIAL=1 the folder takes only the targets given (the machines of a CI build one each); the parts are
# copied together and `make_sdk.sh --finish <folder>` adds the tools' entry points and env.sh.
# Targets: folders of build/, already built (default: all the known ones that are). The SDK keeps the layout of the source
# tree (build/<target>, bgdcore/include, ...), so `bgd3c -t` works from wherever it is unpacked. Toolchains (compilers,
# NDK, devkitPro, ps3dev, OpenOrbis...) and Sony's files are never included: each user installs their own.
set -e
shopt -s nullglob
ROOT=$(cd "$(dirname "$0")/../../.." && pwd -P)
HOST=linux-gnu
ANDROID="aarch64-linux-android armv7a-linux-androideabi x86_64-linux-android i686-linux-android"
KNOWN="$HOST x86_64-w64-mingw32 i686-w64-mingw32 $ANDROID aarch64-none-elf x86_64-apple-darwin14 powerpc64-ps3-elf
       x86_64-ps4-elf-vulkan wasm32-emscripten arm64-apple-darwin21.4"

die() { echo "$*" >&2; exit 1; }

# the entry points of the machine that runs the SDK, and env.sh
finish() {
    [ -d "$1/build/$HOST/bin" ] || die "$1: the SDK has no $HOST tools"
    mkdir -p "$1/bin"
    for tool in bgd3 bgd3c bgd3i moddesc; do
        printf '#!/bin/sh\nROOT=$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)\n. "$ROOT/env.sh"\nexec "$ROOT/build/linux-gnu/bin/%s" "$@"\n' $tool > "$1/bin/$tool"
        chmod 755 "$1/bin/$tool"
    done
    cat > "$1/env.sh" <<'ENV'
# BGD3 SDK: looks for the toolchains in their usual places; a variable you have already set is kept.
# The tools in bin/ read this file by themselves; to have them in the PATH:  . <sdk>/env.sh  (bash)
_sdk=$(cd "$(dirname "${BASH_SOURCE:-${ROOT:+$ROOT/env.sh}}")" 2>/dev/null && pwd)
[ -z "$_sdk" ] || PATH="$_sdk/bin:$PATH"
_first() { for _d in "$@"; do if [ -d "$_d" ]; then echo "$_d"; return; fi; done; }
: "${ANDROID_HOME:=$(_first "$HOME/Android/Sdk" /opt/android-sdk)}"
[ -z "$ANDROID_HOME" ] || : "${ANDROID_NDK:=$(ls -d "$ANDROID_HOME"/ndk/* 2>/dev/null | sort -V | tail -n 1)}"
: "${DEVKITPRO:=$(_first /opt/devkitpro)}"
: "${OSXCROSS:=$(_first /opt/osxcross)}"
if [ -z "$JAVA_HOME" ]; then _j=$(_first /usr/lib/jvm/java-17-openjdk*); [ -z "$_j" ] || JAVA_HOME=$_j; fi
if [ -n "$JAVA_HOME" ]; then PATH="$JAVA_HOME/bin:$PATH"; export JAVA_HOME; fi
if [ -n "$OSXCROSS" ]; then export OSXCROSS; PATH="$PATH:$OSXCROSS/target/bin"; fi
if ! command -v emcc >/dev/null 2>&1; then
    _e=${EMSDK:-$HOME/emsdk}
    if [ -x "$_e/upstream/emscripten/emcc" ]; then export EMSDK=$_e EM_CONFIG=$_e/.emscripten; PATH="$PATH:$_e/upstream/emscripten"; fi
fi
[ -z "$ANDROID_HOME" ] || export ANDROID_HOME ANDROID_NDK
[ -z "$DEVKITPRO" ] || export DEVKITPRO
export PATH
ENV
}

[ $# -ge 1 ] || die "usage: make_sdk.sh <new folder> [target...]  |  make_sdk.sh --finish <folder>"
if [ "$1" = --finish ]; then finish "$(realpath -m "$2")"; exit 0; fi
OUT=$(realpath -m "$1"); shift
[ ! -e "$OUT" ] || die "$OUT already exists: give a new folder"

built() { [ -f "$ROOT/build/$1/bgdcore/include/bgdcore/config.h" ] || [ -f "$ROOT/build/$1/include/bgdcore/config.h" ]; }
is_android() { case " $ANDROID " in *" $1 "*) return 0 ;; esac; return 1; }

TARGETS=("$@")
if [ ${#TARGETS[@]} = 0 ]; then for t in $KNOWN; do if built $t; then TARGETS+=($t); fi; done; fi
if [ "$BGD3_SDK_PARTIAL" != 1 ]; then case " ${TARGETS[*]} " in *" $HOST "*) ;; *) TARGETS=($HOST "${TARGETS[@]}") ;; esac; fi

# copy <source, relative to the tree or absolute> [destination, relative to the SDK]. Links are followed
copy() {
    local s=$1 d=$OUT/${2:-$1}
    case $s in /*) ;; *) s=$ROOT/$s ;; esac
    mkdir -p "$(dirname "$d")"
    if [ -d "$s" ]; then
        mkdir -p "$d"
        tar -C "$s" -ch --hard-dereference --exclude=__pycache__ --exclude=.git --exclude=.gradle --exclude=local.properties \
            --exclude=CMakeFiles --exclude='*.prx' --exclude='*.sprx' . | tar -C "$d" -x
    else
        cp -Lp "$s" "$d"
    fi
}

re_quote() { printf '%s' "$1" | sed -e 's/[][\.*^$+?(){}|]/\\&/g'; }          # for sed -E and grep -E
to_quote() { printf '%s' "$1" | sed -e 's/[\&|]/\\&/g'; }                     # for the replacement of s|...|...|

# rewrites the paths of this machine in a file of the SDK, copying what they point to
relocate() {
    local path=$1 build=$2 ref rel base C='[^;"[:space:]()]'
    while read -r ref; do
        rel=${ref#"$ROOT"/}
        if [ -e "$ref" ] && [ "$rel" != . ] && [ "$rel" != build ] && [ "$rel" != "$build" ]; then copy "$rel"; fi
    done < <(grep -ohE "$(re_quote "$ROOT")/[^;\"[:space:])]*" "$path" | sort -u)
    case $path in
        *.cmake) base='${CMAKE_CURRENT_LIST_DIR}/'$(realpath -m --relative-to="$(dirname "$path")" "$OUT") ;;
        *.pc)    base='${pcfiledir}/'$(realpath -m --relative-to="$(dirname "$path")" "$OUT") ;;
        *)       base='$ROOT/'$(realpath -m --relative-to="$OUT/$build" "$OUT") ;;         # sourced with ROOT = the build folder
    esac
    local args=(-e "s|$(re_quote "$ROOT")|$(to_quote "$base")|g")
    # Emscripten's sysroot is elsewhere on each computer, and emcc finds its own headers
    args+=(-e "s|$C*/sysroot/include(/SDL2)?||g")
    # toolchain files recorded by their full path: each user's NDK and OpenOrbis are elsewhere
    args+=(-e "s|$C*/toolchains/llvm/prebuilt/$C*/lib(z)\.so|\1|g")                        # the NDK's zlib, by name
    local kit=${BGD_PS4_KIT:-$HOME/ps4dev/ps4kit} var
    case $path in
        *.cmake)
            args+=(-e "s|$C*/openorbis(/usr/)|\$ENV{OPENORBIS}\1|g")
            # the PS4 kit is the user's: BGD_PS4_KIT, by default $HOME/ps4dev/ps4kit
            args+=(-e "s|$(re_quote "$kit")|\$ENV{BGD_PS4_KIT}|g")
            for var in DEVKITPRO PS3DEV OSXCROSS; do                                         # installed elsewhere on each computer
                if [ -n "${!var}" ]; then kit=${!var}; args+=(-e "s|$(re_quote "${kit%/}")/|\$ENV{$var}/|g"); fi
            done ;;
        *.env)
            args+=(-e 's|^export BGD_PS4_KIT=.*$|export BGD_PS4_KIT="${BGD_PS4_KIT:-$HOME/ps4dev/ps4kit}"|')
            args+=(-e '/^export OPENORBIS=/d') ;;                                            # env.sh finds it
    esac
    sed -E -i "${args[@]}" "$path"
}

mkdir -p "$OUT"
for d in bgdcore/include bgdapps/bgdc/templates scripts/bgd3/cross android_template docs/manual examples \
         vendor/sdl-gpu/include LICENSE.md WhatsNew.txt README.md; do
    copy $d
done

for t in "${TARGETS[@]}"; do
    b=build/$t; B=$ROOT/$b
    built $t || die "$b is not built"
    desktop=0; case $t in $HOST|*-w64-mingw32|*apple*) desktop=1 ;; esac
    if [ $desktop = 1 ] || is_android $t; then
        copy $b/bin
    else                                                          # consoles: only the static libraries are linked into the game
        for lib in "$B"/bin/*.a; do copy "${lib#"$ROOT"/}"; done
    fi
    for d in bgdcore/include include ps3-gl sdlgpu/SDL_gpu/include sdlgpu/SDL_gpu/lib; do
        if [ -d "$B/$d" ]; then copy $b/$d; fi
    done
    for f in "$B"/*.cmake "$B"/*.env "$B"/*.pc "$B"/*.a; do
        if [ "$(basename "$f")" != cmake_install.cmake ]; then copy "${f#"$ROOT"/}"; fi
    done
    gpu=vendor/sdl-gpu/build/$t/SDL_gpu
    for d in include lib; do if [ -d "$ROOT/$gpu/$d" ]; then copy $gpu/$d; fi; done
    case $t in *-w64-mingw32) copy /usr/$t/include/SDL2 vendor/mingw/$t/include/SDL2 ;; esac     # with the SDK: the user only needs the mingw-w64 compiler
    if is_android $t; then
        copy vendor/android/$t
        copy bgdmodules/libmod_ads/AdsModule.java; copy bgdmodules/libmod_iap/IAPModule.java
    fi
    if [ $t = x86_64-ps4-elf-vulkan ]; then
        for d in scripts/bgd3/native/ps4_vulkan scripts/bgd3/native/ps4_theora.sh scripts/bgd3/native/ps4_sdl2_input.sh vendor/patches; do copy $d; done
    fi

    while read -r f; do
        case $t in
            *-w64-mingw32)
                mingw='${CMAKE_CURRENT_LIST_DIR}/'$(realpath -m --relative-to="$(dirname "$f")" "$OUT")/vendor/mingw/$t/include
                sed -i "s|/usr/$t/include|$(to_quote "$mingw")|g" "$f" ;;
        esac
        relocate "$f" $b
    done < <(find "$OUT/$b" \( -name '*.cmake' -o -name '*.env' -o -name '*.pc' \) ! -type d)

    case $t in *-w64-mingw32) bash "$ROOT/scripts/bgd3/cross/mingw_deps.sh" $t "$OUT/$b/bin" > /dev/null ;; esac
    if [ $t = $HOST ] && [ -f "$ROOT/$gpu/lib/libSDL2_gpu.so" ]; then cp -Lp "$ROOT/$gpu/lib/libSDL2_gpu.so" "$OUT/$b/bin/"; fi     # found through $ORIGIN
done

if [ "$BGD3_SDK_PARTIAL" != 1 ]; then finish "$OUT"; fi

left=$(find "$OUT" \( -name '*.prx' -o -name '*.sprx' \))
[ -z "$left" ] || die "files that must not be distributed: $left"
echo "SDK in $OUT: ${TARGETS[*]}"
