# The game and the dedicated server: the same sources and flags, but for what hd2_executable's arguments say.

# The compiler flags of the game's sources.
function(hd2_compile_flags target)
  set_target_properties(${target} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
                        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS WIN32_LEAN_AND_MEAN NOMINMAX)
  if(MSVC)
    target_compile_options(${target} PRIVATE /EHsc /W3 /permissive- /Zc:__cplusplus /Z7 /Oy-)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      target_compile_options(${target} PRIVATE /arch:IA32)       # x87 floats: the game's math depends on them
    endif()
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
      # clang-cl. Signed overflow wraps and null checks stay, as with MSVC. (Like MSVC it never optimises on aliasing.)
      # i686: /arch:IA32 alone is an i386, without the instructions atomics need.
      target_compile_options(${target} PRIVATE -fwrapv -fno-delete-null-pointer-checks -Wno-invalid-offsetof
                             -Wno-inconsistent-missing-override)
      if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        target_compile_options(${target} PRIVATE /clang:-march=i686)
      endif()
    endif()
    # (Debug's checked iterators change sizes, which the layout assertions see: off.)
    target_compile_options(${target} PRIVATE $<IF:$<CONFIG:Debug>,/Od;/RTC1;/D_ITERATOR_DEBUG_LEVEL=0,/O2;/GS->)
  else()
    # -fno-strict-aliasing: the port reads floats' bits through other types, as the original did; MSVC never optimises
    # on aliasing. -fsigned-char: ARM Linux makes char unsigned. -ffp-contract=off: GCC on arm64 would fuse
    # multiply-adds and change results. -fwrapv: the original relies on signed wrap-around in places.
    target_compile_options(${target} PRIVATE -g $<IF:$<CONFIG:Debug>,-O0,-O2> -fno-strict-aliasing -fsigned-char
                           -ffp-contract=off -fwrapv -Wall -Wno-unknown-pragmas -Wno-invalid-offsetof)
  endif()
endfunction()

# hd2_executable(target file_name ENGINE ls3df|ls3drf [TITLE "string 3 of the exe"] SOURCES ...)
function(hd2_executable target file_name)
  cmake_parse_arguments(ARG "" "ENGINE;TITLE" "SOURCES" ${ARGN})
  # (The objects link in the order of their file names, whatever their folders: the scripts' order.)
  list(SORT ARG_SOURCES COMPARE FILE_BASENAME CASE SENSITIVE)
  add_executable(${target} ${ARG_SOURCES})
  hd2_compile_flags(${target})
  set_target_properties(${target} PROPERTIES OUTPUT_NAME ${file_name})
  target_link_libraries(${target} PRIVATE ${ARG_ENGINE} rw_data)

  if(MSVC)
    # The icon (the port's own, not the original game's) and the title.
    set(icon "${PROJECT_SOURCE_DIR}/src/resources/hd2.ico")
    set(rc "1 ICON \"${icon}\"\n")
    if(ARG_TITLE)
      string(APPEND rc "STRINGTABLE\nBEGIN\n    3 \"${ARG_TITLE}\"\nEND\n")
    endif()
    file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${file_name}.rc" CONTENT "${rc}" @ONLY)
    set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/${file_name}.rc" PROPERTIES OBJECT_DEPENDS "${icon}")
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/${file_name}.rc")

    # /MANIFEST:NO: CMake would embed a manifest, and Windows treats an executable with one differently (it stops
    # redirecting what it writes to a protected folder).
    set(link /DEBUG:FULL /INCREMENTAL:NO /DYNAMICBASE:NO /NXCOMPAT:NO /MANIFEST:NO /STACK:0x100000
        "/MAP:$<TARGET_FILE_DIR:${target}>/${file_name}.map")
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      # 5.01: it runs on Windows XP. No SafeSEH table: not every object has one.
      list(APPEND link /SUBSYSTEM:WINDOWS,5.01 /SAFESEH:NO)
    else()
      list(APPEND link /SUBSYSTEM:WINDOWS)
    endif()
    if(HD2_LARGE_ADDRESS_AWARE)
      list(APPEND link /LARGEADDRESSAWARE)
    else()
      list(APPEND link /LARGEADDRESSAWARE:NO)
    endif()
    target_link_options(${target} PRIVATE ${link})
    target_link_libraries(${target} PRIVATE kernel32.lib advapi32.lib gdi32.lib imagehlp.lib mpr.lib ole32.lib
                          oleaut32.lib user32.lib winmm.lib wsock32.lib shell32.lib)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
      target_link_libraries(${target} PRIVATE winhttp.lib)          # the update check (common/https_get.cpp)
    endif()
  else()
    # The engine and rw_data are found beside the executable, as the DLLs are on Windows.
    set_target_properties(${target} PROPERTIES BUILD_WITH_INSTALL_RPATH ON
                          INSTALL_RPATH "$<IF:$<BOOL:${APPLE}>,@executable_path,$ORIGIN>")
    if(NOT APPLE)
      target_link_options(${target} PRIVATE -pthread)
    endif()
  endif()
endfunction()
