# LS3DF.dll (libls3df.so, .dylib): the LS3D engine. Builds on its own, or as part of the game's repository. The tests and
# the source checks are build.py's.
#
# SDL3_DIR, OPENAL_DIR and FFMPEG_DIR name the folders whose include/ has those libraries' headers (docs/platform.md,
# docs/sound_device.md, docs/video_device.md); the engine loads the libraries at run time.
cmake_minimum_required(VERSION 3.21)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
project(LS3DF LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  # Leaves out the flags CMake adds by itself.
  foreach(config DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set(CMAKE_CXX_FLAGS_${config} "")
    set(CMAKE_SHARED_LINKER_FLAGS_${config} "")
  endforeach()
  if(MSVC)
    string(REPLACE "/DWIN32 /D_WINDOWS" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    string(REPLACE "/EHsc" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    set(CMAKE_CXX_STANDARD_LIBRARIES "")
  endif()
endif()

include(cmake/Engine.cmake)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

foreach(name SDL3 OPENAL FFMPEG)
  set(${name}_DIR "$ENV{${name}_DIR}" CACHE PATH "The folder whose include/ has ${name}'s headers")
endforeach()
foreach(header "${SDL3_DIR}/include/SDL3/SDL.h" "${OPENAL_DIR}/include/AL/alext.h" "${FFMPEG_DIR}/include/libavformat/avformat.h")
  if(NOT EXISTS "${header}")
    message(FATAL_ERROR "LS3DF: ${header} not found: set SDL3_DIR, OPENAL_DIR and FFMPEG_DIR (see ls3df/CMakeLists.txt).")
  endif()
endforeach()

# The backends of the 32-bit Windows build only: Direct3D 8, DirectSound with EAX, DirectInput, and Bink with DirectShow.
set(reference_only gfx/d3d8/ audio/dsound/ input/dinput/ video/win32/ dshow/)
if(NOT WIN32)
  engine_sources(sources EXCLUDE platform/win32/ ${reference_only})
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
  # (platform/std: the portable builds' threads and locks; this one has Windows', which its DirectSound backend needs.)
  engine_sources(sources EXCLUDE platform/posix/ platform/std/)
  set(imports binkw32 d3d8)
else()
  engine_sources(sources EXCLUDE platform/posix/ ${reference_only})
endif()

# The SDL_GPU backend's shaders, compiled when dxc is found.
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(GLOB shaders CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/sdlgpu/shaders/*"
     "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/sdlgpu/spirv/*")
add_custom_command(OUTPUT "${generated}/sdlgpu_shaders.h" DEPENDS tools/shaders.py ${shaders}
                   COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/shaders.py" "${generated}" VERBATIM)

engine_library(ls3df LS3DF DEF "${CMAKE_CURRENT_SOURCE_DIR}/ls3df.def" SOURCES ${sources}
               IMPORTS ${imports} rw_data vorbisfile
               LIBS kernel32.lib user32.lib gdi32.lib ole32.lib winmm.lib version.lib advapi32.lib dinput8.lib dxguid.lib
                    dsound.lib strmiids.lib)
target_sources(ls3df_objects PRIVATE "${generated}/sdlgpu_shaders.h")
target_include_directories(ls3df_objects PRIVATE "${generated}" "${SDL3_DIR}/include" "${OPENAL_DIR}/include"
                           "${FFMPEG_DIR}/include")

if(NOT WIN32)
  set_target_properties(ls3df PROPERTIES OUTPUT_NAME ls3df)
  # MSVC x86's char, overflow and float behaviour.
  target_compile_options(ls3df_objects PRIVATE -fsigned-char -fwrapv -ffp-contract=off)
  find_library(VORBISFILE_LIBRARY vorbisfile DOC "libvorbisfile")
  if(NOT VORBISFILE_LIBRARY)
    message(FATAL_ERROR "LS3DF: libvorbisfile not found (libvorbis-dev on Debian and Ubuntu, libvorbis on FreeBSD and "
                        "Homebrew).")
  endif()
  target_link_libraries(ls3df PRIVATE "${VORBISFILE_LIBRARY}" pthread ${CMAKE_DL_LIBS})
endif()
