// (Port) What the game's archives (.dta, a mod's in Mods included) hold, for code that looked on the disk only.
#pragma once

#include <string>
#include <vector>

// The file is on the disk or in an archive.
bool FileInGame(const char *path);

struct S_ArchiveFile {
    std::string name;      // with its folders, as the archive has it
    std::string archive;   // the archive's file name, without its folder
};
// The files in the archives, not those on the disk, whose names begin and end so (in any case), by name.
// None with the original rw_data.dll, which cannot list them.
std::vector<S_ArchiveFile> FindArchiveFiles(const char *beginning, const char *ending);

// Copies a file out of an archive (or on the disk): for what opens files by itself. False when it could not.
bool CopyFromGame(const char *path, const char *to);
