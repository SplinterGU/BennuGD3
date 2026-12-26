#!/bin/bash
# SDL2 de PS4 con teclado y raton USB y sensores del mando (el de PacBrew no los tiene). Aplica vendor/patches/ps4_sdl2_input.patch sobre PacBrew/SDL
# (rama ps4, commit bf797a5), lo compila y sustituye libSDL2.a del toolchain (guarda la original como .orig).
# Uso: OPENORBIS=<toolchain> ps4_sdl2_input.sh <clon limpio de PacBrew/SDL rama ps4>
set -e
here=$(cd "$(dirname "$0")" && pwd); src=$(cd "$1" && pwd)
: "${OPENORBIS:=/opt/pacbrew/ps4/openorbis}"
export OPENORBIS
# the patch also lists two empty files that PacBrew/SDL does not have: left out
SKIP="--exclude=src/sensor/ps4/*"
git -C "$src" apply "$SKIP" --reverse --check "$here/../../../vendor/patches/ps4_sdl2_input.patch" 2>/dev/null || git -C "$src" apply "$SKIP" "$here/../../../vendor/patches/ps4_sdl2_input.patch"
cmake -S "$src" -B "$src/build-ps4" -DCMAKE_TOOLCHAIN_FILE="$OPENORBIS/cmake/ps4.cmake" -DCMAKE_BUILD_TYPE=Release \
      -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build "$src/build-ps4" -j8 --target SDL2-static
L=$OPENORBIS/usr/lib
[ -e "$L/libSDL2.a.orig" ] || cp -p "$L/libSDL2.a" "$L/libSDL2.a.orig"
cp "$src/build-ps4/libSDL2.a" "$L/libSDL2.a"
[ -e "$L/pkgconfig/sdl2.pc.orig" ] || cp -p "$L/pkgconfig/sdl2.pc" "$L/pkgconfig/sdl2.pc.orig"
grep -q SceMouse "$L/pkgconfig/sdl2.pc" || sed -i 's/-lScePad /-lScePad -lSceKeyboard -lSceMouse /' "$L/pkgconfig/sdl2.pc"
echo "SDL2 con teclado y raton instalado en $L"
