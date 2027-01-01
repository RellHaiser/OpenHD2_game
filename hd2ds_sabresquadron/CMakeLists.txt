# The dedicated server: the game's sources with HD2_DEDICATED, and LS3DRF for the engine. Included by the
# repository's CMakeLists.txt.

# The game's files with no counterpart in HD2DS_SabreSquadron.exe (README.md explains how they were chosen); the
# *_ds.cpp files here stand in for them.
set(client_only
  belt_parts car_effects drum_belt human_pose_body human_pose_dead human_pose_hold human_pose_ragdoll human_pose_seats
  human_pose_weapon human_stains human_weapon_pose interface interface_inventory interface_map interface_overlays interface_selectors
  interface_signals vehicle_effects vehicle_lamps vehicle_sounds weapon_belt
  weapon_strip)
list(TRANSFORM client_only PREPEND src/game/)
list(TRANSFORM client_only APPEND .cpp)
foreach(file ${client_only})
  if(NOT file IN_LIST game_sources)
    message(FATAL_ERROR "${file}, which the server leaves out, does not exist")
  endif()
endforeach()

set(sources ${game_sources})
list(REMOVE_ITEM sources ${client_only})
list(TRANSFORM sources PREPEND "${PROJECT_SOURCE_DIR}/")
file(GLOB server_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

hd2_executable(dedicated_server OpenHD2DS ENGINE ls3drf SOURCES ${sources} ${server_sources}
               ${data_tables_source} ${port_texts_source})
target_compile_definitions(dedicated_server PRIVATE HD2_DEDICATED)
