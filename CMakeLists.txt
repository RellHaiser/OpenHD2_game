# The game, the dedicated server, their engines (LS3DF, LS3DRF) and rw_data. How to use it: tools/build/README.md.
#
#   cmake --preset linux && cmake --build --preset linux        (the presets: cmake --list-presets)
#
# Everything is built into build/<preset>/bin. The flags are the build scripts' (tools/build/targets.json, ls3df/build.py,
# ls3drf/build.py): the 32-bit MSVC build is the reference, whose code must not change.
cmake_minimum_required(VERSION 3.21)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Release, or Debug (no optimisation, MSVC's checked runtime)" FORCE)
endif()

project(OpenHD2 LANGUAGES CXX)
include(cmake/PlainFlags.cmake)
include(cmake/Executable.cmake)

option(HD2_CLIENT "Build the game and its engine, LS3DF" ON)
option(HD2_SERVER "Build the dedicated server and its engine, LS3DRF" ON)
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

# The game's sources. src/tier1 is generated code that is not built.
file(GLOB_RECURSE game_sources RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS src/*.cpp)
list(FILTER game_sources EXCLUDE REGEX "^src/tier1/")

if(HD2_CLIENT)
  hd2_executable(game HD2_Port ENGINE ls3df TITLE "HIDDEN & DANGEROUS II" SOURCES ${game_sources})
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
