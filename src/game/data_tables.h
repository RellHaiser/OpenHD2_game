// (Port) The port's own tables, TOML files (docs/Data_Tables.md): what the original has in its code, and changes of its
// tables. A table is made of layers, the later one's values before the earlier one's:
//
//   1. the file of data/tables in this repository, which is built into both programs;
//   2. Tables\OpenHD2\<name>.toml of the game's folder or an archive.
//
// The 1.12-compatible build has only the first: it plays with machines that have nothing but the original's values.
#pragma once

#include <string>
#include <vector>

#include "common/toml_file.h"

namespace data_tables {

// Takes what is wrong out of a layer and says it.
using CheckFunction = void (*)(toml_file::S_Value &layer, std::vector<std::string> &problems);

// A file of the game's folder or an archive, whole; false when there is none.
bool ReadGameFile(const std::string &path, std::string &content);

// The table `name` ("items"): its layers, each checked, together. What is wrong is added to `problems`.
toml_file::S_Value Read(const char *name, CheckFunction check, std::vector<std::string> &problems);

// Says the problems, each once: in the engine's log and in Tables\OpenHD2\errors.log, which the first problem of a run
// starts anew.
void Report(const std::vector<std::string> &problems);

// The file built into the program (data_tables_builtin.cpp, made by cmake/BuiltInFiles.cmake); empty for another name.
std::string BuiltIn(const std::string &name);

}  // namespace data_tables
