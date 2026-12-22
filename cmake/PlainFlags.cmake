# Leaves out the flags CMake adds by itself, so that each target's flags are the ones its CMakeLists.txt names:
# /DNDEBUG would turn off rw_data's assertions and /O3 (-O3) is not what the port is tested with. What the user
# passes (CMAKE_CXX_FLAGS, $CXXFLAGS, CMAKE_*_LINKER_FLAGS, $LDFLAGS) is kept.
# rw_data and ls3df build on their own too, and have the same lines.
foreach(config DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
  set(CMAKE_CXX_FLAGS_${config} "")
  set(CMAKE_EXE_LINKER_FLAGS_${config} "")
  set(CMAKE_SHARED_LINKER_FLAGS_${config} "")
endforeach()
if(MSVC)
  string(REPLACE "/DWIN32 /D_WINDOWS" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
  string(REPLACE "/EHsc" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
  set(CMAKE_CXX_STANDARD_LIBRARIES "")
endif()
