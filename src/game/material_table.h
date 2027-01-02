// (Port) The materials as the game reads them: tables\hdmaterials.def's records, changed by the materials.toml files
// (docs/Data_Tables.md), and what hdmaterials.def has no room for (S_MaterialRules).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "common/toml_file.h"
#include "game/materials.h"

namespace table_schema {
struct S_Schema;
}

struct S_MaterialTable {
    std::vector<S_MaterialDef> records;
    std::vector<S_MaterialRules> rules{MAX_MATERIALS + 1};  // by the material, the records' or not; the last is nobody's
};

// Takes what materials.toml does not have, and values that are not what they should be, out of a file's `layer`; each is
// said in `problems`.
void CheckMaterialLayer(toml_file::S_Value &layer, std::vector<std::string> &problems);
// Changes `table` by the files' values together (checked). What does not fit is said and left out.
void ApplyMaterialLayers(S_MaterialTable &table, const toml_file::S_Value &values, std::vector<std::string> &problems);

// The game's table with all its layers. False: there is no hdmaterials.def (the rules are there).
bool ReadGameMaterialTable(S_MaterialTable &table, std::vector<std::string> &problems);

// A number for all that must be the same on the machines of a network game.
uint32_t MaterialTableChecksum(const S_MaterialTable &table);

// What materials.toml can have (table_schema.h), for hd2mod.
void DescribeMaterials(table_schema::S_Schema &schema);
