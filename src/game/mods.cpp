// The mods' descriptions (see mods.h).
#include "game/mods.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "common/toml_file.h"
#include "game/data_tables.h"
#include "game/table_check.h"
#include "game/version_text.h"

namespace mods {

namespace {

using namespace table_check;
using toml_file::S_Value;

const char *const DESCRIPTION = "mod.toml";
constexpr int MAX_DESCRIPTION_SIZE = 64 * 1024;
constexpr int MAX_TABLE_SIZE = 16 * 1024 * 1024;

// The original's files that mods bring whole. (Those of missions are each mod's own.)
const char *const WHOLE_FILES[] = {
    "Tables\\items.sav", "Tables\\FpvAnims.sav", "Tables\\IngameSounds.def", "Tables\\hdmaterials.def", "Tables\\anim.sav",
    "Tables\\dog_anim.sav", "Tables\\effects.def", "Tables\\effects_car.def", "Tables\\gamecam.set", "Tables\\airsupport.tbl",
    "Tables\\HumanStore.def", "Tables\\speech.set", "Tables\\morph.sav", "Tables\\tyres.bin",
    "GameData\\Gamedata00.gdt", "GameData\\Gamedata01.gdt", "GameData\\presets.def", "GameData\\miss_itm.def",
    "GameData\\mpmaplist.txt", "mpmaplist.txt",
};

bool IsId(const S_Value &value)
{
    return value.kind == toml_file::TEXT && !value.text.empty() &&
           std::all_of(value.text.begin(), value.text.end(), [](char c) {
               return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
           });
}

const char *const ID_TEXT = "a name of small letters, digits, _, - and .";

std::string IdText(const S_Value &value, const std::string &key, Problems &problems)
{
    return IsRight(IsId(value), value, key, ID_TEXT, problems) ? value.text : std::string();
}

std::vector<std::string> IdTexts(const S_Value &value, const std::string &key, Problems &problems)
{
    std::vector<std::string> ids;
    if (IsRight(value.kind == toml_file::ARRAY && std::all_of(value.elements.begin(), value.elements.end(), IsId), value, key,
                std::string("a list of other mods' ids, each ") + ID_TEXT, problems)) {
        for (const S_Value &element : value.elements)
            ids.push_back(element.text);
    }
    return ids;
}

std::string PlainText(const S_Value &value, const std::string &key, Problems &problems)
{
    return IsRight(value.kind == toml_file::TEXT, value, key, "a text", problems) ? value.text : std::string();
}

std::string VersionText(const S_Value &value, const std::string &key, Problems &problems)
{
    int version[3];
    return IsRight(value.kind == toml_file::TEXT && version_text::ParseVersion(value.text, version), value, key,
                   "a version in quotes, such as \"1.14\" or \"1.14.1\"", problems)
               ? value.text
               : std::string();
}

S_Mod ReadDescription(const S_FileCopy &file, Problems &problems)
{
    S_Mod mod;
    mod.archive = file.archive;
    S_Value values;
    std::string error;
    if (!toml_file::Parse(file.content, data_tables::FileText(DESCRIPTION, file), values, error)) {
        problems.push_back(error);
        return mod;
    }
    for (const toml_file::S_Entry &entry : values.entries) {
        const std::string &key = entry.key;
        if (key == "id")
            mod.id = IdText(entry.value, key, problems);
        else if (key == "name")
            mod.name = PlainText(entry.value, key, problems);
        else if (key == "version")
            mod.version = PlainText(entry.value, key, problems);
        else if (key == "author")
            mod.author = PlainText(entry.value, key, problems);
        else if (key == "description")
            mod.description = PlainText(entry.value, key, problems);
        else if (key == "homepage")
            PlainText(entry.value, key, problems);      // (for people who look into it)
        else if (key == "needs")
            mod.needs = IdTexts(entry.value, key, problems);
        else if (key == "above")
            mod.above = IdTexts(entry.value, key, problems);
        else if (key == "conflicts")
            mod.conflicts = IdTexts(entry.value, key, problems);
        else if (key == "needs_openhd2")
            mod.needsOpenHD2 = VersionText(entry.value, key, problems);
        else if (key == "download")
            mod.download = IsRight(entry.value.kind == toml_file::FLAG, entry.value, key, "true or false", problems) && entry.value.flag;
        else
            Say(problems, entry.value, key, "is not known");
    }
    return mod;
}

// "Pistol aiming (PistolAiming.dta)"
std::string NameOf(const S_Mod &mod)
{
    return mod.name.empty() ? mod.archive : mod.name + " (" + mod.archive + ")";
}

// Under rw_data's list of the archives, which it has begun anew at this start. (Not the engine's log.txt, which is off by
// then. Without rw_data's file there is none to add to.)
void AddToLog(const std::vector<S_Mod> &mods)
{
    FILE *const file = mods.empty() ? nullptr : std::fopen(ModPath("mods.log").c_str(), "r+");
    if (!file)
        return;
    std::fseek(file, 0, SEEK_END);
    for (const S_Mod &mod : mods)
        std::fprintf(file, "%s%s%s\n", NameOf(mod).c_str(), mod.version.empty() ? "" : ", version ", mod.version.c_str());
    std::fclose(file);
}

}  // namespace

namespace {

// (A mod that is there twice does not conflict with itself: that is said in another way.)
bool Conflict(const S_Mod &a, const S_Mod &b)
{
    const auto names = [](const S_Mod &mod, const std::string &id) {
        return !id.empty() && id != mod.id && std::find(mod.conflicts.begin(), mod.conflicts.end(), id) != mod.conflicts.end();
    };
    return names(a, b.id) || names(b, a.id);
}

}  // namespace

std::vector<S_Mod> Read(const std::vector<S_FileCopy> &files, std::vector<std::string> &problems)
{
    std::vector<S_Mod> mods;
    for (const S_FileCopy &file : files) {
        if (file.source == FILE_IN_MOD)
            mods.push_back(ReadDescription(file, problems));
    }
    return mods;
}

S_Unsuited FindUnsuited(const std::vector<S_Mod> &mods, size_t place)
{
    S_Unsuited unsuited;
    const auto find = [&mods](const std::string &id) {
        return std::find_if(mods.begin(), mods.end(), [&id](const S_Mod &other) { return other.id == id; });
    };
    for (const std::string &id : mods[place].needs) {
        if (find(id) == mods.end())
            unsuited.missing.push_back(id);
    }
    for (const std::string &id : mods[place].above) {
        const auto other = find(id);
        if (other != mods.end() && static_cast<size_t>(other - mods.begin()) < place)
            unsuited.above.push_back(&*other);
    }
    for (size_t i = 0; i < mods.size(); ++i) {
        if (i != place && Conflict(mods[place], mods[i]))
            unsuited.conflicts.push_back(&mods[i]);
    }
    int needed[3];
    if (version_text::ParseVersion(mods[place].needsOpenHD2, needed) && version_text::Compare(needed, version_text::OWN) > 0)
        unsuited.openhd2 = mods[place].needsOpenHD2;
    return unsuited;
}

std::vector<S_Listed> List()
{
    std::vector<S_Listed> mods;
    for (S_ModFile &file : FindModFiles()) {
        Problems problems;                              // (errors.log has them, once the mod is used)
        S_FileCopy description;
        description.source = FILE_IN_MOD;
        description.archive = file.file;
        description.content = file.description;
        S_Mod about = ReadDescription(description, problems);
        mods.push_back({std::move(file), std::move(about)});
    }
    return mods;
}

S_Unsuited FindUnsuited(const std::vector<S_Listed> &mods, size_t place)
{
    std::vector<S_Mod> on;
    std::vector<const S_Mod *> listed;
    size_t among = 0;
    for (size_t i = 0; i < mods.size(); ++i) {
        if (i == place)
            among = on.size();
        else if (!mods[i].file.enabled)
            continue;
        on.push_back(mods[i].about);
        listed.push_back(&mods[i].about);
    }
    S_Unsuited unsuited = FindUnsuited(on, among);
    for (std::vector<const S_Mod *> *others : {&unsuited.above, &unsuited.conflicts}) {
        for (const S_Mod *&mod : *others)               // (those of the list, not the copies)
            mod = listed[static_cast<size_t>(mod - on.data())];
    }
    return unsuited;
}

void Check(const std::vector<S_Mod> &mods, std::vector<std::string> &problems)
{
    for (size_t i = 0; i < mods.size(); ++i) {
        const S_Mod &mod = mods[i];
        if (!mod.id.empty()) {
            const S_Mod &first = *std::find_if(mods.begin(), mods.end(), [&mod](const S_Mod &other) { return other.id == mod.id; });
            if (&first != &mod)
                problems.push_back(NameOf(mod) + " and " + NameOf(first) + " are both the mod \"" + mod.id + "\"");
        }
        const S_Unsuited unsuited = FindUnsuited(mods, i);
        if (!unsuited.openhd2.empty())
            problems.push_back(NameOf(mod) + " needs OpenHD2 " + unsuited.openhd2 + " or newer, and this is " + version_text::OwnVersion());
        for (const std::string &id : unsuited.missing)
            problems.push_back(NameOf(mod) + " needs the mod \"" + id + "\", which is not in the Mods folder");
        for (const S_Mod *other : unsuited.above)
            problems.push_back(NameOf(mod) + " has to be above " + NameOf(*other) + ": put it on an earlier line of "
                               "Mods\\load_order.txt");
        for (const S_Mod *other : unsuited.conflicts) {
            if (other > &mod)                           // (each two once)
                problems.push_back(NameOf(mod) + " and " + NameOf(*other) + " do not work together: turn one of them off");
        }
    }
}

void CheckWholeFile(const std::string &path, const std::vector<S_FileCopy> &files, std::vector<std::string> &problems)
{
    if (files.empty())
        return;
    std::string hidden;
    for (size_t i = 1; i < files.size(); ++i) {
        if (files[i].source == FILE_IN_MOD && files[i].content != files[0].content)
            hidden += (hidden.empty() ? "" : ", ") + files[i].archive;
    }
    if (!hidden.empty())
        problems.push_back(path + ": the one in " + (files[0].source == FILE_ON_DISK ? "the game's folder" : files[0].archive) +
                           " is used, and not that of " + hidden);
}

void Report(bool again)
{
    std::vector<std::string> problems;
    const std::vector<S_Mod> mods = Read(ReadFileCopies(DESCRIPTION, MAX_DESCRIPTION_SIZE), problems);
    if (!again)
        AddToLog(mods);
    Check(mods, problems);
    for (const char *path : WHOLE_FILES)
        CheckWholeFile(path, ReadFileCopies(path, MAX_TABLE_SIZE), problems);
    data_tables::Report(problems);
}

}  // namespace mods
