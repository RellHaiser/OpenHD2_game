# LS3DF.dll (libls3df.so, .dylib): the LS3D engine. Builds on its own, or as part of the game's repository. The
# target ls3df_tests builds tests/ (32-bit MSVC only: README.md, "Tests"); tools/check.py checks the sources.
#
# SDL3_DIR, OPENAL_DIR and FFMPEG_DIR name the folders whose include/ has those libraries' headers (docs/platform.md,
# docs/sound_device.md, docs/video_device.md); the engine loads the libraries at run time. With STATIC_LIBS_DIR, SDL3 and
# Vorbis are inside the engine instead: the release packages' 64-bit builds (tools/build/static_libs.py makes the folder).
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

set(STATIC_LIBS_DIR "" CACHE PATH "The folder tools/build/static_libs.py made: SDL3 and Vorbis are linked into the engine")
set(sdl3_include "${SDL3_DIR}/include")
if(STATIC_LIBS_DIR)
  if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "LS3DF: STATIC_LIBS_DIR is for 64-bit builds; the 32-bit Windows one loads SDL3.dll and the game's vorbisfile.dll.")
  endif()
  # (NAMES: a package of its own name, as SDL3_DIR is the headers' folder here and find_package's own variable for SDL3.)
  find_package(StaticSDL3 NAMES SDL3 CONFIG REQUIRED PATHS "${STATIC_LIBS_DIR}" NO_DEFAULT_PATH)
  find_package(Ogg CONFIG REQUIRED PATHS "${STATIC_LIBS_DIR}" NO_DEFAULT_PATH)
  find_package(Vorbis CONFIG REQUIRED PATHS "${STATIC_LIBS_DIR}" NO_DEFAULT_PATH)
  get_target_property(sdl3_include SDL3::Headers INTERFACE_INCLUDE_DIRECTORIES)
  set(vorbis_import "")
else()
  set(vorbis_import vorbisfile)
endif()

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
     "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/sdlgpu/spirv/*" "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/sdlgpu/msl/*")
add_custom_command(OUTPUT "${generated}/sdlgpu_shaders.h" DEPENDS tools/shaders.py ${shaders}
                   COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/shaders.py" "${generated}" VERBATIM)

engine_library(ls3df LS3DF DEF "${CMAKE_CURRENT_SOURCE_DIR}/ls3df.def" SOURCES ${sources}
               IMPORTS ${imports} rw_data ${vorbis_import}
               LIBS kernel32.lib user32.lib gdi32.lib ole32.lib winmm.lib version.lib advapi32.lib dinput8.lib dxguid.lib
                    dsound.lib strmiids.lib)
target_sources(ls3df_objects PRIVATE "${generated}/sdlgpu_shaders.h")
target_include_directories(ls3df_objects PRIVATE "${generated}" ${sdl3_include} "${OPENAL_DIR}/include"
                           "${FFMPEG_DIR}/include")

if(STATIC_LIBS_DIR)
  target_compile_definitions(ls3df_objects PRIVATE LS3D_STATIC_SDL3 VORBISFILE_API=)
  target_link_libraries(ls3df PRIVATE SDL3::SDL3-static Vorbis::vorbisfile)
  if(NOT WIN32 AND NOT APPLE)
    # Their functions are the engine's alone: exported, they would take the place of the ones that the system's libraries
    # (its sound's, for example) load. (Windows and macOS keep them apart by themselves.)
    target_link_options(ls3df PRIVATE -Wl,--exclude-libs,ALL)
  endif()
endif()

if(NOT WIN32)
  set_target_properties(ls3df PROPERTIES OUTPUT_NAME ls3df)
  # MSVC x86's char, overflow and float behaviour.
  target_compile_options(ls3df_objects PRIVATE -fsigned-char -fwrapv -ffp-contract=off)
  if(NOT STATIC_LIBS_DIR)
    find_library(VORBISFILE_LIBRARY vorbisfile DOC "libvorbisfile")
    if(NOT VORBISFILE_LIBRARY)
      message(FATAL_ERROR "LS3DF: libvorbisfile not found (libvorbis-dev on Debian and Ubuntu, libvorbis on FreeBSD and "
                          "Homebrew).")
    endif()
    target_link_libraries(ls3df PRIVATE "${VORBISFILE_LIBRARY}")
  endif()
  target_link_libraries(ls3df PRIVATE pthread ${CMAKE_DL_LIBS})
endif()

# The DLLs the engine loads at run time, taken from the same folders when they have them (engine_headers.sh's have not),
# beside the engine and its tests.
if(WIN32)
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(arch x86)
  else()
    set(arch x64)
    # (The game's vorbisfile.dll, ogg.dll and vorbis.dll are 32-bit.)
    set(VORBIS_DIR "$ENV{VORBIS_DIR}" CACHE PATH "The folder whose bin/ has the x64 vorbisfile.dll, vorbis.dll and ogg.dll")
    if(NOT VORBIS_DIR)
      set(VORBIS_DIR "${CMAKE_SOURCE_DIR}/../deps/vorbis-x64")
    endif()
  endif()
  set(dlls "")
  # (An x64 build may compile against the x86 folders' headers, whose DLLs it cannot load.)
  if(arch STREQUAL "x86" OR "${SDL3_DIR};${OPENAL_DIR};${FFMPEG_DIR};" MATCHES "^([^;]*-x64[/\\]?;)+$")
    file(GLOB dlls "${SDL3_DIR}/bin/SDL3.dll" "${SDL3_DIR}/lib/${arch}/SDL3.dll" "${OPENAL_DIR}/bin/OpenAL32.dll"
         "${OPENAL_DIR}/bin/Win32/soft_oal.dll" "${FFMPEG_DIR}/bin/avutil-59.dll" "${FFMPEG_DIR}/bin/avcodec-61.dll"
         "${FFMPEG_DIR}/bin/avformat-61.dll" "${FFMPEG_DIR}/bin/swscale-8.dll" "${FFMPEG_DIR}/bin/swresample-5.dll")
    if(arch STREQUAL "x64")
      file(GLOB vorbis "${VORBIS_DIR}/bin/ogg.dll" "${VORBIS_DIR}/bin/vorbis.dll" "${VORBIS_DIR}/bin/vorbisfile.dll")
      list(APPEND dlls ${vorbis})
    endif()
    if(STATIC_LIBS_DIR)
      list(FILTER dlls EXCLUDE REGEX "/(SDL3|ogg|vorbis|vorbisfile)[.]dll$")
    endif()
  endif()
  set(copied "")
  foreach(dll ${dlls})
    get_filename_component(name "${dll}" NAME)
    if(name STREQUAL "OpenAL32.dll")
      set(name soft_oal.dll)      # (the name the engine loads it by)
    endif()
    if(NOT "$<TARGET_FILE_DIR:ls3df>/${name}" IN_LIST copied)
      list(APPEND copied "$<TARGET_FILE_DIR:ls3df>/${name}")
      add_custom_command(TARGET ls3df POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${dll}"
                         "$<TARGET_FILE_DIR:ls3df>/${name}" VERBATIM)
    endif()
  endforeach()
  set_target_properties(ls3df PROPERTIES RUNTIME_LIBRARIES "${copied}")
  engine_tests(ls3df FILES ${copied})
endif()
