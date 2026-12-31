// (Port) What the game's archives (.dta, and the mods in Mods, archives and folders) hold, for code that looked on the disk only.
#pragma once

#include <string>
#include <vector>

// The file is on the disk or in an archive.
bool FileInGame(const char *path);

struct S_ArchiveFile {
    std::string name;      // with its folders, as the archive has it
    std::string archive;   // the archive's file name (a mod's folder's), without its folder
};
// The files in the archives, not those on the disk, whose names begin and end so (in any case), by name.
// None with the original rw_data.dll, which cannot list them.
std::vector<S_ArchiveFile> FindArchiveFiles(const char *beginning, const char *ending);

enum E_FileSource {
    FILE_ON_DISK,
    FILE_IN_MOD,           // in an archive of the Mods folder
    FILE_IN_ARCHIVE,       // in one of the game's
};
struct S_FileCopy {
    E_FileSource source = FILE_ON_DISK;
    std::string archive;   // the archive's file name, without its folder; empty on the disk
    std::string content;
};
// Every file of this name, on the disk and in the archives, whole. The first is the one that the game opens, the second the
// one it would open without that one, and so on: the order of Mods\load_order.txt. One of more than `largest` bytes is left
// out. With the original rw_data.dll there is only the first, as if it were on the disk.
std::vector<S_FileCopy> ReadFileCopies(const char *path, int largest);

// A mod in the Mods folder, an archive or a folder.
struct S_ModFile {
    std::string file;      // its file name, "MyMod.dta", or its folder's
    bool enabled = false;  // Mods\load_order.txt does not turn it off
    bool mounted = false;  // it is used now
    bool failed = false;   // it is not, as it could not be read
    bool folder = false;   // a folder, not an archive
    std::string description;   // its mod.toml, empty when it has none
};
// False with the original rw_data.dll, which knows no mods: then there are none, and nothing can be saved.
bool CanListMods();
// The mods as the folder and load_order.txt are now, in their order, those that are off too. (Reads every one of them.)
std::vector<S_ModFile> FindModFiles();
// Writes their order, and which are on, into load_order.txt, for the next start. False when it could not.
bool SaveModOrder(const std::vector<S_ModFile> &mods);
// Looks which files the mods' folders have now: those that came since the start are found, too.
void ReadModFolders();
// Where a file of the Mods folder is on the disk, and the folder itself made if there is none.
std::string ModPath(const std::string &file);
void MakeModsFolder();

// Copies a file out of an archive (or on the disk): for what opens files by itself. False when it could not.
bool CopyFromGame(const char *path, const char *to);
