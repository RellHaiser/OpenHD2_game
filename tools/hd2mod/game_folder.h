// The game that hd2mod works for: its folder, its archives and its mods; and files and folders of the disk.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "convert.h"

namespace fs = std::filesystem;

// --- the disk ------------------------------------------------------------------------------------------------------

// A text for the user or for a TOML file: UTF-8, where names of files are in Windows' code page.
std::string Utf8(const std::string &text);
void Say(const char *format, ...);                      // printf, each line so

bool SameName(const std::string &name, const std::string &other);      // in any case
std::string LowerName(std::string name);
// `path` from where the program was started: the game's folder is the current one later.
fs::path Absolute(const std::string &path);
// The file "Tables\\items.sav" in a folder, in any case; empty when it has none.
fs::path FindInside(const fs::path &folder, const std::string &inside);
std::string ReadDiskFile(const fs::path &path);
void WriteDiskFile(const fs::path &path, const std::string &content);
// The names in a folder, by the alphabet; without those that begin with a '.', as rw_data leaves them out.
std::vector<fs::directory_entry> ListFolder(const fs::path &folder);

// --- the game ------------------------------------------------------------------------------------------------------

// Finds it: `wanted` (--game), else the folder with this program, else the one it was started in. False when there is none.
bool FindGame(const std::string &wanted);
const fs::path &GameFolder();                           // empty: not found
fs::path ModsFolder();
// Its archives, and its mods if they are wanted. (Once in a run.)
void MountGame(bool withMods, const std::string &profile = "");

// A mod by what the command line calls it: a path, or a name in the Mods folder ("MyMod" is MyMod or MyMod.dta).
fs::path FindMod(const std::string &name);

// --- the original's tables ----------------------------------------------------------------------------------------

// Where a table's files can be: "Tables\\items.sav" ...
const std::vector<std::string> &PlacesOf(const S_Converter &converter);
// By the tables' names ("items"): the files that a folder, an archive or the game has.
using Tables = std::map<std::string, Files>;
struct S_Source {
    Tables tables;
    bool isMod = false;                                 // they are where a mod has them, not just in a folder
};
S_Source ReadSource(const fs::path &path, const std::string &table);
Files ReadGameTable(const S_Converter &converter, std::string &from);   // `from`: where they are, "PatchX01.dta"
