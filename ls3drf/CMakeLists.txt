# LS3DRF.dll (libls3drf.so, .dylib): the dedicated server's engine. Included by the repository's CMakeLists.txt. The
# target ls3drf_tests builds tests/ (32-bit MSVC only: README.md, "Tests"); tools/check.py checks the sources.
include("${PROJECT_SOURCE_DIR}/ls3df/cmake/Engine.cmake")

if(WIN32)
  engine_sources(sources EXCLUDE platform/posix/)
else()
  engine_sources(sources EXCLUDE platform/win32/)
endif()
engine_library(ls3drf LS3DRF DEF "${CMAKE_CURRENT_SOURCE_DIR}/ls3drf.def" SOURCES ${sources} IMPORTS rw_data
               LIBS kernel32.lib user32.lib gdi32.lib ole32.lib winmm.lib advapi32.lib)
if(NOT WIN32)
  set_target_properties(ls3drf PROPERTIES OUTPUT_NAME ls3drf)
endif()
engine_tests(ls3drf)
