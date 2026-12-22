# What the CMake builds of LS3DF and of LS3DRF (in the game's repository) share.

# engine_sources(variable EXCLUDE folder/...): the .cpp files of src/ outside the named folders of it.
function(engine_sources variable)
  cmake_parse_arguments(ARG "" "" "EXCLUDE" ${ARGN})
  file(GLOB_RECURSE sources RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/src" CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
  foreach(folder ${ARG_EXCLUDE})
    list(FILTER sources EXCLUDE REGEX "^${folder}")
  endforeach()
  if(NOT WIN32)
    # The engine's start-up object must initialise after every other global: ELF's .init_array (and Mach-O's) runs in
    # link order, so it goes last. (MSVC has init_seg.)
    list(REMOVE_ITEM sources core/engine.cpp)
    list(APPEND sources core/engine.cpp)
  endif()
  list(TRANSFORM sources PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/src/")
  set(${variable} ${sources} PARENT_SCOPE)
endfunction()

# engine_import_library(variable name): the import library of a DLL the engine imports, from lib/<name>.def.
function(engine_import_library variable name)
  set(def "${CMAKE_CURRENT_SOURCE_DIR}/lib/${name}.def")
  set(lib "${CMAKE_CURRENT_BINARY_DIR}/${name}_import.lib")
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    # MSVC's lib.exe cannot keep the leading underscore of decorated __stdcall export names ("_BinkOpen@8"); dlltool can.
    # (LLVM's first: some versions of binutils' write libraries that MSVC's link cannot resolve.)
    find_program(DLLTOOL NAMES llvm-dlltool dlltool
                 HINTS "$ENV{ProgramFiles}/LLVM/bin" "$ENV{VCINSTALLDIR}/Tools/Llvm/x64/bin" "$ENV{VCINSTALLDIR}/Tools/Llvm/bin"
                       C:/msys64/mingw32/bin C:/mingw32/bin C:/nim-2.2.6/dist/mingw32/bin
                 DOC "llvm-dlltool, or MinGW's dlltool")
    if(NOT DLLTOOL)
      message(FATAL_ERROR "No dlltool found: install LLVM (llvm-dlltool) or MinGW, or set DLLTOOL to its path.")
    endif()
    add_custom_command(OUTPUT "${lib}" DEPENDS "${def}" COMMAND "${DLLTOOL}" -m i386 -d "${def}" -l "${lib}" VERBATIM)
  else()
    # x64 has no decorated __stdcall names: "dtaOpen@8 == _dtaOpen@8" is plain dtaOpen.
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${def}")
    file(READ "${def}" text)
    string(REGEX REPLACE "([A-Za-z0-9_]+)@[0-9]+ == _[A-Za-z0-9_]+@[0-9]+" "\\1" text "${text}")
    set(def "${CMAKE_CURRENT_BINARY_DIR}/${name}_import.def")
    file(CONFIGURE OUTPUT "${def}" CONTENT "${text}" @ONLY)
    add_custom_command(OUTPUT "${lib}" DEPENDS "${def}"
                       COMMAND "${CMAKE_AR}" /nologo /machine:X64 "/def:${def}" "/out:${lib}" VERBATIM)
  endif()
  set(${variable} "${lib}" PARENT_SCOPE)
endfunction()

# engine_library(target file_name DEF exports.def SOURCES ... IMPORTS name... LIBS system.lib...): the engine's DLL or
# shared library, with the flags both engines have. (IMPORTS, LIBS and DEF are for Windows.)
function(engine_library target file_name)
  cmake_parse_arguments(ARG "" "DEF" "SOURCES;IMPORTS;LIBS" ${ARGN})
  # (The objects on their own: x64's export file is made from them before the link.)
  add_library(${target}_objects OBJECT ${ARG_SOURCES})
  set_target_properties(${target}_objects PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
                        POSITION_INDEPENDENT_CODE ON MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  target_include_directories(${target}_objects PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
  target_compile_definitions(${target}_objects PRIVATE LS3D_API= $<IF:$<CONFIG:Debug>,$<$<BOOL:${MSVC}>:_DEBUG>,NDEBUG>)

  add_library(${target} SHARED $<TARGET_OBJECTS:${target}_objects>)
  # (BUILD_WITH_INSTALL_RPATH: no run-time path to this build folder in the library; the executable has the one that counts.)
  set_target_properties(${target} PROPERTIES OUTPUT_NAME ${file_name} LINKER_LANGUAGE CXX BUILD_WITH_INSTALL_RPATH ON)

  if(MSVC)
    target_compile_definitions(${target}_objects PRIVATE _CRT_SECURE_NO_WARNINGS WIN32_LEAN_AND_MEAN NOMINMAX)
    # (/wd4100: the interfaces' methods have unreferenced parameters.)
    target_compile_options(${target}_objects PRIVATE /EHsc /W4 /permissive- /Zi $<IF:$<CONFIG:Debug>,/Od,/O2> /wd4100)
    set(def "${ARG_DEF}")
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
      # The exports by the names x64 gives them, looked up in the objects.
      find_package(Python3 REQUIRED COMPONENTS Interpreter)
      set(script "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../tools/exports_x64.py")
      set(def "${CMAKE_CURRENT_BINARY_DIR}/${target}_x64.def")
      set(objects "${CMAKE_CURRENT_BINARY_DIR}/${target}_objects.txt")
      file(GENERATE OUTPUT "${objects}" CONTENT "$<JOIN:$<TARGET_OBJECTS:${target}_objects>,\n>\n")
      add_custom_command(OUTPUT "${def}" DEPENDS "${ARG_DEF}" "${script}" "${objects}" $<TARGET_OBJECTS:${target}_objects>
                         COMMAND Python3::Interpreter "${script}" "${ARG_DEF}" "${objects}" "${def}" VERBATIM)
      add_custom_target(${target}_exports DEPENDS "${def}")
      add_dependencies(${target} ${target}_exports)
    endif()
    set_property(TARGET ${target} PROPERTY LINK_DEPENDS "${def}")
    target_link_options(${target} PRIVATE /DEBUG /INCREMENTAL:NO /MANIFEST:NO "/DEF:${def}")
    target_link_libraries(${target} PRIVATE ${ARG_LIBS})
    foreach(name ${ARG_IMPORTS})
      engine_import_library(lib ${name})
      target_sources(${target} PRIVATE "${lib}")
      target_link_libraries(${target} PRIVATE "${lib}")
    endforeach()
  else()
    # -fno-strict-aliasing: the port reads floats' bits through other types, as the original's code did; MSVC never
    # optimises on aliasing. -Wno-invalid-offsetof: the layout checks take offsetof of classes with virtual tables.
    # -Wno-delete-non-virtual-dtor: the engine's classes keep the original's virtual tables, without a virtual
    # destructor, and are deleted as what they are.
    target_compile_options(${target}_objects PRIVATE -g $<IF:$<CONFIG:Debug>,-O0,-O2> -fno-strict-aliasing -Wall -Wextra
                           -Wno-unused-parameter -Wno-invalid-offsetof -Wno-delete-non-virtual-dtor)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND TARGET rw_data)
      target_link_options(${target} PRIVATE -Wl,--no-undefined)
    endif()
    if(TARGET rw_data)
      target_link_libraries(${target} PRIVATE rw_data)
    endif()
  endif()
endfunction()
