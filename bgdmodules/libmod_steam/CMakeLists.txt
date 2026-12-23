project(mod_steam)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/${TARGET}/bin/")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/${TARGET}/bin/")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/${TARGET}/bin/")

set(CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake/Modules)

find_package(SDL2 REQUIRED)

add_definitions(${EXTRA_CFLAGS})

include_directories(${SDL2_INCLUDE_DIR} ${SDL2_INCLUDE_DIRS} ${CMAKE_SOURCE_DIR}/bgdapps/include ${CMAKE_SOURCE_DIR}/bgdapps/bgdrtm ${CMAKE_SOURCE_DIR}/bgdmodules/libmod_steam  ${INCLUDE_DIRECTORIES})

file(GLOB SOURCES_LIBMOD_IAP
     "${CMAKE_SOURCE_DIR}/bgdmodules/libmod_steam/*.c"
     )

add_library(mod_steam ${LIBRARY_BUILD_TYPE} ${SOURCES_LIBMOD_IAP})

target_link_libraries(mod_steam ${SDL2_LIBRARY} ${SDL2_LIBRARIES} -L${CMAKE_SOURCE_DIR}/bin bgdrtm)
