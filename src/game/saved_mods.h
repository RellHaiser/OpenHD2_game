// (Port) The mods in a saved game: which were in use when it was saved, and which of them are not now (docs/Mods.md, "Saved games").
//
// The items, sounds and effects in a saved game are numbers, and its mission may be a mod's. So the player is asked before one
// is loaded without the mods it was made with. (game_app.cpp writes them, main_menu.cpp asks.)
//
// They are a chunk of their own behind all the others, where neither the original nor older versions read. Without mods there
// is none, and the file is as the original's.
#pragma once

#include <string>
#include <vector>

#include "game/mod_comparison.h"
#include "game/mods.h"

class C_chunk;

namespace saved_mods {

struct S_Mod {
    std::string file;                                   // the archive's file name, or the folder's
    std::string id, name, version;                      // as its mod.toml had them, or empty
};

// Those of the mods that are in use, for a game that is saved now.
std::vector<S_Mod> InUse(const std::vector<mods::S_Listed> &mods);
// Behind the last chunk of a saved game; nothing when there are none.
void Write(C_chunk &chunk, const std::vector<S_Mod> &mods);
// A saved game's, empty when it says none: it was made without mods, or by an older version.
std::vector<S_Mod> Read(const char *fileName);

struct S_Changed {
    S_Mod mod;                                          // the saved game's
    mod_comparison::E_State state;                      // MISSING, TURNED_OFF or OTHER_VERSION
};
// Those of a saved game's mods that are not in use now as they were then. Mods that came since are not among them: the game
// that was saved has nothing of theirs.
std::vector<S_Changed> FindChanged(const std::vector<S_Mod> &saved, const std::vector<mods::S_Listed> &mods);

}  // namespace saved_mods
