#!/bin/bash
# Builds a BGD3 SDK on this computer: downloads what can be downloaded, compiles the engine for the platforms asked
# for and leaves the SDK in one folder.
#
#   setup.sh [options] platform...
#   platforms: linux windows windows32 android switch ps3 ps4 macos web  (linux is always built: the tools run there)
#   options:   --sdk DIR          where the SDK is assembled (default ~/bgd3-sdk); must not exist
#              --toolchains DIR   where toolchains are downloaded (default ~/bgd3-toolchains)
#              --source DIR       BGD3 sources; downloaded there if missing (default: the tree this script is in)
#              --packages         install the distribution packages first (asks for sudo)
#
# A toolchain that is already installed is used when its variable points to it: ANDROID_HOME, ANDROID_NDK, DEVKITPRO,
# PS3DEV, OPENORBIS, BGD_PS4_KIT, OSXCROSS; Emscripten when emcc is in the PATH or EMSDK points to an emsdk.
# Nothing is ever deleted.
# Never downloaded, obtaining them is the user's responsibility: Sony's files (PS4) and Apple's SDK (macOS, give it
# with OSXCROSS_SDK_TARBALL=<MacOSX*.sdk.tar.*>).
set -u

REPO=${BGD3_REPO:-https://github.com/SplinterGU/BennuGD3}
NDK_VERSION=27.0.12077973
CMDLINE_TOOLS=https://dl.google.com/android/repository/commandlinetools-linux-13114758_latest.zip
PACBREW=https://pacman.mydedibox.fr/pacbrew/packages
PS4SDL=https://github.com/SplinterGU/SDL_PS4      # our fork of PacBrew/SDL, branch bgd3
PS4SDL_COMMIT=b2148d325e529ff07b4f8b3167f1db5190f271ed
PS3TOOLCHAIN=https://github.com/ps3dev/ps3toolchain
PS3TOOLCHAIN_COMMIT=de85d7d
OSXCROSS_REPO=https://github.com/tpoechtrager/osxcross
EMSDK_REPO=https://github.com/emscripten-core/emsdk
EM_VERSION=7.0.5

usage() { sed -n '2,/^set -u/s/^# \{0,1\}//p' "$0"; exit "${1:-0}"; }
die()   { echo "setup: $*" >&2; exit 1; }
need()  { for t in "$@"; do command -v "$t" >/dev/null || die "'$t' is needed: install it (or use --packages)"; done; }
fetch() { [ -f "$2" ] || { curl -fL --retry 3 -o "$2.part" "$1" && mv "$2.part" "$2"; }; }      # url file

SDK=$HOME/bgd3-sdk; TC=$HOME/bgd3-toolchains; SRC=; PACKAGES=0; PLATFORMS=()
while [ $# -gt 0 ]; do
    case $1 in
        --sdk) SDK=$2; shift ;;
        --toolchains) TC=$2; shift ;;
        --source) SRC=$2; shift ;;
        --packages) PACKAGES=1 ;;
        -h|--help) usage ;;
        linux) ;;
        windows|windows32|android|switch|ps3|ps4|macos|web) PLATFORMS+=("$1") ;;
        *) usage 1 ;;
    esac
    shift
done
PLATFORMS=(linux ${PLATFORMS[@]+"${PLATFORMS[@]}"})
SDK=$(realpath -m "$SDK"); TC=$(realpath -m "$TC")
[ -e "$SDK" ] && die "$SDK already exists: give another folder with --sdk"
mkdir -p "$TC/dl" "$TC/logs" || die "cannot write in $TC"

# ---- sources
HERE=$(cd "$(dirname "$0")" && pwd)
if [ -z "$SRC" ]; then
    if [ -f "$HERE/../../../build.sh" ]; then SRC=$(cd "$HERE/../../.." && pwd); else SRC=$TC/BennuGD3; fi
fi
SRC=$(realpath -m "$SRC")
need git curl
if [ ! -f "$SRC/build.sh" ]; then git clone --recurse-submodules "$REPO" "$SRC" || die "could not download the sources"
else git -C "$SRC" submodule update --init --recursive || die "could not download the submodules"; fi
[ -f "$SRC/scripts/bgd3/sdk/make_sdk.sh" ] || die "these sources have no SDK support (scripts/bgd3/sdk/make_sdk.sh)"
if [ $PACKAGES = 1 ]; then
    "$SRC/scripts/bgd3/setup.sh" --install $(printf '%s\n' "${PLATFORMS[@]}" | grep -x 'linux\|windows\|android') ||
        echo "setup: some packages are missing; the platforms that need them will fail" >&2
fi
need cmake make gcc pkg-config python3

engine() { (cd "$SRC" && ./build.sh "$@"); }
sdlgpu() { (cd "$SRC/vendor" && ./build-sdl-gpu.sh "$@"); }

p_linux()     { sdlgpu linux && engine linux; }
p_windows()   { need x86_64-w64-mingw32-gcc && sdlgpu windows && engine windows; }
p_windows32() { need i686-w64-mingw32-gcc && sdlgpu windows32 && engine windows32; }

p_android() {
    need java javac unzip autoreconf libtoolize
    export ANDROID_HOME=${ANDROID_HOME:-$TC/android-sdk}
    export ANDROID_NDK=${ANDROID_NDK:-$ANDROID_HOME/ndk/$NDK_VERSION}
    export ANDROID_NDK_HOME=$ANDROID_NDK ANDROID_SDK_ROOT=$ANDROID_HOME
    if [ ! -d "$ANDROID_NDK" ] || [ ! -d "$ANDROID_HOME/platforms/android-36" ] ||
       [ ! -d "$ANDROID_HOME/build-tools/35.0.0" ]; then
        SM=$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager
        if [ ! -x "$SM" ]; then
            fetch "$CMDLINE_TOOLS" "$TC/dl/android-cmdline-tools.zip" || return 1
            mkdir -p "$ANDROID_HOME/cmdline-tools"
            unzip -q -n "$TC/dl/android-cmdline-tools.zip" -d "$TC/dl/android-cmdline-tools" || return 1
            cp -r "$TC/dl/android-cmdline-tools/cmdline-tools" "$ANDROID_HOME/cmdline-tools/latest" || return 1
        fi
        # Google's licences are accepted by the user, never by this script
        "$SM" "platforms;android-36" "build-tools;35.0.0" "platform-tools" "ndk;$NDK_VERSION" >&3 2>&1 || return 1     # >&3: the licence question is seen
    fi
    [ -d "$SRC/vendor/android" ] || "$SRC/vendor/build-android-deps.sh" || return 1
    for t in armv7a-linux-androideabi aarch64-linux-android i686-linux-android x86_64-linux-android; do
        sdlgpu $t vulkan || return 1
    done
    engine android
}

p_switch() {
    export DEVKITPRO=${DEVKITPRO:-/opt/devkitpro}
    if [ ! -f "$DEVKITPRO/portlibs/switch/lib/libSDL2.a" ]; then
        command -v dkp-pacman >/dev/null && [ $PACKAGES = 1 ] ||
            { echo "install devkitPro (https://devkitpro.org/wiki/devkitPro_pacman); with --packages this script then adds: switch-dev switch-portlibs"; return 1; }
        sudo dkp-pacman -S --needed switch-dev switch-portlibs || return 1
    fi
    sdlgpu switch && engine switch
}

p_ps3() {
    export PS3DEV=${PS3DEV:-$TC/ps3dev}
    export PSL1GHT=${PSL1GHT:-$PS3DEV}
    export PATH=$PATH:$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin
    need autoreconf libtoolize g++ patch bison flex makeinfo wget
    if [ ! -f "$PS3DEV/portlibs/ppu/lib/libSDL2.a" ]; then
        W=$TC/ps3toolchain
        if [ ! -d "$W" ]; then
            git clone "$PS3TOOLCHAIN" "$W" && git -C "$W" checkout -q $PS3TOOLCHAIN_COMMIT || return 1
        fi
        mkdir -p "$PS3DEV" || return 1
        # GCC does not build with a PC compiler this new unless these headers come first
        for s in "$W"/scripts/00[26]-*.sh; do
            grep -q BGD3 "$s" || sed -i '/config.sub ${GCC}$/a\  sed -i '\''0,/#include "safe-ctype.h"/s//\\/* BGD3 *\\/\\n#ifdef __cplusplus\\n# include <memory>\\n# ifdef INCLUDE_SSTREAM\\n#  include <sstream>\\n# endif\\n#endif\\n&/'\'' ${GCC}/gcc/system.h' "$s"
        done
        # every step but the debuggers (3 and 7), which the games do not need
        (cd "$W" && ./toolchain.sh 1 && ./toolchain.sh 2 4 5 6 8 9) || return 1
    fi
    # ps3libraries installs Tremor over libogg and its types header lacks ogg_uint16_t: libogg's one is put back
    H=$PS3DEV/portlibs/ppu/include/ogg/config_types.h
    if [ "$PS3DEV" = "$TC/ps3dev" ] && ! grep -q ogg_uint16_t "$H"; then
        cp -n "$H" "$H.tremor"
        printf '%s\n' '#ifndef __CONFIG_TYPES_H__' '#define __CONFIG_TYPES_H__' '#include <stdint.h>' \
            'typedef int16_t ogg_int16_t;' 'typedef uint16_t ogg_uint16_t;' 'typedef int32_t ogg_int32_t;' \
            'typedef uint32_t ogg_uint32_t;' 'typedef int64_t ogg_int64_t;' 'typedef uint64_t ogg_uint64_t;' '#endif' > "$H"
    fi
    engine ps3
}

p_ps4() {
    export BGD_PS4_KIT=${BGD_PS4_KIT:-$TC/ps4kit}
    if [ -z "${OPENORBIS:-}" ]; then
        export OPENORBIS=$TC/pacbrew/opt/pacbrew/ps4/openorbis
        if [ ! -d "$OPENORBIS/usr/lib" ]; then
            mkdir -p "$TC/pacbrew" "$TC/dl/ps4"
            while read -r sum f; do
                fetch "$PACBREW/$f" "$TC/dl/ps4/$f" || return 1
                echo "$sum  $TC/dl/ps4/$f" | sha256sum -c --quiet || return 1
                # the packages carry Sony's modules: they are left out on purpose
                tar -xf "$TC/dl/ps4/$f" -C "$TC/pacbrew" --exclude='*.prx' --exclude='*.sprx' opt || return 1
            done < "$SRC/scripts/bgd3/sdk/ps4-packages.sha256"
        fi
    fi
    export OO_PS4_TOOLCHAIN=$OPENORBIS
    if [ ! -f "$OPENORBIS/usr/lib/libtheoradec.a" ]; then
        fetch https://downloads.xiph.org/releases/theora/libtheora-1.1.1.tar.gz "$TC/dl/libtheora-1.1.1.tar.gz" || return 1
        mkdir -p "$TC/src" && tar -xzf "$TC/dl/libtheora-1.1.1.tar.gz" -C "$TC/src" || return 1
        bash "$SRC/scripts/bgd3/native/ps4_theora.sh" "$TC/src/libtheora-1.1.1" "$TC/src/theora-ps4" || return 1
    fi
    # PacBrew's SDL2 has no USB keyboard, mouse or controller sensors: BGD3 builds its fork (the original is kept)
    if ! grep -q SceMouse "$OPENORBIS/usr/lib/pkgconfig/sdl2.pc"; then
        mkdir -p "$TC/src"
        [ -d "$TC/src/SDL_PS4" ] || git clone -b bgd3 "$PS4SDL" "$TC/src/SDL_PS4" || return 1
        git -C "$TC/src/SDL_PS4" checkout -q $PS4SDL_COMMIT || return 1
        bash "$SRC/scripts/bgd3/native/ps4_sdl2_input.sh" "$TC/src/SDL_PS4" || return 1
    fi
    if [ ! -f "$BGD_PS4_KIT/glslang/lib/libglslang.a" ]; then
        sh "$SRC/scripts/bgd3/native/ps4_vulkan/setup_kit.sh" || return 1
    fi
    engine ps4
}

p_macos() {
    export OSXCROSS=${OSXCROSS:-$TC/osxcross}
    if [ ! -d "$OSXCROSS/target/bin" ]; then
        [ -f "${OSXCROSS_SDK_TARBALL:-}" ] ||
            { echo "osxcross needs Apple's SDK, which you have to obtain: set OSXCROSS_SDK_TARBALL"; return 1; }
        [ -d "$OSXCROSS" ] || git clone "$OSXCROSS_REPO" "$OSXCROSS" || return 1
        cp -n "$OSXCROSS_SDK_TARBALL" "$OSXCROSS/tarballs/" || return 1
        (cd "$OSXCROSS" && UNATTENDED=1 ./build.sh) || return 1
    fi
    export PATH=$PATH:$OSXCROSS/target/bin
    export SDKROOT=${SDKROOT:-$(ls -d "$OSXCROSS"/target/SDK/MacOSX*.sdk | head -1)}
    if [ ! -d "$SDKROOT/../../macports/pkgs/opt/local/include/SDL2" ]; then
        osxcross-macports install libsdl2 libsdl2_image libsdl2_mixer libogg libvorbis libtheora || return 1
    fi
    sdlgpu macosx && engine macosx
}

p_web() {
    if ! command -v emcc >/dev/null; then
        export EMSDK=${EMSDK:-$TC/emsdk}
        if [ ! -x "$EMSDK/upstream/emscripten/emcc" ]; then
            [ -d "$EMSDK" ] || git clone "$EMSDK_REPO" "$EMSDK" || return 1
            "$EMSDK/emsdk" install $EM_VERSION && "$EMSDK/emsdk" activate $EM_VERSION || return 1
        fi
        export EM_CONFIG=$EMSDK/.emscripten EMSCRIPTEN_PATH=$EMSDK/upstream/emscripten
        export PATH=$PATH:$EMSCRIPTEN_PATH
    fi
    sdlgpu web && engine web
}

target_of() {
    case $1 in
        linux) echo linux-gnu ;;
        windows) echo x86_64-w64-mingw32 ;;
        windows32) echo i686-w64-mingw32 ;;
        android) echo aarch64-linux-android armv7a-linux-androideabi x86_64-linux-android i686-linux-android ;;
        switch) echo aarch64-none-elf ;;
        ps3) echo powerpc64-ps3-elf ;;
        ps4) echo x86_64-ps4-elf-vulkan ;;
        macos) echo x86_64-apple-darwin14 ;;
        web) echo wasm32-emscripten ;;
    esac
}

# the variables of each toolchain, as the platform left them, for env.sh
VARS="ANDROID_HOME ANDROID_NDK DEVKITPRO PS3DEV PSL1GHT OPENORBIS BGD_PS4_KIT OSXCROSS SDKROOT JAVA_HOME EMSDK EM_CONFIG EMSCRIPTEN_PATH"
ENVFILE=$TC/logs/env.$$; : > "$ENVFILE"
TARGETS=(); FAILED=()
exec 3>&1
unset BGDCORE_ROOT SDL_GPU_LIBRARY_SWITCH
for p in "${PLATFORMS[@]}"; do
    log=$TC/logs/$p.log
    echo "== $p (log: $log)"
    ( p_$p || exit 1; for v in $VARS; do [ -n "${!v:-}" ] && printf '%s=%q\n' $v "${!v}" >> "$ENVFILE"; done; true ) > "$log" 2>&1
    if [ $? = 0 ]; then TARGETS+=($(target_of $p)); echo "   done"
    else
        FAILED+=($p); echo "   FAILED; end of the log:"; tail -n 5 "$log" | sed 's/^/   | /'
        [ $p = linux ] && die "the tools run on linux: nothing can be assembled without it"
    fi
done

( set -a; . "$ENVFILE"; set +a; bash "$SRC/scripts/bgd3/sdk/make_sdk.sh" "$SDK" "${TARGETS[@]}" ) || die "could not assemble the SDK"
{ echo "# source this file: . $SDK/env.sh"
  sort -u "$ENVFILE" | sed 's/^/export /'
  echo "export PATH=\"$SDK/bin:\$PATH\""
  grep -q '^JAVA_HOME=' "$ENVFILE" && echo 'export PATH="$JAVA_HOME/bin:$PATH"'
  grep -q '^OSXCROSS=' "$ENVFILE" && echo 'export PATH="$PATH:$OSXCROSS/target/bin"'
  grep -q '^EMSCRIPTEN_PATH=' "$ENVFILE" && echo 'export PATH="$PATH:$EMSCRIPTEN_PATH"'; true; } > "$SDK/env.sh"

echo
echo "SDK ready in $SDK    (to use it:  . $SDK/env.sh)"
[[ " ${TARGETS[*]} " == *ps4* ]] && echo "PS4: a .pkg also needs Sony's sce_module/libc.prx, sce_module/libSceFios2.prx and sce_sys/about/right.sprx in
     \$OPENORBIS/samples/piglet. BGD3 does not include them: obtaining and using them is your responsibility."
[ ${#FAILED[@]} = 0 ] || { echo "Not included, they failed: ${FAILED[*]}"; exit 1; }
