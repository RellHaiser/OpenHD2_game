// (Port) Names in the place of numbers for what mods add: "my_mod:rifle" for an item, a sound, an effect or a material
// (docs/Data_Tables.md, "Names for new entries").
//
// The game goes by numbers: saved games, missions, models and the network have them. So a name is one for a number, and that
// comes from the name alone, by a hash: every machine finds the same without asking, and it stays the same whatever other mods
// there are. Only when two names come to the same number the later one by the alphabet goes on to the next free one, which is
// said. An entry can also give its name a number (`number = 296`), as for a mod that had numbers before.
//
// The files are read as if they had the numbers: ToNumbers puts them in as soon as a file is parsed, before anything
// else looks at it.
#pragma once

#include <string>
#include <vector>

#include "common/toml_file.h"

namespace entry_names {

enum E_Kind {
    ITEM,               // items.toml
    SOUND,              // sounds.toml: the same number in every chapter
    EFFECT,             // particles.toml
    CAR_EFFECT,         // car_effects.toml
    MATERIAL,           // materials.toml
    KIND_COUNT,
};

// Puts the numbers in the place of the names in a file of the table `table` ("items"). A name that no file defines is left out,
// and said, but for a change of what a mod adds that is not there.
void ToNumbers(const std::string &table, toml_file::S_Value &layer, std::vector<std::string> &problems);

// What is wrong between the names that the files of `table` define.
void AddProblems(const std::string &table, std::vector<std::string> &problems);

// The number of a name; -1: no file defines it.
int Find(E_Kind kind, const std::string &name);

// The key of an entry of `table`, a number, as its name if it has one.
std::string KeyText(const std::string &table, const std::string &key);
// A message with the names in the place of their numbers: items.17034.weight is items."my_mod:rifle".weight.
std::string InWords(const std::string &problem);

// The files are read again when a name is next asked for: before the tables are.
void Forget();

// For hd2mod schema (table_schema.h): the kinds by their E_Kind, and that of the numbers at a path of a table, such as
// "items.*.firearm.shot_sound"; KIND_COUNT for none. `keys`: of the path's last key itself ("items.*").
struct S_KindText {
    const char *name, *table, *section, *key;           // "item", "items", "items" (null: every one), "record"
    int first, limit;                                   // the numbers that names get
};
S_KindText Describe(E_Kind kind);
E_Kind KindAt(const std::string &table, const std::string &path, bool keys);

}  // namespace entry_names
