// (Port) What the mods in the Mods folder say of themselves, and where they are in each other's way (docs/Mods.md).
//
// A mod's archive may have a file mod.toml: its name and version, the version of the game and the mods it needs, those it
// has to come before and those it does not work with. It changes nothing by itself. rw_data mounts the archives in the order
// of Mods\load_order.txt; here it is only said when that does not suit a mod. The menu's Mods screen (main_menu.cpp) shows the mods and changes that order.
#pragma once

#include <string>
#include <vector>

#include "common/archive_files.h"

namespace mods {

struct S_Mod {
    std::string archive;                                // the archive's file name
    std::string id;                                     // what other mods call it; empty: it has none
    std::string name, version, author, description;
    std::string needsOpenHD2;                           // the lowest version of the game, such as "1.14"; empty: any
    std::vector<std::string> needs, above, conflicts;   // ids
    bool download = true;                               // a server may give it to its players (server_mods.h)
};

// The mods of these mod.toml files, in their order, the one that is searched first first. What is wrong is said.
std::vector<S_Mod> Read(const std::vector<S_FileCopy> &files, std::vector<std::string> &problems);

// What does not suit the mod at `place` in its order.
struct S_Unsuited {
    std::string openhd2;                                // the version of the game that it needs, when this one is older
    std::vector<std::string> missing;                   // the ids that it needs and that are not there
    std::vector<const S_Mod *> above;                   // the mods it has to come before, and does not
    std::vector<const S_Mod *> conflicts;               // the mods it does not work with, whichever of the two says so

    bool Any() const { return !openhd2.empty() || !missing.empty() || !above.empty() || !conflicts.empty(); }
};
S_Unsuited FindUnsuited(const std::vector<S_Mod> &mods, size_t place);

// The mods in the Mods folder in their order, those that are off too, with what they say of themselves.
struct S_Listed {
    S_ModFile file;
    S_Mod about;
};
std::vector<S_Listed> List();
// The same for the listed mod at `place`, among those that are on (it counts as on).
S_Unsuited FindUnsuited(const std::vector<S_Listed> &mods, size_t place);

// Says what a mod needs that is not there, which come in another order than they have to, and which do not work together.
void Check(const std::vector<S_Mod> &mods, std::vector<std::string> &problems);

// Says of a file that can be used only whole, such as Tables\items.sav, that several mods have different ones.
void CheckWholeFile(const std::string &path, const std::vector<S_FileCopy> &files, std::vector<std::string> &problems);

// All of it, once the archives are mounted: the mods into rw_data's Mods\mods.log, the problems into
// Tables\OpenHD2\errors.log. `again`: the tables are read again, and mods.log has the mods already.
void Report(bool again = false);

}  // namespace mods
