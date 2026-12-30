// (Port) OpenHD2's changes of the soldiers of Tables\HumanStore.def: roster.toml (docs/Data_Tables.md).
#pragma once

#include <functional>
#include <string>
#include <vector>

struct S_SoldierProfile;

namespace roster_table {

// Changes the soldiers, and adds new ones; what is wrong with the changes is added to `problems`. `toGame` makes the game's text of the
// file's, which is UTF-8 (port_texts::ToGameText). True: there were changes.
bool Change(std::vector<S_SoldierProfile *> &soldiers, const std::function<std::string(const std::string &)> &toGame,
            std::vector<std::string> &problems);

}  // namespace roster_table
