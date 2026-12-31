// Every table of the game, read as the game does it, with what the mods change.
#pragma once

#include <string>
#include <vector>

#include "common/toml_file.h"
#include "game/data_tables.h"

// What came of it.
struct S_FileRead {
    toml_file::S_Value changes;
    toml_file::S_Value restored;                        // what it takes back of the lower files' changes: true, or tables of such
};
struct S_TableRead {
    std::string table;                                  // "items"; "texts\\english"
    std::vector<S_FileRead> files;                      // from the lowest to the highest
    toml_file::S_Value changes;                         // what they do together
};
struct S_TablesRead {
    std::vector<S_TableRead> tables;                    // those that a file changes
    std::vector<std::string> problems, notes;
};
// (With the game mounted; once in a run.)
S_TablesRead ReadAllTables();
