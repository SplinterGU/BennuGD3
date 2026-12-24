#!/bin/bash
# Checks, and optionally installs, what is needed to build BGD3 for each platform.
#   scripts/bgd3/setup.sh [--install] [platform...]
# Platforms: linux windows android switch ps3 ps4 macos appimage   (default: all)
# Without --install nothing is changed. With it: distribution packages (pacman or apt, asks for sudo), submodules,
# the bundled SDL2, SDL_gpu and the Android dependencies. Console and macOS toolchains must be installed by hand.
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
INSTALL=0; PLATFORMS=()
for a in "$@"; do
    case $a in
        --install) INSTALL=1 ;;
        linux|windows|android|switch|ps3|ps4|macos|appimage) PLATFORMS+=("$a") ;;
        *) sed -n '2,6s/^# \{0,1\}//p' "$0"; exit 1 ;;
    esac
done
[ ${#PLATFORMS[@]} -gt 0 ] || PLATFORMS=(linux windows android switch ps3 ps4 macos appimage)

PM=""; command -v pacman >/dev/null && PM=pacman; [ -z "$PM" ] && command -v apt-get >/dev/null && PM=apt
MISSING=0
ok()      { echo "  ok       $1"; }
missing() { echo "  MISSING  $1${2:+  -> $2}"; MISSING=$((MISSING+1)); }
have()    { if command -v "$1" >/dev/null; then ok "$1"; else missing "$1" "${2:-}"; fi; }
exists()  { if [ -e "$1" ]; then ok "$2"; else missing "$2" "${3:-}"; fi; }
run()     { echo "  + $*"; "$@" || { echo "  FAILED: $*" >&2; exit 1; }; }
pkgs() {   # pkgs "<pacman packages>" "<apt packages>"
    [ $INSTALL = 1 ] || return 0
    case $PM in
        pacman) run sudo pacman -S --needed $1 ;;
        apt)    run sudo apt-get install -y $2 ;;
        *)      echo "  unknown package manager: install the packages listed in docs/bgd3/DEVKIT.md" ;;
    esac
}
sdlgpu() {   # sdlgpu <build.sh platform> <vendor build directory> [renderer]
    [ $INSTALL = 1 ] && [ ! -d "$ROOT/vendor/sdl-gpu/build/$2" ] && (cd "$ROOT/vendor" && run ./build-sdl-gpu.sh $1 ${3:-})
    exists "$ROOT/vendor/sdl-gpu/build/$2" "SDL_gpu ($2)" "cd vendor && ./build-sdl-gpu.sh $1 ${3:-}"
}

echo "== base"
pkgs "git cmake make gcc pkgconf zlib sdl2 sdl2_image sdl2_mixer libtheora libogg libvorbis vulkan-headers glslang" \
     "git cmake make gcc g++ pkg-config zlib1g-dev libsdl2-dev libsdl2-image-dev libsdl2-mixer-dev libtheora-dev libogg-dev libvorbis-dev libvulkan-dev glslang-dev glslang-tools libgl-dev libglu1-mesa-dev"
[ $INSTALL = 1 ] && run git -C "$ROOT" submodule update --init --recursive
for t in git cmake make gcc pkg-config; do have $t; done
exists "$ROOT/vendor/sdl-gpu/CMakeLists.txt" "submodule vendor/sdl-gpu" "git submodule update --init --recursive"

for p in "${PLATFORMS[@]}"; do
    echo "== $p"
    case $p in
    linux)
        [ $INSTALL = 1 ] && [ ! -d "$ROOT/vendor/sdl2/linux-gnu" ] && run "$ROOT/vendor/build-sdl2.sh"
        exists "$ROOT/vendor/sdl2/linux-gnu" "bundled SDL2" "./vendor/build-sdl2.sh"
        sdlgpu linux linux-gnu ;;
    windows)
        pkgs "mingw-w64-gcc wine xorg-server-xvfb" "mingw-w64 libz-mingw-w64-dev wine xvfb"
        have x86_64-w64-mingw32-gcc
        for l in SDL2 SDL2_image SDL2_mixer vorbis ogg theora; do
            if ls /usr/x86_64-w64-mingw32/lib/lib$l.* /usr/x86_64-w64-mingw32/lib/lib$l[!a-z_]* >/dev/null 2>&1; then ok "mingw $l"
            else missing "mingw $l" "see docs/bgd3/DEVKIT.md (on Arch: AUR mingw-w64-* packages)"; fi
        done
        sdlgpu windows x86_64-w64-mingw32 ;;
    android)
        pkgs "jdk17-openjdk autoconf automake libtool" "openjdk-17-jdk autoconf automake libtool"
        have javac "JDK 17"
        SDK="${ANDROID_HOME:-$HOME/Android/Sdk}"; NDK="${ANDROID_NDK:-$SDK/ndk/27.0.12077973}"
        SM="$SDK/cmdline-tools/latest/bin/sdkmanager"
        [ $INSTALL = 1 ] && [ -x "$SM" ] && run "$SM" "platforms;android-36" "build-tools;36.0.0" "platform-tools" "ndk;27.0.12077973"
        exists "$SDK/platforms/android-36" "Android platform 36" "install the Android command line tools, set ANDROID_HOME"
        exists "$NDK" "Android NDK 27" "set ANDROID_NDK"
        if [ $INSTALL = 1 ] && [ -d "$NDK" ] && [ ! -d "$ROOT/vendor/android" ]; then
            ANDROID_NDK="$NDK" run "$ROOT/vendor/build-android-deps.sh"
        fi
        exists "$ROOT/vendor/android" "Android dependencies" "./vendor/build-android-deps.sh"
        for t in armv7a-linux-androideabi aarch64-linux-android i686-linux-android x86_64-linux-android; do
            if [ -d "$NDK" ] && [ -d "$ROOT/vendor/android" ]; then ANDROID_NDK="$NDK" sdlgpu $t $t vulkan
            else missing "SDL_gpu ($t)" "needs the NDK and the Android dependencies"; fi
        done ;;
    switch)
        exists "${DEVKITPRO:-/opt/devkitpro}/devkitA64" "devkitA64" "https://devkitpro.org/wiki/Getting_Started, set DEVKITPRO"
        exists "${DEVKITPRO:-/opt/devkitpro}/portlibs/switch/lib/libSDL2.a" "Switch portlibs" "dkp-pacman -S switch-dev switch-portlibs"
        [ -d "${DEVKITPRO:-/opt/devkitpro}/devkitA64" ] && DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}" sdlgpu switch aarch64-none-elf ;;
    ps3)
        exists "${PS3DEV:-/usr/local/ps3dev}/ppu" "ps3dev / PSL1GHT" "https://github.com/ps3dev/ps3toolchain, set PS3DEV and PSL1GHT"
        exists "${PS3DEV:-/usr/local/ps3dev}/portlibs/ppu/lib/libSDL2.a" "PS3 SDL2 portlibs" "https://github.com/ps3dev/ps3toolchain (ps3libraries)"
        for t in git curl autoreconf libtoolize g++; do exists "$(command -v $t)" "$t (builds RSXGL and SDL2)" "install $t"; done ;;
    ps4)
        OO="${OPENORBIS:-/opt/pacbrew/ps4/openorbis}"; [ -d "$OO" ] || OO="$HOME/ps4dev/root/opt/pacbrew/ps4/openorbis"
        exists "$OO" "OpenOrbis toolchain (PacBrew)" "https://github.com/PacBrew, set OPENORBIS"
        [ $INSTALL = 1 ] && run sh "$ROOT/scripts/bgd3/native/ps4_vulkan/setup_kit.sh"
        echo "  note     ps4-kit is prepared by scripts/bgd3/native/ps4_vulkan/setup_kit.sh (downloads over 1 GB)" ;;
    macos)
        exists "${OSXCROSS:-/opt/osxcross}/target/bin" "osxcross (SDK 10.10)" "https://github.com/tpoechtrager/osxcross"
        exists "${OSXCROSS:-/opt/osxcross}/target/macports/pkgs" "macports packages" "osxcross-macports install libsdl2 ..." ;;
    appimage)
        if [ $INSTALL = 1 ] && ! command -v appimagetool >/dev/null; then
            run mkdir -p "$HOME/.local/bin"
            run curl -fL -o "$HOME/.local/bin/appimagetool" https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
            run chmod +x "$HOME/.local/bin/appimagetool"
        fi
        have appimagetool "docs/bgd3/DEVKIT.md, section 2" ;;
    esac
done
echo; if [ $MISSING = 0 ]; then echo "Everything needed is present."; else echo "$MISSING item(s) missing."; fi
exit $((MISSING > 0))
