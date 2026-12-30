// The changes of the kits (see loadout_table.h).
#include "game/loadout_table.h"

#include <algorithm>

#include "common/toml_file.h"
#include "game/loadout_presets.h"
#include "game/table_fields.h"
#include "game/table_records.h"

namespace {

using namespace table_check;
using namespace table_fields;
using toml_file::S_Value;

constexpr int MAX_PRESETS = 1000;
constexpr float LAST_ITEM = 32767.0f, MOST = 100000.0f;

const Fields<S_LoadoutPreset> &PresetFields()
{
    using T = S_LoadoutPreset;
    static const Fields<T> fields = {
        Chars("name", &T::name, 1),
        Field("head", &T::head, -1.0f, LAST_ITEM),
        Field("hands", &T::hands, -1.0f, LAST_ITEM),
        Field("long_gun", &T::longGun, -1.0f, LAST_ITEM),
        Field("uniform", &T::uniform, -1.0f, LAST_ITEM),
        Field("backpack", &T::backpack, -1.0f, LAST_ITEM),
        Field("text", &T::textId, -1.0f, 9.0e8f),
        Field("soldier", &T::unknown1b4, 0.0f, 999.0f),
    };
    return fields;
}

// Where a kit is offered: the bits of S_LoadoutPreset::flags. (LOADOUT_AXIS, _ALLIED and _DEATHMATCH are NETWORK with a side.)
struct S_Use {
    const char *name;
    uint32_t flag;
};
const S_Use USES[] = {{"campaign", 0x01}, {"network", 0x02}, {"listed", 0x04}, {"axis", 0x10}, {"allied", 0x20}, {"deathmatch", 0x40}};
static_assert(LOADOUT_USER == 0x04 && LOADOUT_AXIS == 0x12 && LOADOUT_ALLIED == 0x22 && LOADOUT_DEATHMATCH == 0x42, "the bits of USES");

const S_Use *FindUse(const S_Value &value)
{
    const auto found = std::find_if(std::begin(USES), std::end(USES), [&](const S_Use &use) {
        return value.kind == toml_file::TEXT && SameName(value.text, use.name);
    });
    return found == std::end(USES) ? nullptr : found;
}

// "belt", "pack": the kinds of items and how many of each (of ammunition: the rounds).
bool IsItemList(const S_Value &value, size_t most)
{
    return value.kind == toml_file::ARRAY && value.elements.size() <= most &&
           std::all_of(value.elements.begin(), value.elements.end(), [](const S_Value &item) {
               return item.kind == toml_file::ARRAY && item.elements.size() == 2 && item.elements[0].kind == toml_file::INTEGER &&
                      IsNumberIn(item.elements[0], 0.0f, LAST_ITEM) && item.elements[1].kind == toml_file::INTEGER &&
                      IsNumberIn(item.elements[1], 1.0f, MOST);
           });
}

void CheckPresets(S_Value &layer, Problems &problems)
{
    const OtherCheck other = [&](const std::string &key, S_Value &value, const std::string &name) {
        bool right = false;
        if (key == "belt" || key == "pack") {
            const size_t most = key == "belt" ? S_LoadoutPreset::BELT_ITEMS : S_LoadoutPreset::BACKPACK_ITEMS;
            right = IsRight(IsItemList(value, most), value, name,
                            "at most " + std::to_string(most) + " kinds of items and how many of each, as [[205, 40], [310, 2]]", problems);
        } else if (key == "uses") {
            right = IsRight(value.kind == toml_file::ARRAY && std::all_of(value.elements.begin(), value.elements.end(),
                                                                          [](const S_Value &one) { return FindUse(one) != nullptr; }),
                            value, name, "a list of \"campaign\", \"listed\", \"network\", \"axis\", \"allied\" and \"deathmatch\"", problems);
        } else if (key == "like") {
            right = table_records::IsLike(value, name, MAX_PRESETS, problems);
        } else {
            return OTHER_UNKNOWN;
        }
        return right ? OTHER_RIGHT : OTHER_WRONG;
    };
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        if (key == "presets")
            CheckNumbered(table, key, 0, MAX_PRESETS, PresetFields(), problems, other);
        return key == "presets";
    });
}

void SetItems(const S_Value *list, S_PresetItem *items, int &count)
{
    if (!list)
        return;
    count = 0;
    for (const S_Value &item : list->elements) {
        items[count].typeId = static_cast<int>(item.elements[0].integer);
        items[count++].count = static_cast<int>(item.elements[1].integer);
    }
}

}  // namespace

void loadout_table::Change(std::vector<S_LoadoutPreset *> &presets, std::vector<std::string> &problems)
{
    const S_Value values = data_tables::Read("loadouts", &CheckPresets, problems, {{"presets"}, "name"});
    const int original = static_cast<int>(presets.size());
    const auto at = [&](int number) -> S_LoadoutPreset & { return *presets[static_cast<size_t>(number)]; };
    table_records::S_Records records;
    records.what = "kit";
    records.has = [=](int number) { return number < original; };
    // (What is between the old ones and a new one is for no game: no menu shows it.)
    records.add = [&](int number) {
        while (presets.size() <= static_cast<size_t>(number))
            presets.push_back(new S_LoadoutPreset());
    };
    // (No names: the missions' kits go by the numbers, and another name is a kit renamed.)
    records.copy = [&](int from, int to) { at(to) = at(from); };
    records.change = [&](int number, const S_Value &value) {
        S_LoadoutPreset &preset = at(number);
        // (The original shows a kit's text for its name: a new name alone takes its place.)
        if (value.Find("name"))
            preset.textId = -1;
        Apply(preset, &value, PresetFields());
        SetItems(value.Find("belt"), preset.belt, preset.beltCount);
        SetItems(value.Find("pack"), preset.backpackItems, preset.backpackCount);
        if (const S_Value *uses = value.Find("uses")) {
            preset.flags = 0;
            for (const S_Value &one : uses->elements)
                preset.flags |= FindUse(one)->flag;
        }
    };
    table_records::Change(records, values.Find("presets"), "presets", MAX_PRESETS, problems);
}
