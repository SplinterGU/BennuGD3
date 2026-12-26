#!/bin/bash

show_help() {
    echo "usage:"
    echo "    $0 [windows|windows32|linux|linux32|switch|macosx|ps3|ps4|web] [debug] [clean] [packages] [use_sdl2|use_sdl2_gpu] [verbose] [static] [one-job]"
    echo "    macosx builds natively on macOS. Set OSXCROSS to use the cross-toolchain (OSXCROSS_ARCH=x86_64|arm64)."
    exit 1
}

# Cross tools and MacPorts libraries of the osxcross target for a triplet: sets cross_bin, macports and mac_arch.
macos_cross_paths() {
    local sdk
    case $1 in
        arm64-*) mac_arch=arm64; sdk=12.3 ;;
        *) mac_arch=x86_64; sdk=10.10 ;;
    esac
    local sdkroot=${SDKROOT:-${OSXCROSS:-/opt/osxcross}/target/SDK/MacOSX$sdk.sdk}
    cross_bin="$sdkroot/../../bin"
    macports="$sdkroot/../../macports/pkgs"
}

fix_install_name() {
    directory=$1
    find "$directory" -type f -print0 | while IFS= read -r -d '' file; do
        if [[ $(file "$file") == *"Mach-O"* ]]; then
            paths=$("$cross_bin/$triplet-otool" -l "$file" | grep -E '(/opt/local/lib|@rpath)' | awk '{print $2}')
            while IFS= read -r path; do
                if [[ "$path" == *"@rpath/SDL2_gpu.framework/Versions/A/SDL2_gpu"* ]]; then
                    "$cross_bin/$triplet-install_name_tool" -change "$path" "@executable_path/../Frameworks/SDL2_gpu" "$file"
                elif [[ "$path" == *"/opt/local/lib"* ]]; then
                    "$cross_bin/$triplet-install_name_tool" -change "$path" "@executable_path/../Libraries$(echo "$path" | sed 's,/opt/local/lib,,')" "$file"
                elif [[ "$path" == *@rpath* ]]; then
                    "$cross_bin/$triplet-install_name_tool" -change "$path" "@executable_path/$(basename "$path")" "$file"
                fi
            done <<< "$paths"
        fi
    done
}

# Function to copy dependencies recursively
copy_dependencies() {
    # Get the dependencies of the target file using otool -L
    for dylib in $("$cross_bin/$triplet-otool" -L $* | grep -v : | sort -u | awk '{print $1}')
    do
        # Only process if the dependency starts with /opt/local/lib/
        if [[ "$dylib" == /opt/local/lib/* ]]; then
            # Search for the file in the macports pkg directory
            found_dylib=$(find "$macports/" -name $(basename "$dylib") 2>/dev/null | head -n 1)

            # If the file is found, copy it and process its dependencies recursively
            if [ -n "$found_dylib" ]; then
                target_lib_path="packages/$app.app/Contents/Libraries/$(basename "$found_dylib")"

                if [ ! -f "$target_lib_path" ]; then
                    echo "Copying $found_dylib to $target_lib_path"
                    cp -f "$found_dylib" "$target_lib_path"

                    # Recursively check and copy dependencies for the copied dylib
                    copy_dependencies "$target_lib_path"
                fi
            else
                echo "Warning: Could not find $dylib in $macports/"
            fi
        fi
    done
}

# Signs every Mach-O in a directory, ad hoc (mac_sign: codesign on macOS, rcodesign elsewhere).
sign_mach_o() {
    find "$1" -type f -print0 | while IFS= read -r -d '' file; do
        if [[ $(file "$file") == *"Mach-O"* ]]; then
            OSXCROSS_ARCH=$mac_arch mac_sign "$file" || return 1
        fi
    done
}

build_app() {
    app=$1
    triplet=$2
    macos_cross_paths "$triplet"
    . bgdapps/bgdc/templates/macos-deps.sh.in
    mkdir -p packages/$app.app/Contents/Frameworks
    mkdir -p packages/$app.app/Contents/Libraries
    mkdir -p packages/$app.app/Contents/MacOS

    cp -f dependencies/$triplet/SDL2_gpu.framework/Versions/Current/SDL2_gpu packages/$app.app/Contents/Frameworks
    cp -f build/$triplet/bin/*.dylib build/$triplet/bin/$app packages/$app.app/Contents/MacOS

    # Recursively copy dependencies for the main ELF executable
    copy_dependencies "build/$triplet/bin/$app" "build/$triplet/bin/*.dylib"

    echo "<?xml version=\"1.0\" encoding=\"UTF-8\"?>
<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">
<plist version=\"1.0\">
<dict>
    <key>CFBundleDevelopmentRegion</key>
    <string>en</string>
    <key>CFBundleExecutable</key>
    <string>$app</string>
    <key>CFBundleIdentifier</key>
    <string>com.bgd2.$app</string>
    <key>CFBundleInfoDictionaryVersion</key>
    <string>6.0</string>
    <key>CFBundleName</key>
    <string>$app</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>CFBundleShortVersionString</key>
    <string>1.0</string>
    <key>CFBundleSignature</key>
    <string>????</string>
    <key>CFBundleVersion</key>
    <string>1</string>
</dict>
</plist>
" > packages/$app.app/Contents/Info.plist

    cd packages

    fix_install_name "$app.app/Contents/Frameworks"
    fix_install_name "$app.app/Contents/Libraries"
    fix_install_name "$app.app/Contents/MacOS"

    # install_name_tool invalidated the signatures: sign the nested Mach-O files, then the bundle
    sign_mach_o "$app.app/Contents" || exit 1
    OSXCROSS_ARCH=$mac_arch mac_sign "$app.app" || exit 1

    tar -zcvf $triplet-$app-$(date +"%Y-%m-%d").app.tgz $app.app/*

    rm -Rf $app.app

    cd -
}

# Function to search for the library in the given paths
search_lib() {
    local -n result=$1
    local paths=("${!2}")

    # Initialize the result
    result=""

    # Iterate through the list of paths and search for the library
    for path in "${paths[@]}"; do
        # Search for the corresponding library in the path
        result=$(find "${path}" -name "$4" 2>/dev/null)

        # If the library is found, assign the result and exit the loop
        if [[ -n "${result}" ]]; then
            break
        fi
    done
}


build_target() {
    local BUILD_TYPE=Release
    local STATIC_ENABLED=0
    local LIBRARY_BUILD_TYPE=SHARED
    local USE_SDL2=
    local USE_SDL2_GPU=1
    local EXTRA_CFLAGS=
    local MISC_FLAGS=
    local ONE_JOB=0
    local MAKE_TARGET=
    local MACOS_CMAKE_ARGS=()
    local REQUESTED_SDL2=

    args=$@

    for i in $args
    do
        case $i in
            use_sdl2)
                REQUESTED_SDL2=1
                USE_SDL2=1
                USE_SDL2_GPU=0
                ;;

            use_sdl2_gpu)
                USE_SDL2=0
                USE_SDL2_GPU=1
                ;;

            windows|win)
                TARGET=x86_64-w64-mingw32
                COMPILER="-MINGW"
                SDL2GPUDIR="../../vendor/sdl-gpu/build/$ENV{TARGET}"
                if [ "$MSYSTEM" = "" ]; then
                    # linux
                    CMAKE_EXTRA="-DCMAKE_TOOLCHAIN_FILE=cmake/Toolchains/Toolchain-cross-mingw32-linux.cmake -DSDL2_INCLUDE_DIR=/usr/${TARGET}/include/SDL2"
                fi
                ;;

            switch)
                TARGET=aarch64-none-elf
                COMPILER=""
                SDL2GPUDIR="../../vendor/sdl-gpu/build/$ENV{TARGET}"
                STATIC_ENABLED=1 # force STATIC
                if [ "$MSYSTEM" = "" ]; then
                    # linux
                    CMAKE_EXTRA="-DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/Switch.cmake -DBUILD_TARGET=interpreter"
                fi
                INCLUDE_DIRECTORIES="$DEVKITPRO/portlibs/switch/include;$DEVKITPRO/libnx/include;$DEVKITPRO/devkitA64/include"
                export INCLUDE_DIRECTORIES
                ;;

            web)
                # WebAssembly (Emscripten): static interpreter, OpenGL ES 2 on WebGL. SDL_gpu: vendor/build-sdl-gpu.sh web
                TARGET=wasm32-emscripten
                STATIC_ENABLED=1
                COMPILER=""
                command -v emcc >/dev/null || { echo "emcc not found: install Emscripten" >&2; exit 1; }
                local EMS="$(em-config CACHE)/sysroot"
                local EML="$EMS/lib/wasm32-emscripten"
                local EMPORTS="--use-port=sdl2 --use-port=sdl2_image:formats=png,jpg --use-port=sdl2_mixer:formats=ogg,mp3,mid --use-port=zlib --use-port=libjpeg --use-port=libpng"
                # builds the port libraries (Emscripten downloads them the first time)
                mkdir -p build/$TARGET && echo 'int main(void){return 0;}' | emcc -x c - $EMPORTS -o build/$TARGET/ports.js || exit 1
                local EMGPU="$PWD/vendor/sdl-gpu/build/$TARGET/SDL_gpu/lib/libSDL2_gpu.a"
                [ -f "$EMGPU" ] || { echo "SDL_gpu is missing: cd vendor && ./build-sdl-gpu.sh web" >&2; exit 1; }
                CMAKE_EXTRA="-DCMAKE_TOOLCHAIN_FILE=$(em-config EMSCRIPTEN_ROOT)/cmake/Modules/Platform/Emscripten.cmake -DBUILD_TARGET=interpreter
                    -DSDL2_INCLUDE_DIR=$EMS/include/SDL2 -DSDL2_LIBRARY=$EML/libSDL2.a
                    -DSDL2_IMAGE_INCLUDE_DIR=$EMS/include/SDL2 -DSDL2_IMAGE_LIBRARY=$EML/libSDL2_image-jpg-png.a
                    -DSDL2_MIXER_INCLUDE_DIR=$EMS/include/SDL2 -DSDLMIXER_LIBRARY=$EML/libSDL2_mixer-mid-mp3-ogg.a
                    -DZLIB_INCLUDE_DIR=$EMS/include -DZLIB_LIBRARY=$EML/libz.a
                    -DSDL_GPU_INCLUDE_DIR=$PWD/vendor/sdl-gpu/include -DSDL_GPU_LIBRARY=$EMGPU
                    -DBGC_SDL_GPU_INCLUDE_DIR=$PWD/vendor/sdl-gpu/include -DBGC_SDL_GPU_LIBRARY=$EMGPU"
                MACOS_CMAKE_ARGS+=("-DCMAKE_C_FLAGS=$EMPORTS" "-DCMAKE_EXE_LINKER_FLAGS=$EMPORTS -sALLOW_MEMORY_GROWTH=1 -sEXIT_RUNTIME=1 -sFORCE_FILESYSTEM=1 -sEXPORTED_RUNTIME_METHODS=FS")
                ;;

            linux)
                TARGET=linux-gnu
                ;;

            ps3)
                TARGET=powerpc64-ps3-elf
                STATIC_ENABLED=1
                COMPILER="-mcpu=cell"
                CMAKE_EXTRA="-DPS3_PPU=1 -DSDL2_INCLUDE_DIR=${PS3DEV}/portlibs/ppu/include/SDL2 -DSDL2_LIBRARY=${PS3DEV}/portlibs/ppu/lib/libSDL2.a -DSDL2_IMAGE_INCLUDE_DIR=${PS3DEV}/portlibs/ppu/include/SDL2 -DSDL2_IMAGE_LIBRARY=${PS3DEV}/portlibs/ppu/lib/libSDL2_image.a -DSDL2_MIXER_INCLUDE_DIR=${PS3DEV}/portlibs/ppu/include/SDL2 -DSDLMIXER_LIBRARY=${PS3DEV}/portlibs/ppu/lib/libSDL2_mixer.a -DZLIB_LIBRARY=-lz -DZLIB_INCLUDE_DIR=${PS3DEV}/portlibs/ppu/include -DCMAKE_INCLUDE_PATH=${PS3DEV}/portlibs/ppu/include
                    -DBUILD_TARGET=interpreter"
                export AS=ppu-as
                export CC=ppu-gcc
                export CXX=ppu-g++
                export AR=ppu-ar
                export LD=ppu-gcc
                export STRIP=ppu-strip
                export OBJCOPY=ppu-objcopy
                export PATH=$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH
                export PORTLIBS=$PS3DEV/portlibs/ppu
                CFLAGS_INIT=""
                CXXFLAGS_INIT="-D_GLIBCX11_USE_C99_STDIO"
                CMAKE_INCLUDE_DIRECTORIES=$PS3DEV/ppu/include:$PS3DEV/ppu/include/simdmath
                CMAKE_LIBRARY_DIRECTORIES=$PS3DEV/ppu/lib
                CMAKE_PREFIX_PATH=$PS3DEV/ppu
                ;;

            ps4)
                # PS4 va con Vulkan (build/x86_64-ps4-elf-vulkan, lo que usa `bgdc -t ps4`). PS4_RENDERER=software: el antiguo.
                if [ "$PS4_RENDERER" != software ]; then
                    sh scripts/bgd3/native/ps4_vulkan/build.sh || exit 1
                    return
                fi
                # OpenOrbis (PacBrew). SIN PROBAR: falta compilar con el toolchain.
                MAKE_TARGET=bgdcore          # solo el core: el interprete aun no compila para PS4
                TARGET=x86_64-pc-freebsd-elf   # el toolchain de OpenOrbis impone este nombre
                COMPILER=""
                STATIC_ENABLED=1
                USE_SDL2=1
                USE_SDL2_GPU=0
                export OPENORBIS=${OPENORBIS:-/opt/pacbrew/ps4/openorbis}
                export OO_PS4_TOOLCHAIN=$OPENORBIS
                # video: libtheoradec no viene en PacBrew, la instala scripts/bgd3/native/ps4_theora.sh
                MISC_FLAGS+=" -DBGDCORE_VIDEO=ON"
                CMAKE_EXTRA="-DCMAKE_TOOLCHAIN_FILE=${PS4_CMAKE_TOOLCHAIN:-$OPENORBIS/cmake/ps4.cmake} -DBUILD_TARGET=interpreter"
                # openorbis-pkg-config borra PKG_CONFIG_SYSROOT_DIR: con el toolchain fuera de /opt/pacbrew se usa el del sistema
                [[ "$OPENORBIS" == /opt/pacbrew/* ]] || CMAKE_EXTRA+=" -DPKG_CONFIG_EXECUTABLE=$(command -v pkg-config)"
                ;;

            windows32|win32)
                TARGET=i686-w64-mingw32
                COMPILER="-MINGW"
                if [ "$MSYSTEM" = "" ]; then
                    # linux
                    CMAKE_EXTRA="-DBUILD_WIN32=ON -DCMAKE_TOOLCHAIN_FILE=cmake/Toolchains/Toolchain-cross-mingw32-linux.cmake -DSDL2_INCLUDE_DIR=/usr/${TARGET}/include/SDL2 -DSDL2_LIBRARY=/usr/${TARGET}/bin/SDL2.dll -DSDL2_IMAGE_LIBRARY=/usr/${TARGET}/bin/SDL2_image.dll -DSDLMIXER_LIBRARY=/usr/${TARGET}/bin/SDL2_mixer.dll -DSDL2_IMAGE_INCLUDE_DIR=/usr/${TARGET}/include/"
                fi
                ;;

            linux32)
                TARGET=i386-linux-gnu

                if [ "$MSYSTEM" = "" ]; then
                    paths=(
                        "/usr/lib/${TARGET}"
                        "/usr/lib32"
                        # Add more paths if necessary
                    )

                    # Call the function to search for each library
                    search_lib SDL2_LIBRARY paths[@] x86_64 "libSDL2.so"
                    search_lib SDL2_IMAGE_LIBRARY paths[@] x86_64 "libSDL2_image.so"
                    search_lib SDLMIXER_LIBRARY paths[@] x86_64 "libSDL2_mixer.so"

                    # linux
                    CMAKE_EXTRA="-DCMAKE_TOOLCHAIN_FILE=cmake/Toolchains/linux_i686.toolchain.cmake -DSDL2_INCLUDE_DIR=/usr/include/SDL2 -DSDL2_LIBRARY=${SDL2_LIBRARY} -DSDL2_IMAGE_LIBRARY=${SDL2_IMAGE_LIBRARY} -DSDLMIXER_LIBRARY=${SDLMIXER_LIBRARY}"
                fi
                ;;

            macosx)
                TARGET=macosx
                ;;

            android)
                filtered_args=()
                for arg in "$@"; do
                    [[ "$arg" != "android" ]] && filtered_args+=("$arg")
                done

                build_target armv7a-linux-androideabi "${filtered_args[@]}"
                build_target aarch64-linux-android "${filtered_args[@]}"
                build_target i686-linux-android "${filtered_args[@]}"
                build_target x86_64-linux-android "${filtered_args[@]}"

                exit 0
                ;;

            armv7a-linux-androideabi)
                TARGET=armv7a-linux-androideabi
                ABI=armeabi-v7a
                API=21
                PREFIX_JNI=$PWD/vendor/android/$TARGET/$ABI
                CMAKE_EXTRA="-DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
                    -DANDROID_ABI=$ABI \
                    -DANDROID_PLATFORM=android-$API \
                    -DCMAKE_SHARED_LINKER_FLAGS=-Wl,-z,max-page-size=16384 \
                    -DPREFIX_JNI=$PREFIX_JNI \
                    -DSDL2_INCLUDE_DIR=$PREFIX_JNI/include/SDL2 \
                    -DSDL2_IMAGE_INCLUDE_DIR=$PREFIX_JNI/include \
                    -DSDL2_LIBRARY=$PREFIX_JNI/lib/libSDL2.so \
                    -DSDL2_IMAGE_LIBRARY=$PREFIX_JNI/lib/libSDL2_image.so \
                    -DSDL2_MIXER_INCLUDE_DIR=$PREFIX_JNI/include/SDL2 \
                    -DSDLMIXER_LIBRARY=$PREFIX_JNI/lib/libSDL2_mixer.so \
                    -DBUILD_TARGET=interpreter"
                ;;

            aarch64-linux-android)
                TARGET=aarch64-linux-android
                ABI=arm64-v8a
                API=21
                PREFIX_JNI=$PWD/vendor/android/$TARGET/$ABI
                CMAKE_EXTRA="-DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
                    -DANDROID_ABI=$ABI \
                    -DANDROID_PLATFORM=android-$API \
                    -DCMAKE_SHARED_LINKER_FLAGS=-Wl,-z,max-page-size=16384 \
                    -DPREFIX_JNI=$PREFIX_JNI \
                    -DSDL2_INCLUDE_DIR=$PREFIX_JNI/include/SDL2 \
                    -DSDL2_IMAGE_INCLUDE_DIR=$PREFIX_JNI/include \
                    -DSDL2_LIBRARY=$PREFIX_JNI/lib/libSDL2.so \
                    -DSDL2_IMAGE_LIBRARY=$PREFIX_JNI/lib/libSDL2_image.so \
                    -DSDL2_MIXER_INCLUDE_DIR=$PREFIX_JNI/include/SDL2 \
                    -DSDLMIXER_LIBRARY=$PREFIX_JNI/lib/libSDL2_mixer.so \
                    -DBUILD_TARGET=interpreter"
                ;;

            i686-linux-android)
                TARGET=i686-linux-android
                ABI=x86
                API=21
                PREFIX_JNI=$PWD/vendor/android/$TARGET/$ABI
                CMAKE_EXTRA="-DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
                    -DANDROID_ABI=$ABI \
                    -DANDROID_PLATFORM=android-$API \
                    -DCMAKE_SHARED_LINKER_FLAGS=-Wl,-z,max-page-size=16384 \
                    -DPREFIX_JNI=$PREFIX_JNI \
                    -DSDL2_INCLUDE_DIR=$PREFIX_JNI/include/SDL2 \
                    -DSDL2_IMAGE_INCLUDE_DIR=$PREFIX_JNI/include \
                    -DSDL2_LIBRARY=$PREFIX_JNI/lib/libSDL2.so \
                    -DSDL2_IMAGE_LIBRARY=$PREFIX_JNI/lib/libSDL2_image.so \
                    -DSDL2_MIXER_INCLUDE_DIR=$PREFIX_JNI/include/SDL2 \
                    -DSDLMIXER_LIBRARY=$PREFIX_JNI/lib/libSDL2_mixer.so \
                    -DBUILD_TARGET=interpreter"
                ;;

            x86_64-linux-android)
                TARGET=x86_64-linux-android
                ABI=x86_64
                API=21
                PREFIX_JNI=$PWD/vendor/android/$TARGET/$ABI
                CMAKE_EXTRA="-DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
                    -DANDROID_ABI=$ABI \
                    -DANDROID_PLATFORM=android-$API \
                    -DCMAKE_SHARED_LINKER_FLAGS=-Wl,-z,max-page-size=16384 \
                    -DPREFIX_JNI=$PREFIX_JNI \
                    -DSDL2_INCLUDE_DIR=$PREFIX_JNI/include/SDL2 \
                    -DSDL2_IMAGE_INCLUDE_DIR=$PREFIX_JNI/include \
                    -DSDL2_LIBRARY=$PREFIX_JNI/lib/libSDL2.so \
                    -DSDL2_IMAGE_LIBRARY=$PREFIX_JNI/lib/libSDL2_image.so \
                    -DSDL2_MIXER_INCLUDE_DIR=$PREFIX_JNI/include/SDL2 \
                    -DSDLMIXER_LIBRARY=$PREFIX_JNI/lib/libSDL2_mixer.so \
                    -DBUILD_TARGET=interpreter"
                ;;

            static)
                STATIC_ENABLED=1
                ;;

            debug)
                BUILD_TYPE=RelWithDebInfo
                ;;

            clean)
                CLEAN=1
                ;;

            verbose)
                VERBOSE="-DCMAKE_VERBOSE_MAKEFILE=ON"
                ;;

            packages)
                echo "#### Building packages ####"
                mkdir -p packages 2>/dev/null
                rm -f packages/*
                if [[ -d build/linux-gnu/bin  ]]; then
                    tar -zcvf packages/bgd3-linux-gnu-$(date +"%Y-%m-%d").tgz build/linux-gnu/bin/* dependencies/linux-gnu/* WhatsNew.txt --transform='s,[^/]*/,,g';
                fi
                if [[ -d build/i386-linux-gnu/bin ]]; then
                    tar -zcvf packages/bgd3-i386-linux-gnu-$(date +"%Y-%m-%d").tgz build/i386-linux-gnu/bin/* dependencies/i386-linux-gnu/* WhatsNew.txt --transform='s,[^/]*/,,g';
                fi
                if [[ -d build/i686-w64-mingw32/bin ]]; then
                    rar a -ep1 packages/bgd3-i686-w64-mingw32-$(date +"%Y-%m-%d").rar build/i686-w64-mingw32/bin/*.exe build/i686-w64-mingw32/bin/*.dll dependencies/i686-w64-mingw32/* WhatsNew.txt;
                fi
                if [[ -d build/x86_64-w64-mingw32/bin ]]; then
                    rar a -ep1 packages/bgd3-x86_64-w64-mingw32-$(date +"%Y-%m-%d").rar build/x86_64-w64-mingw32/bin/*.exe build/x86_64-w64-mingw32/bin/*.dll dependencies/x86_64-w64-mingw32/* WhatsNew.txt;
                fi
                if [[ -d build/aarch64-none-elf/bin ]]; then
                    tar -zcvf packages/bgd3-aarch64-none-elf-$(date +"%Y-%m-%d").tgz build/aarch64-none-elf/bin/bgd3i.elf WhatsNew.txt  --transform='s,[^/]*/,,g';
                fi
                for triplet in x86_64-apple-darwin14 arm64-apple-darwin21.4; do
                    if [[ -d build/$triplet/bin ]]; then
                        build_app bgd3c $triplet
                        build_app bgd3i $triplet
                        build_app bgd3 $triplet
                        build_app moddesc $triplet
                    fi
                done
                exit 0
                ;;

            one-job)
                ONE_JOB=1
                ;;

            *)
                # unknown option
                show_help
                ;;
        esac
    done

    if [ "$TARGET" == "" ]
    then
        case $(uname -s|tr '[:upper:]' '[:lower:]') in
            mingw64*)
                TARGET=x86_64-w64-mingw32
                COMPILER="-MINGW"
                SDL2GPUDIR="../../vendor/sdl-gpu/build/$ENV{TARGET}"
                if [ "$MSYSTEM" = "" ]; then
                    # linux
                    CMAKE_EXTRA="-DCMAKE_TOOLCHAIN_FILE=cmake/Toolchains/Toolchain-cross-mingw32-linux.cmake -DSDL2_INCLUDE_DIR=/usr/x86_64-w64-mingw32/include/SDL2"
                fi
                ;;

            linux)
                TARGET=linux-gnu
                ;;
        esac

        if [ "$TARGET" == "" ]
        then
            show_help
        fi
    fi

    if [ "$TARGET" = macosx ]; then
        local osxcross_sdk=
        if [[ -n "$SDKROOT" && -x "$SDKROOT/../../bin/o64-clang" ]]; then
            osxcross_sdk=$SDKROOT
        fi
        MACOS_CMAKE_ARGS=(-DCMAKE_POLICY_VERSION_MINIMUM=3.5)
        if [[ $(uname -s) == Darwin && -z "${OSXCROSS:-}$osxcross_sdk" ]]; then
            local macos_arch brew_prefix mixer_prefix readline_prefix
            macos_arch=$(uname -m)
            TARGET="macos-$macos_arch"
            USE_SDL2=${USE_SDL2:-1}
            if ! command -v brew >/dev/null; then
                echo "The native macOS build requires Homebrew. See docs/bgd3/DEVKIT.md." >&2
                exit 1
            fi
            brew_prefix=$(brew --prefix) || exit 1
            mixer_prefix=$(brew --prefix sdl2_mixer) || exit 1
            readline_prefix=$(brew --prefix readline) || exit 1
            PKG_CONFIG_PATH="$readline_prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
            MACOS_CMAKE_ARGS+=(
                "-DCMAKE_OSX_ARCHITECTURES=$macos_arch"
                "-DCMAKE_PREFIX_PATH=$brew_prefix"
                "-DSDLMIXER_INCLUDE_DIR=$mixer_prefix/include/SDL2"
            )
        else
            local osxcross_arch=${OSXCROSS_ARCH:-x86_64} macos_min macos_sdk cross_cc
            case $osxcross_arch in
                x86_64) TARGET=x86_64-apple-darwin14; macos_sdk=10.10; macos_min=10.10; cross_cc=o64-clang ;;
                arm64) TARGET=arm64-apple-darwin21.4; macos_sdk=12.3; macos_min=12.0; cross_cc=oa64-clang ;;
                *) echo "OSXCROSS_ARCH must be x86_64 or arm64" >&2; exit 1 ;;
            esac
            export SDKROOT="${osxcross_sdk:-${OSXCROSS:-/opt/osxcross}/target/SDK/MacOSX$macos_sdk.sdk}"
            local cross_tools="$SDKROOT/../../bin"
            local macports="$SDKROOT/../../macports/pkgs/opt/local"
            if [[ ! -d "$SDKROOT" || ! -x "$cross_tools/$cross_cc" ]]; then
                echo "osxcross or its macOS SDK was not found at $SDKROOT. Set OSXCROSS or SDKROOT." >&2
                exit 1
            fi
            MACOS_CMAKE_ARGS+=(
                -DCMAKE_SYSTEM_NAME=Darwin
                -DCMAKE_OSX_DEPLOYMENT_TARGET=$macos_min
                -DCMAKE_OSX_ARCHITECTURES=$osxcross_arch
                "-DCMAKE_OSX_SYSROOT=$SDKROOT"
                "-DCMAKE_C_COMPILER=$cross_tools/$cross_cc"
                "-DCMAKE_CXX_COMPILER=$cross_tools/$cross_cc++"
                -DCMAKE_C_FLAGS=-Wno-pointer-sign
                "-DSDL2_INCLUDE_DIR=$macports/include/SDL2"
                "-DSDL2_LIBRARY=$macports/lib/libSDL2.dylib"
                "-DSDL2_LIBRARIES=$macports/lib/libSDL2.dylib"
                "-DSDL2_IMAGE_INCLUDE_DIR=$macports/include/SDL2"
                "-DSDL2_IMAGE_LIBRARY=$macports/lib/libSDL2_image.dylib"
                "-DSDL2_Mixer_INCLUDE_DIRS=$macports/include/SDL2"
                "-DSDLMIXER_LIBRARY=$macports/lib/libSDL2_mixer.dylib"
            )
            EXTRA_CFLAGS+="-I\"$macports/include\""
            STDLIBSFLAGS="-L$macports/lib"
        fi
    fi

    # PS3 draws with SDL_gpu on OpenGL (RSXGL), built by vendor/build-ps3-gl.sh. `use_sdl2`: SDL_Renderer, as before
    if [ "$TARGET" == "powerpc64-ps3-elf" ]
    then
        local PS3GL="$PWD/build/$TARGET/ps3-gl"
        # drop what an earlier build with the other renderer left in the cache (-U goes before the -D)
        CMAKE_EXTRA="-U*SDL2_* -U*SDL_GPU* -UBGC_PC_SDL2* -UBGC_GFX_BACKEND $CMAKE_EXTRA"
        if [ -n "$REQUESTED_SDL2" ]; then
            USE_SDL2=1
            USE_SDL2_GPU=0
            CMAKE_EXTRA+=" -DSDL2_INCLUDE_DIR=${PS3DEV}/portlibs/ppu/include/SDL2 -DSDL2_LIBRARY=${PS3DEV}/portlibs/ppu/lib/libSDL2.a"
            CMAKE_EXTRA+=" -DSDL2_IMAGE_INCLUDE_DIR=${PS3DEV}/portlibs/ppu/include/SDL2 -DSDL2_MIXER_INCLUDE_DIR=${PS3DEV}/portlibs/ppu/include/SDL2"
            export PS3_SDL2_PKGCONFIG= PS3_GL_LIBS=
            MACOS_CMAKE_ARGS+=("-DCMAKE_C_FLAGS=-mcpu=cell")
            if [ -d "$PS3GL" ]; then echo sdl_renderer > "$PS3GL/renderer"; fi
        else
            USE_SDL2=0
            USE_SDL2_GPU=1
            sh vendor/build-ps3-gl.sh || exit 1
            echo opengl > "$PS3GL/renderer"
            MACOS_CMAKE_ARGS+=("-DCMAKE_C_FLAGS=-mcpu=cell -I$PS3GL/include")
            export PS3_SDL2_PKGCONFIG="$PWD/vendor/ps3-gl/sdl2/lib/pkgconfig"
            export PS3_GL_LIBS="-Wl,-u,__libc_auto_lock_allocate -L$PS3GL/lib -llockfix -lEGL -lGL -lrsx -lgcm_sys -lstdc++"
            CMAKE_EXTRA+=" -DSDL2_INCLUDE_DIR=$PS3GL/include/SDL2 -DSDL2_LIBRARY=$PS3GL/lib/libSDL2.a"
            CMAKE_EXTRA+=" -DSDL2_IMAGE_INCLUDE_DIR=${PS3DEV}/portlibs/ppu/include/SDL2 -DSDL2_MIXER_INCLUDE_DIR=${PS3DEV}/portlibs/ppu/include/SDL2"
            CMAKE_EXTRA+=" -DSDL_GPU_INCLUDE_DIR=$PWD/vendor/sdl-gpu/include -DSDL_GPU_LIBRARY=$PS3GL/lib/libSDL2_gpu.a"
            CMAKE_EXTRA+=" -DBGC_SDL_GPU_INCLUDE_DIR=$PWD/vendor/sdl-gpu/include -DBGC_SDL_GPU_LIBRARY=$PS3GL/lib/libSDL2_gpu.a"
        fi
    fi

    if [ "$USE_SDL2" == "1" ]
    then
        EXTRA_CFLAGS+=" -DUSE_SDL2=1"
    else
        EXTRA_CFLAGS+=" -DUSE_SDL2_GPU=1"
        MISC_FLAGS+=" -DUSE_SDL2_GPU=1"
        export USE_SDL2_GPU
    fi

    if [ "$STATIC_ENABLED" == "1" ]
    then
        EXTRA_CFLAGS+=" -D__STATIC__"
        LIBRARY_BUILD_TYPE=STATIC
        cd bgdapps
        ./make-fakedl.sh
        cd -
    fi

    if [ "$TARGET" == "linux-gnu" ]
    then
        # SDL2 real propio, no el del sistema (que puede ser sdl2-compat)
        sh vendor/build-sdl2.sh "$TARGET" || exit 1
        SDL2_PREFIX="$PWD/vendor/sdl2/$TARGET"
        PKG_CONFIG_PATH="$SDL2_PREFIX/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
        # -U: un build ya configurado guarda las rutas del SDL2 del sistema
        CMAKE_EXTRA+=" -U*SDL2_* -UBGC_PC_SDL2* -DSDL2_DIR=$SDL2_PREFIX/lib/cmake/SDL2"
        CMAKE_EXTRA+=" -DSDL2_INCLUDE_DIR=$SDL2_PREFIX/include/SDL2 -DSDL2_LIBRARY=$SDL2_PREFIX/lib/libSDL2.so"
        CMAKE_EXTRA+=' -DCMAKE_BUILD_RPATH=$ORIGIN'
    fi

    export PKG_CONFIG_PATH
    export TARGET
    export SDL2GPUDIR
    export SDL2GPULIBDIR
    export COMPILER
    export LIBRARY_BUILD_TYPE

    if [ "$CLEAN" == "1" ]
    then
        echo "### Cleaning previous build ($TARGET) ###"
        rm -rf build/$TARGET
    fi

    echo "### Building BennuGD ($TARGET) ###"
    mkdir -p build/$TARGET 2>/dev/null
    cd build/$TARGET
    cmake ../.. $DEBUG ${CMAKE_CXX_COMPILER} -DTARGET=${TARGET} -DINCLUDE_DIRECTORIES="${INCLUDE_DIRECTORIES}" -DCMAKE_BUILD_TYPE=$BUILD_TYPE $CMAKE_EXTRA "${MACOS_CMAKE_ARGS[@]}" $VERBOSE -DEXTRA_CFLAGS="$EXTRA_CFLAGS" $MISC_FLAGS -DLIBRARY_BUILD_TYPE=$LIBRARY_BUILD_TYPE -DSTDLIBSFLAGS="${STDLIBSFLAGS}" || exit 1
    if grep -q "CMAKE_GENERATOR:INTERNAL=Ninja" CMakeCache.txt; then
        ninja || exit 1
    elif grep -q "CMAKE_GENERATOR:INTERNAL=Unix Makefiles" CMakeCache.txt; then
        if [ $ONE_JOB -eq 0 ]; then
            make -j $MAKE_TARGET || exit 1
        else
            make $MAKE_TARGET || exit 1
        fi
    fi
    cd -

    # la biblioteca viaja con los binarios (los paquetes copian bin/ entero)
    if [ "$TARGET" == "linux-gnu" ]
    then
        cp -f "$SDL2_PREFIX/lib/libSDL2-2.0.so.0" "build/$TARGET/bin/" || exit 1
    fi

}

build_target "$@"

echo "### Build done! ###"

exit 0
