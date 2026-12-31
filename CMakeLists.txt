# The game, the dedicated server, their engines (LS3DF, LS3DRF) and rw_data. How to use it: tools/build/README.md.
#
#   cmake --preset linux && cmake --build --preset linux        (the presets: cmake --list-presets)
#
#   ctest --preset linux                                        (the tests that need no game files)
#   cmake --install build/linux --prefix DIR --component game   (into an installed game's folder; or server)
#
# Everything is built into build/<preset>/bin. The 32-bit MSVC build is the reference, whose code must not change
# (tools/build/README.md).
cmake_minimum_required(VERSION 3.21)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Release, or Debug (no optimisation, MSVC's checked runtime)" FORCE)
endif()

project(OpenHD2 LANGUAGES CXX)
include(cmake/PlainFlags.cmake)
include(cmake/Executable.cmake)

option(HD2_CLIENT "Build the game and its engine, LS3DF" ON)
option(HD2_SERVER "Build the dedicated server and its engine, LS3DRF" ON)
option(HD2_TESTS "Build the tests that need no game files (ctest runs them)" ON)
option(HD2_FETCH_HEADERS "Download the headers of SDL3, OpenAL Soft and FFmpeg when they are not found" ON)
option(HD2_COVERAGE "Record which functions of the game run (tools/debug/client_coverage.py)" OFF)
option(HD2_ASAN "Build the game with AddressSanitizer (MSVC)" OFF)
option(HD2_LARGE_ADDRESS_AWARE "Let the 32-bit Windows executables use up to 4 GB (the original's 2 GB otherwise)" ON)
set(HD2_POINTER_BITS "" CACHE STRING "Stop unless the compiler builds for this many bits (the Windows presets set it)")

math(EXPR bits "${CMAKE_SIZEOF_VOID_P} * 8")
if(HD2_POINTER_BITS AND NOT HD2_POINTER_BITS EQUAL bits)
  message(FATAL_ERROR "This compiler builds for ${bits} bits, not ${HD2_POINTER_BITS}: start from Visual Studio's "
                      "x86 or x64 Native Tools prompt to match the preset, and delete ${CMAKE_BINARY_DIR}.")
endif()

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  # (Never the system's folders: --prefix names the game's folder.)
  set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "" FORCE)
endif()

if(HD2_TESTS)
  enable_testing()
endif()
set(RW_DATA_TESTS ${HD2_TESTS})

# The executables and their libraries together, as they are beside each other in the game's folder.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

add_subdirectory(rw_data)
if(HD2_CLIENT)
  include(cmake/EngineHeaders.cmake)
  add_subdirectory(ls3df)
endif()
if(HD2_SERVER)
  add_subdirectory(ls3drf)
endif()

# The game's sources.
file(GLOB_RECURSE game_sources RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS src/*.cpp)
include(cmake/BuiltInFiles.cmake)

if(HD2_CLIENT)
  hd2_executable(game OpenHD2 ENGINE ls3df TITLE "HIDDEN & DANGEROUS II" SOURCES ${game_sources}
                 ${data_tables_source} ${port_texts_source})
  if(HD2_COVERAGE)
    target_compile_options(game PRIVATE $<IF:$<BOOL:${MSVC}>,/Gh,-finstrument-functions>)
    # (The recorder itself is not instrumented: a library of its own.)
    add_library(coverage OBJECT tools/build/penter.cpp)
    hd2_compile_flags(coverage)
    target_sources(game PRIVATE $<TARGET_OBJECTS:coverage>)
  endif()
  if(HD2_ASAN)
    if(NOT MSVC)
      message(FATAL_ERROR "HD2_ASAN: MSVC only")
    endif()
    target_compile_options(game PRIVATE /fsanitize=address)
  endif()
endif()
if(HD2_SERVER)
  add_subdirectory(hd2ds_sabresquadron)
endif()
add_subdirectory(tools/hd2mod)

if(HD2_TESTS)
  add_subdirectory(tools/tests)
endif()

# What a game's folder needs, each executable with the libraries it links.
function(hd2_install component)
  foreach(target ${ARGN})
    install(PROGRAMS $<TARGET_FILE:${target}> DESTINATION . COMPONENT ${component})
    if(MSVC)
      install(FILES $<TARGET_PDB_FILE:${target}> DESTINATION . COMPONENT ${component} OPTIONAL)
    endif()
  endforeach()
endfunction()
if(HD2_CLIENT)
  hd2_install(game game ls3df rw_data hd2mod)
  install(FILES ${data_table_files} DESTINATION Tables/OpenHD2 COMPONENT game)
  # (SDL3, OpenAL Soft and FFmpeg on Windows, when the build found them.)
  get_property(libraries TARGET ls3df PROPERTY RUNTIME_LIBRARIES)
  if(libraries)
    install(FILES ${libraries} DESTINATION . COMPONENT game)
  endif()
endif()
if(HD2_SERVER)
  hd2_install(server dedicated_server ls3drf rw_data hd2mod)
  install(FILES ${data_table_files} DESTINATION Tables/OpenHD2 COMPONENT server)
endif()
