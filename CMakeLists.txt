cmake_minimum_required(VERSION 3.5)
project(bennugd2)

option(BUILD_TARGET "Select the build target: compiler, interpreter, tools, or all" "all")

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/Modules)

if(${PS3_PPU})
    set(PS3_PPU 1)
    add_definitions(-DPS3_PPU=1)
    include_directories(${CMAKE_INCLUDE_DIRECTORIES} $ENV{PS3DEV}/ppu/include/ $ENV{PS3DEV}/portlibs/ppu/include $ENV{PSL1GHT}/ppu/include)
endif()

if(NINTENDO_SWITCH OR ANDROID)
    add_definitions(-DUSE_OPENDIR)
endif()

# strip
if(NOT CMAKE_BUILD_TYPE MATCHES "^(RelWithDebInfo|Debug)$")
    if (CMAKE_COMPILER_IS_GNUCC)
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s")
    endif()
endif()

# Runtime error ERR_NULL_POINTER on a null pointer access (bgd3i and bgd3c -t c). Partial: see docs/bgd3/ONERROR.md
option(BGD3_NULL_CHECK "Runtime error on null pointer access" ON)
if(BGD3_NULL_CHECK)
    add_compile_definitions(BGD3_NULL_CHECK=1)
endif()

# BGD3: libbgdcore (motor de bajo nivel, C99). La capa BGD (bgdrtm y modulos) se construye sobre ella: fase 5.
# Mismo backend de render que el resto: build.sh lo indica en EXTRA_CFLAGS (-DUSE_SDL2=1 / -DUSE_SDL2_GPU=1).
if(EXTRA_CFLAGS MATCHES "USE_SDL2_GPU")
    set(BGDCORE_GFX_BACKEND SDL_GPU CACHE STRING "backend de render de bgdcore" FORCE)
elseif(EXTRA_CFLAGS MATCHES "USE_SDL2=1")
    set(BGDCORE_GFX_BACKEND SDL_RENDERER CACHE STRING "backend de render de bgdcore" FORCE)
endif()
add_subdirectory(bgdcore)

# MinGW: ld solo exporta automaticamente todos los simbolos de una DLL si ninguno lleva __declspec(dllexport). Los modulos
# exportan sus tablas (<modulo>_functions_exports...) sin dllexport y, al anadir `bgd_abi` (BGD_ABI_DECL), dejaban de
# exportarse. bgdcore no se ve afectado (esta bandera se aplica solo a los directorios anadidos a continuacion).
if(MINGW OR (WIN32 AND CMAKE_C_COMPILER_ID STREQUAL "GNU"))
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,--export-all-symbols")
endif()

# core
add_subdirectory(bgdapps/bgdrtm)
set_target_properties(bgdrtm PROPERTIES OUTPUT_NAME bgd3rtm)

string(FIND ${BUILD_TARGET} "compiler" BUILD_COMPILER)
string(FIND ${BUILD_TARGET} "interpreter" BUILD_INTERPRETER)
string(FIND ${BUILD_TARGET} "tools" BUILD_TOOLS)
string(FIND ${BUILD_TARGET} "all" BUILD_ALL)

if (NOT BUILD_COMPILER EQUAL -1 OR NOT BUILD_ALL EQUAL -1 OR "${BUILD_TARGET}" STREQUAL "OFF")
    add_subdirectory(bgdapps/bgdc)
endif ()

if (NOT BUILD_INTERPRETER EQUAL -1 OR NOT BUILD_ALL EQUAL -1 OR "${BUILD_TARGET}" STREQUAL "OFF")
    add_subdirectory(bgdapps/bgdi)
endif ()

# tools
if (NOT BUILD_TOOLS EQUAL -1 OR NOT BUILD_ALL EQUAL -1 OR "${BUILD_TARGET}" STREQUAL "OFF")
    add_subdirectory(tools/moddesc)
endif ()

# modules
set(MODULES_DIR bgdmodules)
file(GLOB MODULES_LIST "${MODULES_DIR}/lib*")

# Los modulos propios van juntos en libbgdmod: se compilan como objetos (cada uno con sus definiciones) y se enlazan en
# bgdmodules/unified. En las compilaciones estaticas (consolas) siguen como librerias separadas. ads e iap son externas.
option(BGD_UNIFIED_MODULES "reunir los modulos propios en libbgdmod" ON)
set(BGD_UNIFIED_TARGETS mod_debug mod_gfx mod_input mod_misc mod_net mod_sound)
if(LIBRARY_BUILD_TYPE STREQUAL "STATIC")
    set(BGD_UNIFIED_MODULES OFF)
endif()
# En Windows los simbolos de un modulo usados por otro (p. ej. hotkey_add de mod_input en mod_debug) NO pueden declararse
# dllimport cuando ambos acaban en la misma DLL (libbgdmod): los .h usan BGD_UNIFIED_MODULES para distinguirlo.
if(BGD_UNIFIED_MODULES)
    add_compile_definitions(BGD_UNIFIED_MODULES=1)
endif()

foreach(MODULE ${MODULES_LIST})
    if(IS_DIRECTORY "${MODULE}")
        get_filename_component(_dir ${MODULE} NAME)
        string(REGEX REPLACE "^lib" "" _target ${_dir})
        list(FIND BGD_UNIFIED_TARGETS ${_target} _unified)
        if(BGD_UNIFIED_MODULES AND NOT _unified EQUAL -1)
            set(_build_type ${LIBRARY_BUILD_TYPE})
            set(LIBRARY_BUILD_TYPE OBJECT)
            set(CMAKE_POSITION_INDEPENDENT_CODE ON)
            add_subdirectory(${MODULE})
            set(LIBRARY_BUILD_TYPE ${_build_type})
            unset(CMAKE_POSITION_INDEPENDENT_CODE)
        else()
            add_subdirectory(${MODULE})
        endif()
    endif()
endforeach()

if(BGD_UNIFIED_MODULES)
    add_subdirectory(bgdmodules/unified)
endif()

# Nombres de salida de BGD3, para no chocar con BGD2. Los nombres de target y el `import` de los programas no cambian.
foreach(_t bgdc:bgd3c bgdi:bgd3i bgdmod:bgd3mod)
    string(REPLACE ":" ";" _p ${_t})
    list(GET _p 0 _target)
    list(GET _p 1 _name)
    if(TARGET ${_target})
        set_target_properties(${_target} PROPERTIES OUTPUT_NAME ${_name})
    endif()
endforeach()
foreach(MODULE ${MODULES_LIST})
    get_filename_component(_n ${MODULE} NAME)
    string(REGEX REPLACE "^libmod_" "mod_" _target ${_n})
    if(_target MATCHES "^mod_" AND TARGET ${_target})
        string(REGEX REPLACE "^mod_" "mod3_" _name ${_target})
        set_target_properties(${_target} PROPERTIES OUTPUT_NAME ${_name})
    endif()
endforeach()

# bgd3: lanzador (`bgd3 build` / `bgd3 run`), solo en escritorio
if(TARGET bgdc AND NOT ANDROID AND NOT PS3_PPU AND NOT NINTENDO_SWITCH AND NOT CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    add_executable(bgd3 bgdapps/bgd3/main.c)
    set_target_properties(bgd3 PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/${TARGET}/bin/")
endif()
