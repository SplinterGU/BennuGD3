# libbgdcore - motor de bajo nivel de BennuGD 3.
#
# Standalone:   cmake -S bgdcore -B build-core && cmake --build build-core && ctest --test-dir build-core
# Como subdir:  el CMakeLists raiz lo anade con -DBGD_BUILD_BGDCORE=ON
cmake_minimum_required(VERSION 3.5...3.29)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(BGDCORE_STANDALONE ON)
    project(bgdcore LANGUAGES C)
else()
    set(BGDCORE_STANDALONE OFF)
    project(bgdcore C)
endif()

option(BGDCORE_WITH_SDL2 "Plataforma, input y audio sobre SDL2/SDL2_mixer (se desactivan solos si no se encuentran)" ON)
option(BGDCORE_MULTIDRAW "primitivas multiples de dibujo (ENABLE_MULTIDRAW de BGD2)" ON)
set(ENABLE_MULTIDRAW ${BGDCORE_MULTIDRAW})
option(BGDCORE_GFX "Graficos 2D (necesita SDL2 y un backend de render)" ON)
# Vulkan por defecto en toda plataforma que lo admita; OpenGL solo si se pide al arrancar. Switch, PS3 y Apple no tienen Vulkan.
if(NINTENDO_SWITCH OR PS3_PPU OR APPLE)
    set(_bgc_vulkan_default OFF)
else()
    set(_bgc_vulkan_default ON)
endif()
option(BGDCORE_VULKAN "Render con Vulkan por defecto (SDL_gpu tiene que estar construido con ENABLE_VULKAN)" ${_bgc_vulkan_default})
set(BGDCORE_GFX_BACKEND "AUTO" CACHE STRING "Backend de render: AUTO (sdl-gpu si se encuentra, si no SDL_Renderer), SDL_GPU o SDL_RENDERER")
set_property(CACHE BGDCORE_GFX_BACKEND PROPERTY STRINGS AUTO SDL_GPU SDL_RENDERER)
option(BGDCORE_SHARED         "Construir libbgdcore como libreria dinamica (ignorado si LIBRARY_BUILD_TYPE esta definido)" OFF)
option(BGDCORE_BUILD_TESTS    "Construir los tests"    ${BGDCORE_STANDALONE})
option(BGDCORE_BUILD_EXAMPLES "Construir los ejemplos" ${BGDCORE_STANDALONE})
option(BGDCORE_DIFF_TESTS "Tests diferenciales contra el codigo original de BGD2 (necesitan ../core)" ON)
option(BGDCORE_SANITIZE       "ASan + UBSan (solo gcc/clang)" OFF)

# El build.sh de BGD2 pasa -DLIBRARY_BUILD_TYPE=SHARED|STATIC y -DTARGET=<triplete>.
if(DEFINED LIBRARY_BUILD_TYPE AND NOT "${LIBRARY_BUILD_TYPE}" STREQUAL "")
    set(_bgc_type "${LIBRARY_BUILD_TYPE}")
elseif(BGDCORE_SHARED)
    set(_bgc_type SHARED)
else()
    set(_bgc_type STATIC)
endif()

if(NOT BGDCORE_STANDALONE AND DEFINED TARGET)
    # misma convencion de salida que el resto de subproyectos de BGD2
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/${TARGET}/bin/")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/${TARGET}/bin/")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/${TARGET}/bin/")
endif()

find_package(ZLIB REQUIRED)
include(CheckLibraryExists)
check_library_exists(m cos "" BGC_HAVE_LIBM)

# Linux: si el arbol tiene su SDL2 (vendor/build-sdl2.sh), se compila y enlaza con ese, igual que build.sh y SDL_gpu;
# mezclarlo con el del sistema (sdl2-compat) daba cabeceras de uno y biblioteca de otro.
set(_bgc_sdl2 "${CMAKE_CURRENT_SOURCE_DIR}/../vendor/sdl2/linux-gnu")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING AND NOT SDL2_DIR AND EXISTS "${_bgc_sdl2}/lib/cmake/SDL2")
    get_filename_component(_bgc_sdl2 "${_bgc_sdl2}" ABSOLUTE)
    set(ENV{PKG_CONFIG_PATH} "${_bgc_sdl2}/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
    set(SDL2_DIR "${_bgc_sdl2}/lib/cmake/SDL2" CACHE PATH "SDL2 del arbol")
    set(SDL2_INCLUDE_DIR "${_bgc_sdl2}/include/SDL2" CACHE PATH "SDL2 del arbol")
    set(SDL2_LIBRARY "${_bgc_sdl2}/lib/libSDL2.so" CACHE STRING "SDL2 del arbol")
endif()

# --- SDL2 / SDL2_mixer (opcionales) -------------------------------------------------------------------------------
# Primero pkg-config; si no, los modulos Find* del repo (los que usa build.sh en Android, MinGW, macOS...).
set(BGC_SDL2_INCLUDE_DIRS "")
set(BGC_SDL2_LIBS "")
set(BGC_MIXER_INCLUDE_DIRS "")
set(BGC_MIXER_LIBS "")
set(BGC_WITH_SDL2 OFF)
set(BGC_WITH_AUDIO OFF)
if(BGDCORE_WITH_SDL2)
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../cmake/Modules")
    # Android: build.sh pasa PREFIX_JNI (vendor/android/<triplete>/<abi>) con SDL2, ogg, vorbis y theora ya compilados para
    # ese ABI; se usan SUS .pc (el pkg-config del host daria includes y librerias del PC).
    if(PREFIX_JNI AND EXISTS "${PREFIX_JNI}/lib/pkgconfig")
        set(ENV{PKG_CONFIG_LIBDIR} "${PREFIX_JNI}/lib/pkgconfig")
        set(ENV{PKG_CONFIG_PATH} "")
    elseif(PS3_PPU AND EXISTS "$ENV{PS3DEV}/portlibs/ppu/lib/pkgconfig")
        # PS3 (ps3dev/PSL1GHT): portlibs del PPU, nunca los del host
        set(ENV{PKG_CONFIG_LIBDIR} "$ENV{PS3DEV}/portlibs/ppu/lib/pkgconfig")
        # PS3 with SDL_gpu: an SDL2 that leaves the RSX to OpenGL (experimental)
        set(ENV{PKG_CONFIG_PATH} "$ENV{PS3_SDL2_PKGCONFIG}")
    elseif(PS4 AND EXISTS "$ENV{OPENORBIS}/usr/lib/pkgconfig")
        # PS4 (OpenOrbis): portlibs del toolchain, nunca las del host
        set(ENV{PKG_CONFIG_LIBDIR} "$ENV{OPENORBIS}/usr/lib/pkgconfig")
        set(ENV{PKG_CONFIG_PATH} "")
        # los .pc llevan prefix=/opt/pacbrew; si el toolchain esta en otra carpeta (<raiz>/opt/pacbrew/...) se reubican
        string(REGEX REPLACE "/opt/pacbrew/ps4/openorbis/?$" "" _ps4_root "$ENV{OPENORBIS}")
        if(NOT _ps4_root STREQUAL "$ENV{OPENORBIS}")
            set(ENV{PKG_CONFIG_SYSROOT_DIR} "${_ps4_root}")
        endif()
    elseif(APPLE AND CMAKE_CROSSCOMPILING AND EXISTS "$ENV{SDKROOT}/../../macports/pkgs/opt/local/lib/pkgconfig")
        # osxcross: los .pc de macports llevan prefix=/opt/local; SYSROOT_DIR los reubica dentro de macports/pkgs
        set(ENV{PKG_CONFIG_LIBDIR} "$ENV{SDKROOT}/../../macports/pkgs/opt/local/lib/pkgconfig")
        set(ENV{PKG_CONFIG_SYSROOT_DIR} "$ENV{SDKROOT}/../../macports/pkgs")
        set(ENV{PKG_CONFIG_PATH} "")
    endif()
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(BGC_PC_SDL2 QUIET sdl2)
        pkg_check_modules(BGC_PC_MIXER QUIET SDL2_mixer)
    endif()
    if(BGC_PC_SDL2_FOUND)
        set(BGC_SDL2_INCLUDE_DIRS ${BGC_PC_SDL2_INCLUDE_DIRS})
        set(BGC_SDL2_LIBS ${BGC_PC_SDL2_LDFLAGS})
        set(BGC_WITH_SDL2 ON)
    else()
        set(SDL2_BUILDING_LIBRARY TRUE)
        find_package(SDL2 QUIET)
        if(SDL2_FOUND OR (SDL2_INCLUDE_DIR AND SDL2_LIBRARY))
            set(BGC_SDL2_INCLUDE_DIRS ${SDL2_INCLUDE_DIR} ${SDL2_INCLUDE_DIRS})
            set(BGC_SDL2_LIBS ${SDL2_LIBRARY} ${SDL2_LIBRARIES})
            set(BGC_WITH_SDL2 ON)
        endif()
    endif()
    if(BGC_WITH_SDL2)
        if(BGC_PC_MIXER_FOUND)
            set(BGC_MIXER_INCLUDE_DIRS ${BGC_PC_MIXER_INCLUDE_DIRS})
            set(BGC_MIXER_LIBS ${BGC_PC_MIXER_LDFLAGS})
            set(BGC_WITH_AUDIO ON)
        else()
            find_package(SDL2_mixer QUIET)
            if(SDLMIXER_INCLUDE_DIR AND SDLMIXER_LIBRARY)
                set(BGC_MIXER_INCLUDE_DIRS ${SDLMIXER_INCLUDE_DIR})
                set(BGC_MIXER_LIBS ${SDLMIXER_LIBRARY})
                set(BGC_WITH_AUDIO ON)
            endif()
        endif()
    endif()
endif()
# --- SDL2_image (opcional): cargar PNG/JPG/... y guardar PNG con SDL_Renderer ------------------------------------
set(BGC_IMAGE_INCLUDE_DIRS "")
set(BGC_IMAGE_LIBS "")
set(BGC_WITH_IMAGE OFF)
if(BGC_WITH_SDL2)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(BGC_PC_IMAGE QUIET SDL2_image)
    endif()
    if(BGC_PC_IMAGE_FOUND)
        set(BGC_IMAGE_INCLUDE_DIRS ${BGC_PC_IMAGE_INCLUDE_DIRS})
        set(BGC_IMAGE_LIBS ${BGC_PC_IMAGE_LDFLAGS})
        set(BGC_WITH_IMAGE ON)
    else()
        find_package(SDL2_image QUIET)
        if((SDL2_IMAGE_INCLUDE_DIR OR SDL2_image_INCLUDE_DIRS) AND (SDL2_IMAGE_LIBRARY OR SDL2_image_LIBRARIES))
            set(BGC_IMAGE_INCLUDE_DIRS ${SDL2_IMAGE_INCLUDE_DIR} ${SDL2_image_INCLUDE_DIRS})
            set(BGC_IMAGE_LIBS ${SDL2_IMAGE_LIBRARY} ${SDL2_image_LIBRARIES})
            set(BGC_WITH_IMAGE ON)
        endif()
    endif()
endif()

# --- video (theora): opcional; theoraplay (nuestro fork) es el submodulo vendor/theoraplay ----------------------------------------
set(BGC_WITH_VIDEO OFF)
set(BGC_VIDEO_LIBS "")
set(BGC_THEORAPLAY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../vendor/theoraplay")
option(BGDCORE_VIDEO "Reproduccion de video Ogg Theora (necesita theora, vorbis y ogg)" ON)
if(BGDCORE_VIDEO AND BGC_WITH_SDL2 AND PKG_CONFIG_FOUND AND EXISTS "${BGC_THEORAPLAY_DIR}/theoraplay.c")
    if(NINTENDO_SWITCH)
        # SDL2_mixer of devkitPro links Tremor (libvorbisidec), which has the symbols of libvorbis: the video uses it too
        pkg_check_modules(BGC_PC_THEORA QUIET theoradec vorbisidec ogg)
    else()
        pkg_check_modules(BGC_PC_THEORA QUIET theoradec vorbis ogg)
    endif()
    if(BGC_PC_THEORA_FOUND)
        set(BGC_VIDEO_LIBS ${BGC_PC_THEORA_LDFLAGS})
        set(BGC_WITH_VIDEO ON)
    endif()
endif()

# --- gfx: backend de render ----------------------------------------------------------------------------------------
set(BGC_WITH_GFX OFF)
set(BGC_GFX_SDL_GPU OFF)
set(BGC_GFX_SDL_RENDERER OFF)
set(BGC_GPU_INCLUDE_DIRS "")
set(BGC_GPU_LIBS "")
if(BGC_WITH_SDL2 AND BGDCORE_GFX)
    if(NOT BGDCORE_GFX_BACKEND STREQUAL "SDL_RENDERER")
        # sdl-gpu: el que usa BGD2 (vendor/sdl-gpu del repo, o SDL_GPU_INCLUDE_DIR / SDL_GPU_LIBRARY, o SDL2GPUDIR)
        get_filename_component(_bgd_root "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
        # build.sh exporta TARGET (triplete) y COMPILER ("-MINGW" en Windows): sdl-gpu se construye en
        # vendor/sdl-gpu/build/<TARGET>/SDL_gpu[-MINGW]. Al compilar para otra plataforma NO se mira la del host.
        set(_gpu_target "${TARGET}")
        if("${_gpu_target}" STREQUAL "" AND NOT "$ENV{TARGET}" STREQUAL "")
            set(_gpu_target "$ENV{TARGET}")
        endif()
        if("${_gpu_target}" STREQUAL "" AND NOT CMAKE_CROSSCOMPILING)
            set(_gpu_target "linux-gnu")
        endif()
        set(_gpu_inc_paths "")
        set(_gpu_lib_paths "")
        if(NOT "${_gpu_target}" STREQUAL "")
            foreach(_sfx "" "-MINGW" "$ENV{COMPILER}")
                set(_d "${_bgd_root}/vendor/sdl-gpu/build/${_gpu_target}/SDL_gpu${_sfx}")
                list(APPEND _gpu_inc_paths "${_d}/include")
                list(APPEND _gpu_lib_paths "${_d}/lib" "${_d}/bin")
            endforeach()
        endif()
        if(NOT CMAKE_CROSSCOMPILING)
            list(APPEND _gpu_inc_paths ${_bgd_root}/vendor/sdl-gpu/include /usr/include /usr/local/include)
            list(APPEND _gpu_lib_paths /usr/lib /usr/local/lib)
        else()
            list(APPEND _gpu_inc_paths ${_bgd_root}/vendor/sdl-gpu/include)
        endif()
        find_path(BGC_SDL_GPU_INCLUDE_DIR SDL_gpu.h
            HINTS ${SDL_GPU_INCLUDE_DIR} $ENV{SDL2GPUDIR}/include
            PATHS ${_gpu_inc_paths}
            PATH_SUFFIXES SDL2 SDL_gpu
            NO_CMAKE_FIND_ROOT_PATH)
        find_library(BGC_SDL_GPU_LIBRARY NAMES SDL2_gpu SDL_gpu
            HINTS ${SDL_GPU_LIBRARY} $ENV{SDL2GPULIBDIR}
            PATHS ${_gpu_lib_paths}
            PATH_SUFFIXES lib lib64
            NO_CMAKE_FIND_ROOT_PATH)
        if(BGC_SDL_GPU_INCLUDE_DIR AND BGC_SDL_GPU_LIBRARY)
            set(BGC_GFX_SDL_GPU ON)
            set(BGC_GPU_INCLUDE_DIRS ${BGC_SDL_GPU_INCLUDE_DIR})
            set(BGC_GPU_LIBS ${BGC_SDL_GPU_LIBRARY})
        elseif(BGDCORE_GFX_BACKEND STREQUAL "SDL_GPU")
            message(FATAL_ERROR "bgdcore: se pidio el backend SDL_GPU pero no se encuentra sdl-gpu (SDL_GPU_INCLUDE_DIR / SDL_GPU_LIBRARY)")
        endif()
    endif()
    if(NOT BGC_GFX_SDL_GPU)
        set(BGC_GFX_SDL_RENDERER ON)
    endif()
    set(BGC_WITH_GFX ON)
endif()
if(BGC_WITH_GFX)
    if(BGC_GFX_SDL_GPU)
        message(STATUS "bgdcore: gfx = ON, backend SDL_GPU (${BGC_SDL_GPU_LIBRARY})")
    else()
        message(STATUS "bgdcore: gfx = ON, backend SDL_RENDERER")
    endif()
else()
    message(STATUS "bgdcore: gfx = OFF")
endif()

message(STATUS "bgdcore: SDL2 (plataforma + input) = ${BGC_WITH_SDL2}, SDL2_mixer (audio) = ${BGC_WITH_AUDIO}, SDL2_image = ${BGC_WITH_IMAGE}, video = ${BGC_WITH_VIDEO}")

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/include/bgdcore/config.h.in"
               "${CMAKE_CURRENT_BINARY_DIR}/include/bgdcore/config.h")

set(_bgc_sources
    src/bgdcore.c
    src/instance/dispatcher.c
    src/base/fmath.c
    src/base/math.c
    src/base/util.c
    src/base/geometry.c
    src/base/xctype.c
    src/base/list.c
    src/base/file.c
    src/base/regex.c src/base/strregex.c src/base/crypt.c src/base/text.c
    src/base/dirs.c src/base/store.c src/base/steam.c src/base/net.c src/base/timefmt.c src/base/rterror.c src/base/nstring.c
)
if(BGC_WITH_SDL2)
    list(APPEND _bgc_sources
        src/platform/platform.c src/platform/bgload.c src/platform/timer.c src/platform/paths.c
        src/input/input.c src/input/key.c src/input/mouse.c src/input/touch.c src/input/sensors.c src/input/joy.c)
endif()
if(BGC_WITH_AUDIO)
    list(APPEND _bgc_sources src/audio/audio.c)
endif()
set(_bgc_gfx_sources
    src/gfx/bitmap.c src/gfx/blend.c src/gfx/blit.c src/gfx/clear.c src/gfx/draw.c src/gfx/file_div.c src/gfx/collision.c src/gfx/drawobj.c src/gfx/map.c src/gfx/mathobj.c src/gfx/glyph.c src/gfx/cursor.c src/gfx/fade.c src/gfx/font.c
    src/gfx/frame.c src/gfx/grlib.c src/gfx/instance.c src/gfx/object.c src/gfx/pathfind.c src/gfx/pixel.c
    src/gfx/regions.c src/gfx/screen.c src/gfx/scroll.c src/gfx/state_access.c src/gfx/shaders.c src/gfx/text.c src/gfx/video.c src/gfx/wm.c src/gfx/window.c
    src/gfx/state.c)
if(NOT BGC_WITH_GFX)
    set(BGC_WITH_VIDEO OFF)
endif()
if(BGC_WITH_VIDEO)
    if(NINTENDO_SWITCH)
        set_property(SOURCE "${BGC_THEORAPLAY_DIR}/theoraplay.c" APPEND PROPERTY COMPILE_DEFINITIONS THEORAPLAY_TREMOR)
    endif()
    list(APPEND _bgc_gfx_sources src/gfx/media.c src/gfx/media_theora.c "${BGC_THEORAPLAY_DIR}/theoraplay.c")
else()
    # sin video (consolas, plataformas sin theora): MEDIA_* existen pero siempre fallan
    list(APPEND _bgc_gfx_sources src/gfx/media_stub.c)
endif()
if(BGC_WITH_GFX)
    list(APPEND _bgc_sources ${_bgc_gfx_sources})
endif()

if(PS3_PPU)
    list(APPEND _bgc_sources src/platform/ps3_savedata.c)
    set_source_files_properties(src/platform/ps3_savedata.c PROPERTIES COMPILE_FLAGS "-std=gnu99")   # PSL1GHT headers
endif()
add_library(bgdcore ${_bgc_type} ${_bgc_sources})
set_target_properties(bgdcore PROPERTIES OUTPUT_NAME bgd3core)

if(BGC_WITH_SDL2)
    # cabeceras PUBLIC: las publicas definen constantes con nombres de SDL, SDL_gpu y SDL_mixer
    target_include_directories(bgdcore SYSTEM PUBLIC ${BGC_SDL2_INCLUDE_DIRS})
    target_link_libraries(bgdcore PUBLIC ${BGC_SDL2_LIBS})
endif()
if(BGC_WITH_GFX AND BGC_GFX_SDL_GPU)
    target_include_directories(bgdcore SYSTEM PUBLIC ${BGC_GPU_INCLUDE_DIRS})
    target_link_libraries(bgdcore PUBLIC ${BGC_GPU_LIBS})
endif()
# SDL_Renderer en Windows: sdl_interop.h incluye GL/glew.h (solo cabeceras; no se enlaza GLEW). MinGW no las trae: si no
# estan instaladas, valen las del submodulo sdl-gpu.
if(WIN32 AND BGC_WITH_GFX AND BGC_GFX_SDL_RENDERER)
    include(CheckIncludeFile)
    check_include_file("GL/glew.h" BGC_HAVE_SYSTEM_GLEW_H)
    if(NOT BGC_HAVE_SYSTEM_GLEW_H)
        target_include_directories(bgdcore SYSTEM PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../vendor/sdl-gpu/src/externals/glew>)
    endif()
endif()
if(BGC_WITH_GFX AND BGC_GFX_SDL_GPU AND BGDCORE_VULKAN)
    target_compile_definitions(bgdcore PRIVATE BGC_VULKAN)
endif()
if(BGC_WITH_GFX)
    # shaders.c y video.c llaman a OpenGL directamente (igual que libbggfx de BGD2, que lo enlazaba por plataforma)
    if(ANDROID)
        set(BGC_GL_LIBS GLESv1_CM GLESv2 log android)
    elseif(MINGW OR WIN32)
        set(BGC_GL_LIBS opengl32)
    elseif(NINTENDO_SWITCH)
        # devkitPro (Mesa): no hay libGL; el render va por GLES2 sobre EGL
        set(BGC_GL_LIBS GLESv2 EGL glapi drm_nouveau)
    elseif(PS3_PPU)
        if(BGC_GFX_SDL_GPU)
            # OpenGL from RSXGL (experimental): PS3_GL_LIBS says where it is
            set(BGC_GL_LIBS $ENV{PS3_GL_LIBS})
            separate_arguments(BGC_GL_LIBS)
        else()
            # PS3: render por SDL_Renderer (SDL2 de PSL1GHT); no hay libGL
            set(BGC_GL_LIBS "")
        endif()
    elseif(PS4)
        # PS4: de momento render por SDL_Renderer
        set(BGC_GL_LIBS "")
    elseif(CMAKE_CROSSCOMPILING AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # Linux 32 bits: FindOpenGL devolveria las de 64 bits del host; -lGL lo resuelve el enlazador con -m32
        set(BGC_GL_LIBS GL)
    else()
        find_package(OpenGL QUIET)
        if(OPENGL_gl_LIBRARY)
            set(BGC_GL_LIBS ${OPENGL_gl_LIBRARY})
        elseif(OPENGL_LIBRARIES)
            set(BGC_GL_LIBS ${OPENGL_LIBRARIES})
        else()
            set(BGC_GL_LIBS GL)
        endif()
    endif()
    target_link_libraries(bgdcore PUBLIC ${BGC_GL_LIBS})
endif()
if(PS3_PPU)
    # PSL1GHT: pthreads (theoraplay, SDL2) estan en libpthread.a y no se enlazan solos
    target_link_libraries(bgdcore PUBLIC pthread)
endif()
if(BGC_WITH_AUDIO)
    target_include_directories(bgdcore SYSTEM PUBLIC ${BGC_MIXER_INCLUDE_DIRS})
    target_link_libraries(bgdcore PUBLIC ${BGC_MIXER_LIBS})
endif()

if(BGC_WITH_IMAGE)
    target_include_directories(bgdcore SYSTEM PRIVATE ${BGC_IMAGE_INCLUDE_DIRS})
    target_link_libraries(bgdcore PUBLIC ${BGC_IMAGE_LIBS})
endif()

# Las cabeceras publicas usan nombres de SDL: se anotan sus carpetas para que un programa en C no tenga que configurarlas
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/include/bgdcore/deps.cmake"
     "set(BGDCORE_DEP_INCLUDE_DIRS \"${BGC_SDL2_INCLUDE_DIRS};${BGC_MIXER_INCLUDE_DIRS};${BGC_GPU_INCLUDE_DIRS}\")\n")
# SDL_gpu no suele estar instalado en el sistema: sus cabeceras van con la libreria, para poder copiarla a otra maquina
foreach(_d ${BGC_GPU_INCLUDE_DIRS})
    file(GLOB _gpu_headers "${_d}/SDL_gpu*.h")
    if(_gpu_headers)
        file(COPY ${_gpu_headers} DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/include/bgdcore/sdl_gpu")
    endif()
endforeach()


if(BGC_WITH_VIDEO)
    target_include_directories(bgdcore SYSTEM PRIVATE ${BGC_THEORAPLAY_DIR} ${BGC_PC_THEORA_INCLUDE_DIRS})
    target_link_libraries(bgdcore PUBLIC ${BGC_VIDEO_LIBS})
endif()

target_include_directories(bgdcore PRIVATE ${ZLIB_INCLUDE_DIRS})
target_link_libraries(bgdcore PUBLIC ${ZLIB_LIBRARIES})
set(BGC_NET_LIBS "")
if(PS3_PPU)
    set(BGC_NET_LIBS net sysmodule sysutil)    # sysutil: save data
    target_link_libraries(bgdcore PUBLIC ${BGC_NET_LIBS})
endif()
if(WIN32 OR MINGW)
    set(BGC_NET_LIBS ws2_32)
    target_link_libraries(bgdcore PUBLIC ${BGC_NET_LIBS})
endif()
if(BGC_HAVE_LIBM AND NOT WIN32)
    target_link_libraries(bgdcore PUBLIC m)
endif()

target_include_directories(bgdcore
    PUBLIC  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
            $<INSTALL_INTERFACE:include>
)
target_compile_definitions(bgdcore PRIVATE BGC_BUILDING)
if(_bgc_type STREQUAL "STATIC")
    target_compile_definitions(bgdcore PUBLIC BGC_STATIC)
endif()

# regex.c es GNU regex heredado: fall-through intencionados y comparaciones con/sin signo en macros antiguas.
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    set_source_files_properties(src/base/regex.c PROPERTIES COMPILE_OPTIONS
        "-Wno-sign-compare;-Wno-implicit-fallthrough;-Wno-unused-result;-Wno-empty-body;-Wno-unused-but-set-variable;-Wno-unused-variable")
endif()

# Android: los assets del APK solo se pueden leer con SDL_RWops (BGD2 lo activaba con __ANDROID__)
option(BGDCORE_FILE_SDL_RWOPS "Fichero normal sobre SDL_RWops en vez de stdio (Android)" OFF)
if((ANDROID OR BGDCORE_FILE_SDL_RWOPS) AND BGC_WITH_SDL2)
    target_compile_definitions(bgdcore PRIVATE BGC_FILE_USE_SDL_RWOPS)
endif()

# dirs.c usa opendir() en Android, Switch y PS3 (como el CMakeLists raiz de BGD2)
if(ANDROID OR NINTENDO_SWITCH OR PS3_PPU OR PS4)
    target_compile_definitions(bgdcore PRIVATE USE_OPENDIR)
endif()
if(PS3_PPU)
    target_compile_definitions(bgdcore PRIVATE PS3_PPU=1)
endif()

# gfx es el port de libbggfx de BGD2: heredado, con avisos que no se han tocado (sin -Werror); se compila en gnu99.
if(BGC_WITH_GFX)
    foreach(_f ${_bgc_gfx_sources})
        set_source_files_properties(${_f} PROPERTIES COMPILE_FLAGS "-std=gnu99 -Wno-unused -Wno-sign-compare -Wno-pedantic")
    endforeach()
    if(BGC_WITH_VIDEO)
        set_source_files_properties("${BGC_THEORAPLAY_DIR}/theoraplay.c" PROPERTIES COMPILE_FLAGS "-std=gnu99 -w -DNDEBUG")   # codigo de terceros; sus assert(0) abortarian con ficheros no admitidos
    endif()
endif()

# C99 estricto: tiene que compilar con las toolchains de consola (PS3, Switch...).
set_target_properties(bgdcore PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    C_VISIBILITY_PRESET hidden
    POSITION_INDEPENDENT_CODE ON
)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bgdcore PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

if(BGDCORE_SANITIZE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    set(_san -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_compile_options(bgdcore PUBLIC ${_san})
    target_link_libraries(bgdcore PUBLIC ${_san})
endif()

set(BGC_GENERATED_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/include")   # config.h, para los tests que compilan fuentes sueltas

if(BGDCORE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
if(BGDCORE_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BGDCORE_STANDALONE)
    include(GNUInstallDirs)
    install(TARGETS bgdcore
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(DIRECTORY include/bgdcore DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} PATTERN "config.h.in" EXCLUDE)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/include/bgdcore/config.h" "${CMAKE_CURRENT_BINARY_DIR}/include/bgdcore/deps.cmake" DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/bgdcore)

    # bgdcore.pc: lo que un programa externo necesita para compilar y enlazar contra la libreria instalada
    set(_pc_cflags "-I\${includedir}")
    if(_bgc_type STREQUAL "STATIC")
        string(APPEND _pc_cflags " -DBGC_STATIC")
    endif()
    set(_pc_libs "-L\${libdir} -lbgd3core")
    set(_pc_deps ${BGC_VIDEO_LIBS} ${BGC_NET_LIBS} ${BGC_GPU_LIBS} ${BGC_IMAGE_LIBS} ${BGC_MIXER_LIBS} ${BGC_SDL2_LIBS} ${BGC_GL_LIBS} ${ZLIB_LIBRARIES})
    if(BGC_HAVE_LIBM AND NOT WIN32)
        list(APPEND _pc_deps m)
    endif()
    foreach(_l ${_pc_deps})
        if(_l MATCHES "^-" OR IS_ABSOLUTE "${_l}")
            string(APPEND _pc_libs " ${_l}")
        else()
            string(APPEND _pc_libs " -l${_l}")
        endif()
    endforeach()
    # sdl-gpu del repo (fuera de las rutas del sistema): rpath para que el programa lo encuentre al ejecutarse
    if(UNIX AND NOT APPLE AND NOT ANDROID AND BGC_GPU_LIBS AND IS_ABSOLUTE "${BGC_GPU_LIBS}")
        get_filename_component(_gpu_dir "${BGC_GPU_LIBS}" DIRECTORY)
        if(NOT _gpu_dir MATCHES "^/usr/lib")
            string(APPEND _pc_libs " -Wl,-rpath,${_gpu_dir}")
        endif()
    endif()
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/bgdcore.pc"
"prefix=${CMAKE_INSTALL_PREFIX}
includedir=\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}
libdir=\${prefix}/${CMAKE_INSTALL_LIBDIR}

Name: bgdcore
Description: BennuGD 3 core library
Version: 3.0.0
Cflags: ${_pc_cflags}
Libs: ${_pc_libs}
")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/bgdcore.pc" DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
endif()

# Android: ademas de la compartida (la usa bgd3i), una estatica para que el juego compilado desde C la lleve DENTRO de
# libmain.so: un .so suelto (anuncios, recompensas, compras) se podria sustituir por otro dentro del APK.
if(ANDROID AND _bgc_type STREQUAL "SHARED")
    add_library(bgdcore_static STATIC ${_bgc_sources})
    foreach(p COMPILE_DEFINITIONS COMPILE_OPTIONS INCLUDE_DIRECTORIES LINK_LIBRARIES)
        get_target_property(v bgdcore ${p})
        if(v)
            set_property(TARGET bgdcore_static PROPERTY ${p} "${v}")
        endif()
    endforeach()
    target_compile_definitions(bgdcore_static PRIVATE BGC_STATIC)
    set_target_properties(bgdcore_static PROPERTIES OUTPUT_NAME bgd3core_static)
    # lo que el juego tiene que enlazar ademas
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/android-static.cmake"
         CONTENT "set(BGDN_ANDROID_CORE_LIBS \"$<TARGET_PROPERTY:bgdcore,LINK_LIBRARIES>\")\n")
endif()
