// (Port) What campaigns.toml (docs/Data_Tables.md) changes in the missions and operations of the campaigns of GameData\Gamedata00.gdt
// and so on, and of GameData\miss_itm.def. Their steps stay as they are: a campaign of one's own is a folder of Campaigns.
#pragma once

#include <string>
#include <vector>

#include "common/toml_file.h"
#include "game/table_fields.h"

struct S_MissionItems;

namespace campaign_table {

// The checks of the values that game_tables.cpp does not know.
table_fields::OtherCheck MissionCheck(std::vector<std::string> &problems);
table_fields::OtherCheck OperationCheck(std::vector<std::string> &problems);
bool CheckOutro(const toml_file::S_Value &value, const std::string &name, std::vector<std::string> &problems);

// What a mission's values say of what miss_itm.def has: `required` and `kits`.
void ChangeMissionItems(S_MissionItems &items, const toml_file::S_Value &mission);

}  // namespace campaign_table
