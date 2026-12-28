// The map list of network games: mpmaplist.txt, and (Port) the changes of Tables\OpenHD2\maps.toml over it (data_tables.h,
// docs/Data_Tables.md). A mod with a whole mpmaplist.txt takes the place of the game's and of every other mod's; with this one
// it only has its own maps, and the items it allows on others.
//
// Only the host reads the list. The clients get the map that is played from him, with all that is said of it here.
#pragma once

#include <string>
#include <vector>

#include "game/mp_game_setup.h"

namespace mp_map_list {

// The game types as the tables call them ("occupation"), by their index in the set-up's lists.
extern const char *const GAME_TYPES[MP_GAME_TYPES];

// The maps of mpmaplist.txt, else GameData\mpmaplist.txt, added to the lists; false when there is neither.
bool ReadOriginal(S_MpMapGroup (&maps)[MP_GAME_TYPES]);     // 0x006189f0 (its reading)

// Changes the lists; what is wrong is added to `problems`.
void Change(S_MpMapGroup (&maps)[MP_GAME_TYPES], std::vector<std::string> &problems);

}  // namespace mp_map_list
