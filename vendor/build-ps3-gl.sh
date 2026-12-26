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
# build.sh exports the PS3 compilers: the tools built here for the PC (Python, libxml2) must not inherit them
unset AS CC CXX CPP AR LD STRIP OBJCOPY CFLAGS CXXFLAGS LDFLAGS
: "${PS3DEV:=/usr/local/ps3dev}"
export PS3DEV PSL1GHT="${PSL1GHT:-$PS3DEV}"
export PATH="$W/bin:$W/py2/bin:$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
J=$(nproc)
RSXGL_COMMIT=835ecd3
SDL2_COMMIT=b81fbad4489918f5ed9c9c052238d7a25da9bab9
mkdir -p "$W/dl" "$W/bin" "$W/log" "$W/install/ppu/lib"

run() { log=$W/log/$1.log; shift; "$@" > "$log" 2>&1 || { echo "FAILED, see $log"; tail -15 "$log" | cut -c1-200; exit 1; }; }
fetch() { [ -f "$W/dl/$1" ] || { curl -fL -o "$W/dl/$1.part" "$2" && mv "$W/dl/$1.part" "$W/dl/$1"; }; }
check() { echo "$2  $W/dl/$1" | sha256sum -c - > /dev/null || { echo "bad checksum: $W/dl/$1"; exit 1; }; }

# RSXGL's build asks for makedepend and does not need it
printf '#!/bin/sh\nexit 0\n' > "$W/bin/makedepend"; chmod +x "$W/bin/makedepend"

# 1. Python 2.7 and the libxml2 bindings: the code generators of RSXGL's Mesa are Python 2
if [ ! -f "$W/py2/lib/python2.7/site-packages/libxml2.py" ]; then
    echo "== python 2 and libxml2"
    fetch Python-2.7.18.tgz https://www.python.org/ftp/python/2.7.18/Python-2.7.18.tgz
    check Python-2.7.18.tgz da3080e3b488f648a3d7a4560ddee895284c3380b11d6de75edb986526b9a814
    fetch libxml2-2.9.14.tar.xz https://download.gnome.org/sources/libxml2/2.9/libxml2-2.9.14.tar.xz
    check libxml2-2.9.14.tar.xz 60d74a257d1ccec0475e749cba2f21559e48139efba6ff28224357c7c798dfee
    mkdir -p "$W/build-py"
    tar -xf "$W/dl/Python-2.7.18.tgz" -C "$W/build-py"
    tar -xf "$W/dl/libxml2-2.9.14.tar.xz" -C "$W/build-py"
    cd "$W/build-py/Python-2.7.18"
    run python-configure ./configure --prefix="$W/py2" CC="gcc -std=gnu17" CFLAGS="-fPIC"
    run python-make make -j"$J"
    run python-install make install
    cd "$W/build-py/libxml2-2.9.14"
    run xml-configure ./configure --prefix="$W/py2" --with-python="$W/py2/bin/python2" CC="gcc -std=gnu17" \
        CFLAGS="-O2 -Wno-incompatible-pointer-types"
    run xml-make make -j"$J"
    run xml-install make install
fi

# the steps below are skipped when their result exists: a RSXGL built with an older patch would be kept without notice
if [ -d "$W/rsxgl" ] && ! git -C "$W/rsxgl" apply --reverse --check "$HERE/patches/rsxgl-ps3-bgd3.patch" 2>/dev/null; then
    echo "RSXGL in $W/rsxgl does not have the current patches/rsxgl-ps3-bgd3.patch. To build it again, move these aside:"
    echo "  mv $W/rsxgl $W/rsxgl.old; mv $W/rsxgl-build $W/rsxgl-build.old"
    echo "  mv $W/install/ppu/lib/libGL.a $W/install/ppu/lib/libGL.a.old"
    echo "and run this script (or ./build.sh ps3) again."
    exit 1
fi

# 2. RSXGL (OpenGL 3.1 over the RSX)
if [ ! -f "$W/install/ppu/lib/libGL.a" ]; then
    echo "== RSXGL"
    if [ ! -d "$W/rsxgl" ]; then
        run rsxgl-clone git clone https://github.com/gzorin/rsxgl.git "$W/rsxgl"
        run rsxgl-checkout git -C "$W/rsxgl" checkout -q $RSXGL_COMMIT
        run rsxgl-patch git -C "$W/rsxgl" apply "$HERE/patches/rsxgl-ps3-bgd3.patch"
    fi
    mkdir -p "$W/rsxgl-build"
    cd "$W/rsxgl"
    [ -f configure ] || run rsxgl-autogen env NOCONFIGURE=1 ./autogen.sh
    cd "$W/rsxgl-build"
    [ -f Makefile ] || run rsxgl-configure ../rsxgl/configure PYTHON="$W/py2/bin/python2" CC="gcc -std=gnu17" \
        CXX="g++ -std=gnu++14" --prefix="$W/install" --with-ppu-prefix="$W/install/ppu"
    run rsxgl-make make
    run rsxgl-install make install
    # libGL and libEGL again with the old C++ ABI, the one of the PS3 toolchain libraries
    cxx=$(sed -n 's/^CXX = //p' src/library/Makefile)
    touch "$W"/rsxgl/src/library/*.c "$W"/rsxgl/src/library/*.cc
    run rsxgl-abi make -C src/library CXX="$cxx -D_GLIBCXX_USE_CXX11_ABI=0"
    cp src/library/libGL.a src/library/libEGL.a "$W/install/ppu/lib/"
fi

# 3. SDL2 for PS3 with our patches
if [ ! -f "$W/sdl2/lib/libSDL2.a" ]; then
    echo "== SDL2"
    if [ ! -d "$W/sdl2-src" ]; then
        fetch sdl2_psl1ght.tar.gz https://github.com/shagkur/SDL_PSL1GHT/archive/$SDL2_COMMIT.tar.gz
        mkdir -p "$W/sdl2-src"
        tar -xzf "$W/dl/sdl2_psl1ght.tar.gz" --strip-components=1 -C "$W/sdl2-src"
        for p in sdl2_psl1ght-cmdbuf-wrap sdl2-psl1ght-teclado-pantalla-completa sdl2-psl1ght-opengl-hint \
                 sdl2-psl1ght-joystick-events sdl2-psl1ght-joystick-sensors; do
            case $p in sdl2_psl1ght-cmdbuf-wrap) n=0 ;; *) n=1 ;; esac
            run sdl2-patch-$p patch -d "$W/sdl2-src" -p$n -i "$HERE/patches/$p.patch"
        done
    fi
    cd "$W/sdl2-src"
    run sdl2-autogen ./autogen.sh
    run sdl2-configure ./configure --prefix="$W/sdl2" --host=powerpc64-ps3-elf --enable-atomic=yes \
        --enable-video-psl1ght=yes --enable-joystick=yes --enable-audio=yes
    run sdl2-make make -j"$J"
    run sdl2-install make install
fi

# 4. SDL_gpu (only the OpenGL 3 renderer) and the lwmutex fix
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

# 5. What BGD3 and the native projects (bgdc -t ps3) link against, next to the PS3 build of BGD3
echo "== staging"
S=${PS3GL_STAGE:-$B/build/powerpc64-ps3-elf/ps3-gl}
mkdir -p "$S/lib" "$S/include/SDL2"
cp "$W/sdl2/lib/libSDL2.a" "$W/install/ppu/lib/libSDL2_gpu.a" "$W/install/ppu/lib/libGL.a" "$W/install/ppu/lib/libEGL.a" \
   "$W/install/ppu/lib/liblockfix.a" "$S/lib/"
cp "$W"/sdl2/include/SDL2/*.h "$G"/include/SDL_gpu*.h "$S/include/SDL2/"
cp -R "$W/install/ppu/include/." "$S/include/"
echo "done: $S"
