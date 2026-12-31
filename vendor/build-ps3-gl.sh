#!/bin/sh
# PS3 with OpenGL: builds RSXGL, the PS3 SDL2 with our patches and SDL_gpu. `./build.sh ps3` calls it before building BGD3.
# Needs PS3DEV/PSL1GHT with their portlibs (SDL2_mixer, SDL2_image...), git, curl and autotools.
# Everything downloaded and built goes to vendor/ps3-gl (or $PS3GL_DIR); the result is copied to
# build/powerpc64-ps3-elf/ps3-gl (or $PS3GL_STAGE).
# Each step is skipped if its result is already there. Nothing is installed into $PS3DEV.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
B=$(dirname "$HERE")
W=${PS3GL_DIR:-$HERE/ps3-gl}
# build.sh exports the PS3 compilers: whatever is built here for the PC must not inherit them
unset AS CC CXX CPP AR LD STRIP OBJCOPY CFLAGS CXXFLAGS LDFLAGS
: "${PS3DEV:=/usr/local/ps3dev}"
export PS3DEV PSL1GHT="${PSL1GHT:-$PS3DEV}"
export PATH="$W/bin:$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
J=$(nproc)
# RSXGL and the PS3 SDL2 come from our forks (branch bgd3), with our changes as commits. patches/rsxgl-ps3-bgd3.patch and
# patches/sdl2*psl1ght*.patch keep the same changes over the original commits: keep them in step with the forks.
RSXGL_URL=https://github.com/SplinterGU/RSXGL.git
RSXGL_COMMIT=99b2fec23623c64c5f9219ffe764d9bc3dd14ec9
RSXGL_PYTHON=b8672df11684b8a07a95d067c5474e659115ab3b      # same library, but building it needed Python 2
RSXGL_BASE=835ecd3b39b0fc96bd09a31b5fe1e93c090bf5f3      # gzorin/RSXGL
SDL2_URL=https://github.com/SplinterGU/SDL_PSL1GHT
SDL2_COMMIT=43ea64ba5a343d4df311b1f26525944654eef25d     # over shagkur/SDL_PSL1GHT b81fbad4489918f5ed9c9c052238d7a25da9bab9
mkdir -p "$W/dl" "$W/bin" "$W/log" "$W/install/ppu/lib"

run() { log=$W/log/$1.log; shift; "$@" > "$log" 2>&1 || { echo "FAILED, see $log"; tail -15 "$log" | cut -c1-200; exit 1; }; }
fetch() { [ -f "$W/dl/$1" ] || { curl -fL -o "$W/dl/$1.part" "$2" && mv "$W/dl/$1.part" "$W/dl/$1"; }; }
check() { echo "$2  $W/dl/$1" | sha256sum -c - > /dev/null || { echo "bad checksum: $W/dl/$1"; exit 1; }; }

# RSXGL's build asks for makedepend and does not need it
printf '#!/bin/sh\nexit 0\n' > "$W/bin/makedepend"; chmod +x "$W/bin/makedepend"

# the steps below are skipped when their result exists: an older RSXGL would be kept without notice
rsxgl_current() {
    case $(git -C "$W/rsxgl" rev-parse HEAD 2>/dev/null) in
        $RSXGL_COMMIT) return 0 ;;
        # older clones are good only if their library is already built: it is the same, but they cannot build it here
        $RSXGL_PYTHON) [ -f "$W/install/ppu/lib/libGL.a" ] ;;
        # cloned before the fork existed: the original with the patch applied
        $RSXGL_BASE) [ -f "$W/install/ppu/lib/libGL.a" ] && git -C "$W/rsxgl" apply --reverse --check "$HERE/patches/rsxgl-ps3-bgd3.patch" 2>/dev/null ;;
        *) return 1 ;;
    esac
}
if [ -d "$W/rsxgl" ] && ! rsxgl_current; then
    echo "RSXGL in $W/rsxgl is not the current version ($RSXGL_COMMIT). To build it again, move these aside:"
    echo "  mv $W/rsxgl $W/rsxgl.old; mv $W/rsxgl-build $W/rsxgl-build.old"
    echo "  mv $W/install/ppu/lib/libGL.a $W/install/ppu/lib/libGL.a.old"
    echo "and run this script (or ./build.sh ps3) again."
    exit 1
fi

# 1. RSXGL (OpenGL 3.1 over the RSX)
if [ ! -f "$W/install/ppu/lib/libGL.a" ]; then
    echo "== RSXGL"
    if [ ! -d "$W/rsxgl" ]; then
        run rsxgl-clone git clone $RSXGL_URL "$W/rsxgl"
        run rsxgl-checkout git -C "$W/rsxgl" checkout -q $RSXGL_COMMIT
    fi
    mkdir -p "$W/rsxgl-build"
    cd "$W/rsxgl"
    [ -f configure ] || run rsxgl-autogen env NOCONFIGURE=1 ./autogen.sh
    cd "$W/rsxgl-build"
    [ -f Makefile ] || run rsxgl-configure ../rsxgl/configure CC="gcc -std=gnu17" \
        CXX="g++ -std=gnu++14" --prefix="$W/install" --with-ppu-prefix="$W/install/ppu"
    run rsxgl-make make
    run rsxgl-install make install
    # libGL and libEGL again with the old C++ ABI, the one of the PS3 toolchain libraries
    cxx=$(sed -n 's/^CXX = //p' src/library/Makefile)
    touch "$W"/rsxgl/src/library/*.c "$W"/rsxgl/src/library/*.cc
    cc=$(sed -n 's/^CC = //p' src/library/Makefile)
    run rsxgl-abi-clean make -C src/library clean
    run rsxgl-abi make -C src/library CC="$cc" CXX="$cxx -D_GLIBCXX_USE_CXX11_ABI=0"
    cp src/library/libGL.a src/library/libEGL.a "$W/install/ppu/lib/"
fi

# 2. SDL2 for PS3
if [ ! -f "$W/sdl2/lib/libSDL2.a" ]; then
    echo "== SDL2"
    if [ ! -d "$W/sdl2-src" ]; then
        fetch sdl2_psl1ght-$SDL2_COMMIT.tar.gz $SDL2_URL/archive/$SDL2_COMMIT.tar.gz
        mkdir -p "$W/sdl2-src"
        tar -xzf "$W/dl/sdl2_psl1ght-$SDL2_COMMIT.tar.gz" --strip-components=1 -C "$W/sdl2-src"
    fi
    cd "$W/sdl2-src"
    run sdl2-autogen ./autogen.sh
    run sdl2-configure ./configure --prefix="$W/sdl2" --host=powerpc64-ps3-elf --enable-atomic=yes \
        --enable-video-psl1ght=yes --enable-joystick=yes --enable-audio=yes
    run sdl2-clean make clean
    run sdl2-make make -j"$J" CC=powerpc64-ps3-elf-gcc
    run sdl2-install make install
fi

# 3. SDL_gpu (only the OpenGL 3 renderer) and the lwmutex fix
echo "== SDL_gpu"
G=$HERE/sdl-gpu
O=$W/sdlgpu
mkdir -p "$O"
CF="-mcpu=cell -mhard-float -std=gnu99 -O2 -I$G/include -I$G/src -I$G/src/externals/stb_image -I$G/src/externals/stb_image_write"
CF="$CF -I$W/install/ppu/include -I$W/sdl2/include/SDL2 -I$PS3DEV/portlibs/ppu/include -I$PS3DEV/ppu/include"
for r in OPENGL_1_BASE OPENGL_1 OPENGL_2 OPENGL_4 GLES GLES_1 GLES_2 GLES_3 VULKAN; do CF="$CF -DSDL_GPU_DISABLE_$r"; done
for f in SDL_gpu SDL_gpu_matrix SDL_gpu_renderer SDL_gpu_shapes renderer_OpenGL_3 \
         externals/stb_image/stb_image externals/stb_image_write/stb_image_write; do
    run sdlgpu-$(basename $f) ppu-gcc $CF -c "$G/src/$f.c" -o "$O/$(basename $f).o"
done
run sdlgpu-ar ppu-ar rcs "$W/install/ppu/lib/libSDL2_gpu.a" "$O"/*.o
run lockfix ppu-gcc -mcpu=cell -mhard-float -O2 -I"$PS3DEV/ppu/include" -c "$HERE/ps3/lockfix.c" -o "$O.lockfix.o"
run lockfix-ar ppu-ar rcs "$W/install/ppu/lib/liblockfix.a" "$O.lockfix.o"

# 4. What BGD3 and the native projects (bgdc -t ps3) link against, next to the PS3 build of BGD3
echo "== staging"
S=${PS3GL_STAGE:-$B/build/powerpc64-ps3-elf/ps3-gl}
mkdir -p "$S/lib" "$S/include/SDL2"
cp "$W/sdl2/lib/libSDL2.a" "$W/install/ppu/lib/libSDL2_gpu.a" "$W/install/ppu/lib/libGL.a" "$W/install/ppu/lib/libEGL.a" \
   "$W/install/ppu/lib/liblockfix.a" "$S/lib/"
cp "$W"/sdl2/include/SDL2/*.h "$G"/include/SDL_gpu*.h "$S/include/SDL2/"
cp -R "$W/install/ppu/include/." "$S/include/"
echo "done: $S"
