# The port's tables (data/tables/*.toml) built into the programs: data_tables_builtin.cpp in the build folder, the files'
# bytes and data_tables::BuiltIn (src/game/data_tables.h). Sets data_table_files and data_tables_source.
file(GLOB data_table_files CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/tables/*.toml")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${data_table_files})
set(data_tables_source "${CMAKE_BINARY_DIR}/data_tables_builtin.cpp")
set(arrays "")
set(cases "")
foreach(file ${data_table_files})
  get_filename_component(name "${file}" NAME_WE)
  file(READ "${file}" bytes HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
  # (Lines: a compiler need not take one of any length.)
  string(REGEX REPLACE "((0x..,)(0x..,)(0x..,)(0x..,)(0x..,)(0x..,)(0x..,)(0x..,))" "\\1\n" bytes "${bytes}")
  string(APPEND arrays "const unsigned char ${name}[] = {\n${bytes}\n};\n")
  string(APPEND cases "    if (name == \"${name}\")\n        return Text(${name}, sizeof ${name});\n")
endforeach()
file(CONFIGURE OUTPUT "${data_tables_source}" @ONLY CONTENT
"// Made by cmake/DataTables.cmake of data/tables.
#include \"game/data_tables.h\"

namespace {
@arrays@
std::string Text(const unsigned char *bytes, size_t size)
{
    return std::string(reinterpret_cast<const char *>(bytes), size);
}
}  // namespace

std::string data_tables::BuiltIn(const std::string &name)
{
@cases@    return std::string();
}
")
