# The files of data/ built into the programs: their bytes in sources in the build folder.

# hd2_built_in(<source> <function> <header> <files>): writes <source>, where <function> (declared in <header>:
# std::string of const std::string &) gives a file's content by its name without folder and extension; empty for another.
function(hd2_built_in source function header)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ARGN})
  set(arrays "")
  set(cases "")
  foreach(file ${ARGN})
    get_filename_component(name "${file}" NAME_WE)
    file(READ "${file}" bytes HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
    # (Lines: a compiler need not take one of any length.)
    string(REGEX REPLACE "((0x..,)(0x..,)(0x..,)(0x..,)(0x..,)(0x..,)(0x..,)(0x..,))" "\\1\n" bytes "${bytes}")
    string(APPEND arrays "const unsigned char ${name}[] = {\n${bytes}\n};\n")
    string(APPEND cases "    if (name == \"${name}\")\n        return Text(${name}, sizeof ${name});\n")
  endforeach()
  file(CONFIGURE OUTPUT "${source}" @ONLY CONTENT
"// Made by cmake/BuiltInFiles.cmake of the files of data/.
#include \"@header@\"

namespace {
@arrays@
std::string Text(const unsigned char *bytes, size_t size)
{
    return std::string(reinterpret_cast<const char *>(bytes), size);
}
}  // namespace

std::string @function@(const std::string &name)
{
@cases@    return std::string();
}
")
endfunction()

# The port's tables (docs/Data_Tables.md).
file(GLOB data_table_files CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/tables/*.toml")
set(data_tables_source "${CMAKE_BINARY_DIR}/data_tables_builtin.cpp")
hd2_built_in("${data_tables_source}" data_tables::BuiltIn game/data_tables.h ${data_table_files})

# The port's own texts, a file for each language.
file(GLOB port_text_files CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/texts/*.txt")
set(port_texts_source "${CMAKE_BINARY_DIR}/port_texts_builtin.cpp")
hd2_built_in("${port_texts_source}" port_texts::BuiltIn game/port_texts.h ${port_text_files})
