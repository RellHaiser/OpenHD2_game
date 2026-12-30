// (Port) OpenHD2's changes of the kits of GameData\presets.def: loadouts.toml (docs/Data_Tables.md).
#pragma once

#include <string>
#include <vector>

struct S_LoadoutPreset;

namespace loadout_table {

// Changes the kits, and adds new ones; what is wrong with the changes is added to `problems`.
void Change(std::vector<S_LoadoutPreset *> &presets, std::vector<std::string> &problems);

}  // namespace loadout_table
