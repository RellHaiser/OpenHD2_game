// (Port) What the mods in the Mods folder say of themselves, and where they are in each other's way (docs/Mods.md).
//
// A mod's archive may have a file mod.toml: its name and version, the mods it needs and those it has to come before. It
// changes nothing by itself. rw_data mounts the archives in the order of Mods\load_order.txt; here it is only said when that
// does not suit a mod.
#pragma once

#include <string>
#include <vector>

struct S_FileCopy;                                      // common/archive_files.h

namespace mods {

struct S_Mod {
    std::string archive;                                // the archive's file name
    std::string id;                                     // what other mods call it; empty: it has none
    std::string name, version;
    std::vector<std::string> needs, above;              // ids
};

// The mods of these mod.toml files, in their order, the one that is searched first first. What is wrong is said.
std::vector<S_Mod> Read(const std::vector<S_FileCopy> &files, std::vector<std::string> &problems);

// Says what a mod needs that is not there, and which come in another order than they have to.
void Check(const std::vector<S_Mod> &mods, std::vector<std::string> &problems);

// Says of a file that can be used only whole, such as Tables\items.sav, that several mods have different ones.
void CheckWholeFile(const std::string &path, const std::vector<S_FileCopy> &files, std::vector<std::string> &problems);

// All of it, once the archives are mounted: the mods into rw_data's Mods\mods.log, the problems into
// Tables\OpenHD2\errors.log.
void Report();

}  // namespace mods
