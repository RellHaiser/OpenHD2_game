// (Port) The port's own tables, TOML files (docs/Data_Tables.md): what the original has in its code, and changes of its
// tables. A table is made of layers, the later one's values before the earlier one's:
//
//   1. the file of data/tables in this repository, which is built into both programs;
//   2. every Tables\OpenHD2\<name>.toml of the mods' archives and the game's folder, from the one that the game would open
//      last to the one it opens first: the first line of Mods\load_order.txt has the last word among the mods, and the
//      loose file after them.
//
// What a file has the same as the built-in one is no change: the packages have copies of the built-in files in the game's
// folder, which are not to undo a mod's, and a mod's file may be such a copy with a few lines changed.
//
// So a value is set back to what it is without the mods by a mark, in a table `restore` that is laid out as the file itself:
// "restore.items.20.weight = true", or "restore.items.20 = true" for all of an entry. It takes out what the files below have
// there. A file's own values and those of higher ones come after it.
//
// A file can have names in the place of numbers for what mods add ("my_mod:rifle"): Read puts the numbers in (entry_names.h).
//
// The 1.12-compatible build has only the first: it plays with machines that have nothing but the original's values.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "common/toml_file.h"

struct S_FileCopy;                                      // common/archive_files.h

namespace data_tables {

// Takes what is wrong out of a layer and says it.
using CheckFunction = void (*)(toml_file::S_Value &layer, std::vector<std::string> &problems);

// What a message calls a file: "Tables\OpenHD2\items.toml", or "Tables\OpenHD2\items.toml in MyMod.dta".
std::string FileText(const std::string &path, const S_FileCopy &copy);

// A file of the game's folder or an archive, whole; false when there is none.
bool ReadGameFile(const std::string &path, std::string &content);

// The tables `sections` of a file have entries that can be new, the number or name of the mod's choice, and `key` is what a new one
// has to have ({"items"}, "record"). Two mods can have chosen the same: the higher one's is used whole, since values of both
// together would be neither, and it is said. Entries that are single values (the texts) have no such key: `isNew` tells which
// numbers are new. The game folder's file may change those of a mod without a word.
struct S_NewEntries {
    std::vector<const char *> sections;
    const char *key = nullptr;
    std::function<bool(const std::string &entry)> isNew;
};

// The table `name` ("items"): its layers, each checked, together. What is wrong is added to `problems`.
toml_file::S_Value Read(const char *name, CheckFunction check, std::vector<std::string> &problems,
                        const S_NewEntries &newEntries = {});

// Says the problems, each once: in the engine's log and in Tables\OpenHD2\errors.log, which the first problem of a run
// starts anew.
void Report(const std::vector<std::string> &problems);

// The problems that Report has said since the last ForgetReported, each once, which is before the tables are read again: they
// are said again then, and errors.log starts anew.
const std::vector<std::string> &Reported();
void ForgetReported();

// hd2mod (tools/hd2mod) reads the tables as the game does and asks what they are made of. It is told so in the place of the logs.
struct S_Listener {
    virtual ~S_Listener() = default;
    // What a file changes, before it comes over those below it: from the lowest to the highest. `restored`: its marks that took
    // something of those out, by the keys that this had there.
    virtual void OnFile(const std::string &table, const toml_file::S_Value &changes, const toml_file::S_Value &restored) = 0;
    // The marks that took nothing out. (Nothing wrong: the mod that they are for may not be there.)
    virtual void OnIdleMarks(const std::vector<std::string> &marks) = 0;
    // What they change together.
    virtual void OnTable(const std::string &table, const toml_file::S_Value &changes) = 0;
    virtual void OnProblems(const std::vector<std::string> &problems) = 0;
};
extern S_Listener *g_listener;                          // null in the game

// The file built into the program (data_tables_builtin.cpp, made by cmake/BuiltInFiles.cmake); empty for another name.
std::string BuiltIn(const std::string &name);

}  // namespace data_tables
