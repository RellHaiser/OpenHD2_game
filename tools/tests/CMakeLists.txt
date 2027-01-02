# The tests of the port's own code that need no game files. Included by the repository's CMakeLists.txt (HD2_TESTS);
# ctest runs them, each in a folder of its own in build/<preset>/tests.

# port_test(name SOURCES ... [ARGS ...]): builds <name>.cpp with those files of src/ and runs it in its folder.
function(port_test name)
  cmake_parse_arguments(ARG "" "" "SOURCES;ARGS" ${ARGN})
  list(TRANSFORM ARG_SOURCES PREPEND "${PROJECT_SOURCE_DIR}/src/")
  add_executable(${name} ${name}.cpp ${ARG_SOURCES})
  set(folder "${CMAKE_BINARY_DIR}/tests/${name}")
  set_target_properties(${name} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
                        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" RUNTIME_OUTPUT_DIRECTORY "${folder}")
  target_include_directories(${name} PRIVATE "${PROJECT_SOURCE_DIR}/src")
  if(MSVC)
    target_compile_definitions(${name} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
    target_compile_options(${name} PRIVATE /EHsc /W4 /WX $<IF:$<CONFIG:Debug>,/Od,/O2>)
  else()
    target_compile_options(${name} PRIVATE -g -Wall -Wextra $<IF:$<CONFIG:Debug>,-O0,-O2>)
    target_link_options(${name} PRIVATE -pthread)
  endif()
  add_test(NAME ${name} COMMAND ${name} ${ARG_ARGS} WORKING_DIRECTORY "${folder}")
  set_tests_properties(${name} PROPERTIES TIMEOUT 300)
endfunction()

# The dedicated server's management protocol.
port_test(test_rpc SOURCES common/json.cpp net/rpc_protocol.cpp net/rpc_listener.cpp ARGS .)
target_compile_definitions(test_rpc PRIVATE HD2_DEDICATED)
if(WIN32)
  target_link_libraries(test_rpc PRIVATE ws2_32.lib)
endif()

# The main loop's clock and frame limit.
port_test(test_frame_clock)
# What is done once a frame, at more than 100 frames a second.
port_test(test_frame_steps)
# The HUD's shape on screens of every width.
port_test(test_hud_shape)

# The version: the branch's own build, then both.
port_test(test_version)
foreach(build 0 1)
  add_executable(test_version_${build} test_version.cpp)
  set_target_properties(test_version_${build} PROPERTIES
                        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests/test_version_${build}")
  target_include_directories(test_version_${build} PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_compile_definitions(test_version_${build} PRIVATE BUILD_112=${build} HD2_COMPAT_112=${build}
                             _CRT_SECURE_NO_WARNINGS)
  add_test(NAME test_version_${build} COMMAND test_version_${build})
endforeach()

# The levels of detail that cast in the detailed sun shadows.
port_test(test_shadow_levels)
target_include_directories(test_shadow_levels PRIVATE "${PROJECT_SOURCE_DIR}/ls3df/src")

# The faces that shadows and projectors fall on: many detailed meshes stay inside the buffers. (The game's flags, not the
# tests' warnings: it includes the engine's headers.)
port_test(test_proj_geometry)
set_property(TARGET test_proj_geometry PROPERTY COMPILE_OPTIONS)
hd2_compile_flags(test_proj_geometry)
target_sources(test_proj_geometry PRIVATE "${PROJECT_SOURCE_DIR}/ls3df/src/i3d/proj_geometry.cpp"
               "${PROJECT_SOURCE_DIR}/ls3df/src/math/math.cpp")
target_include_directories(test_proj_geometry PRIVATE "${PROJECT_SOURCE_DIR}/ls3df/src")
target_compile_definitions(test_proj_geometry PRIVATE LS3D_API=)

# An option that is as another when it is not set.
port_test(test_improved_options SOURCES game/improved_options.cpp)

# The settings store, the portable builds' (32-bit Windows calls the registry itself).
if(NOT WIN32 OR CMAKE_SIZEOF_VOID_P EQUAL 8)
  port_test(test_settings_store ARGS .)
  if(WIN32)
    target_link_libraries(test_settings_store PRIVATE advapi32.lib)
  endif()
endif()

# The update check: what it makes of the update file, and the file itself (tools/build/downloads.py).
if(NOT WIN32 OR CMAKE_SIZEOF_VOID_P EQUAL 8)
  port_test(test_update_check SOURCES game/update_check.cpp common/https_get.cpp common/json.cpp)
  if(WIN32)
    target_link_libraries(test_update_check PRIVATE winhttp.lib shell32.lib)
  else()
    target_link_libraries(test_update_check PRIVATE ${CMAKE_DL_LIBS})
  endif()
endif()

# The crash report: its formats, and a child that crashes (Windows' exception filter, the others' signal handler).
if(WIN32)
  port_test(test_crash_report SOURCES game/crash_report.cpp common/c_str.cpp)
  # The game's flags, not the tests' warnings: it includes the game's headers. With a .pdb: the call stack's names and
  # lines come from it.
  set_property(TARGET test_crash_report PROPERTY COMPILE_OPTIONS)
  hd2_compile_flags(test_crash_report)
  target_compile_definitions(test_crash_report PRIVATE LS3D_API= RW_DATA_API=)
  target_link_options(test_crash_report PRIVATE /DEBUG)
  target_link_libraries(test_crash_report PRIVATE user32.lib)
else()
  port_test(test_crash_report SOURCES game/crash_report.cpp)
  # -O1, with frame information for the unwinder; -rdynamic: the test's functions named in the call stack.
  target_compile_options(test_crash_report PRIVATE -O1)
  target_link_options(test_crash_report PRIVATE -rdynamic)
  target_link_libraries(test_crash_report PRIVATE ${CMAKE_DL_LIBS})
endif()

# The code of each engine that belongs in a backend stays there.
if(NOT Python3_EXECUTABLE)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
endif()
add_test(NAME test_downloads COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_downloads.py")
add_test(NAME ls3df_boundaries COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/ls3df/tools/check.py")
add_test(NAME ls3drf_boundaries COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/ls3drf/tools/check.py")

# Not a test: the arithmetic the game's code is made of, built with the game's flags and with each engine's, to compare
# two compilers (compare_compilers.py). The default build leaves it out.
add_custom_target(compiler_floats)
foreach(flags game ls3df ls3drf)
  if(flags STREQUAL "game" OR TARGET ${flags})
    add_executable(compiler_floats_${flags} EXCLUDE_FROM_ALL compiler_floats.cpp)
    set_target_properties(compiler_floats_${flags} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests")
    add_dependencies(compiler_floats compiler_floats_${flags})
    if(flags STREQUAL "game")
      hd2_compile_flags(compiler_floats_game)
    else()
      engine_test_flags(compiler_floats_${flags} ${flags})
    endif()
  endif()
endforeach()
