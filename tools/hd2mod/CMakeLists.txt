# hd2mod: the command line tool for those who make mods, in every package beside the game. Included by the repository's CMakeLists.txt.

# What the game reads its tables with: hd2mod's checks are the game's own.
set(shared
  common/archive_files common/c_str common/chunk common/os_files common/toml_file
  game/anim_table game/campaign game/campaign_changes game/campaign_table game/car_effect_table game/combat_tables game/data_tables
  game/entry_names game/fpv_anim_table game/game_tables game/game_texts game/holster_table game/item_table game/loadout_table
  game/material_table game/media_tables game/menu_tables game/mods game/morph_table game/mp_map_list game/mp_table game/particle_table
  game/port_texts game/roster_table game/soldier_tables game/sound_changes game/sound_table game/speech_table game/text_table
  game/tyre_table game/vehicle_types game/xml_node)
list(TRANSFORM shared PREPEND "${PROJECT_SOURCE_DIR}/src/")
list(TRANSFORM shared APPEND .cpp)
file(GLOB own CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

add_executable(hd2mod ${own} ${shared} ${data_tables_source} ${port_texts_source})
hd2_compile_flags(hd2mod)
target_compile_definitions(hd2mod PRIVATE LS3D_API=)    # (it has no engine)
target_link_libraries(hd2mod PRIVATE rw_data)
if(MSVC)
  target_link_options(hd2mod PRIVATE /DEBUG:FULL /INCREMENTAL:NO)
else()
  # (As cmake/Executable.cmake: rw_data is beside it.)
  set_target_properties(hd2mod PROPERTIES BUILD_WITH_INSTALL_RPATH ON INSTALL_RPATH "$<IF:$<BOOL:${APPLE}>,@executable_path,$ORIGIN>")
  if(NOT APPLE)
    target_link_options(hd2mod PRIVATE -pthread)
  endif()
endif()
