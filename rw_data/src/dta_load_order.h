// (port only) Mods/load_order.txt: reading it, and writing another order into it. dta_mods.cpp describes the file.
#pragma once

#include <string>
#include <vector>

// Names of archives, compared ignoring case.
bool SameName(const std::string &a, const std::string &b);
bool HasDtaExtension(const std::string &name);
// "Name" -> "Name.dta"; a name that already ends with ".dta" is kept.
std::string WithDtaExtension(const std::string &name);
std::string Lower(std::string text);

struct S_LoadOrder {
    struct S_Mod {
        std::string name;                              // with ".dta"
        bool prefer;                                   // '+'
        bool disabled;                                 // '-'
    };
    std::vector<S_Mod> mods;                           // in the file's order, each once
    int preferArchives = -1;                           // -1 not set, 0 no, 1 yes

    const S_Mod *Find(const std::string &name) const;
    bool IsDisabled(const std::string &name) const;
};
// `problems` (not null) gets what is wrong in the file.
S_LoadOrder ParseLoadOrder(const std::string &text, std::vector<std::string> *problems);

// A mod's place is its place in the list, the highest first.
struct S_ModChoice {
    std::string file;                                  // "MyMod.dta", "MyMod"
    bool enabled;
};
// The file `old` with this order. Everything else in it stays: comments (those behind a mod's name go with it), settings,
// '+', and the names that are not in the list. A name that the file cannot have (with a '#') is left out.
std::string ChangeLoadOrder(const std::string &old, const std::vector<S_ModChoice> &mods);
