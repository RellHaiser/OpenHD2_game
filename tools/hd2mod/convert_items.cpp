// Tables\items.sav and Tables\hdmaterials.def (see convert.h). Their fields are those the game is built with: item_fields.inc
// and material_fields.inc.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "convert.h"

namespace {

constexpr int ITEM_SLOTS = 500;
constexpr size_t STREAM = 500;
constexpr size_t COMPONENTS_OFFSET = 0x80;
constexpr size_t RESERVED = 0x20;                       // after the components

enum E_Part {
    PART_HEAD, PART_WEAPON, PART_AMMO, PART_ANIMATED, PART_STATIC,
    PART_MELEE, PART_MINE, PART_PROJECTILE, PART_FIREARM, PART_SCOPE, PART_UNIFORM, PART_MEDKIT, PART_BACKPACK, PART_HEADGEAR, PART_SPECIAL,
};
enum E_Type { TYPE_STRING20, TYPE_STRING8, TYPE_NOTE, TYPE_INT, TYPE_FLOAT, TYPE_BOOL };

struct S_ItemField {
    E_Part part;
    const char *key;
    E_Type type;
    size_t offset;
    double start;                                       // a new item's value
    const char *names;
};
const S_ItemField ITEM_FIELDS[] = {
#define ITEM_FIELD(part, key, type, offset, start, names, use) {PART_##part, key, TYPE_##type, offset, start, #names},
#include "game/item_fields.inc"
};

struct S_Component {
    E_Part part;
    const char *key;
    size_t size;
};
const S_Component COMPONENTS[] = {
#define ITEM_COMPONENT(part, key, size) {PART_##part, key, size},
#include "game/item_fields.inc"
};
constexpr int COMPONENT_COUNT = sizeof COMPONENTS / sizeof COMPONENTS[0];

struct S_Name {
    const char *names;
    const char *name;
    int number;
};
const S_Name NAMES[] = {
#define ITEM_NAME(names, name, number) {#names, name, number},
#include "game/item_fields.inc"
};

struct S_RecordType {
    const char *name;
    E_Part part;
};
const S_RecordType RECORD_TYPES[] = {{"ammo", PART_AMMO}, {"animated", PART_ANIMATED}, {"static", PART_STATIC}};

// Its fields: a weapon's component begins with those that all weapons have.
template <class F> void ForFields(E_Part part, F function)
{
    if (part == PART_MELEE || part == PART_MINE || part == PART_PROJECTILE || part == PART_FIREARM)
        ForFields(PART_WEAPON, function);
    for (const S_ItemField &field : ITEM_FIELDS) {
        if (field.part == part)
            function(field);
    }
}

std::string IntText(const S_ItemField &field, int value)
{
    for (const S_Name &name : NAMES) {
        if (name.number == value && std::string(name.names) == field.names)
            return Quoted(name.name);
    }
    return std::to_string(value);
}

// The value at the start of `data`; empty for one that cannot be written.
std::string ItemValue(const S_ItemField &field, Bytes data, const std::string &where, int codePage, Problems &problems)
{
    switch (field.type) {
    case TYPE_FLOAT:
        if (!std::isfinite(Get<float>(data))) {
            problems.push_back(where + "." + field.key + " is not a number: left out");
            return "";
        }
        return NumberText(Get<float>(data));
    case TYPE_INT:
        return IntText(field, Get<int32_t>(data));
    case TYPE_BOOL:
        return FlagText(Get<char>(data) != 0);
    default:
        break;
    }
    const Bytes text = UpToNul(Part(data, 0, field.type == TYPE_STRING8 ? 8 : 20));
    if (field.type == TYPE_NOTE)
        return NoteText(text, codePage);
    if (!IsPlain(text) || (field.type == TYPE_STRING20 && text.size() > 19)) {
        problems.push_back(where + "." + field.key + " is not a name of plain characters: left out");
        return "";
    }
    return Quoted(std::string(text));
}

// An item: its own values, and those of its components in tables.
using Items = std::map<int, S_Values>;
struct S_Item {
    int record = 0;
    S_Values own;
    std::vector<std::pair<const S_Component *, S_Values>> components;
};
using ItemMap = std::map<int, S_Item>;

ItemMap ReadItems(Bytes data, int codePage, Problems &problems)
{
    ItemMap items;
    size_t at = 0;
    for (int type = 0; type < ITEM_SLOTS && at + 4 <= data.size(); ++type) {
        if (Get<int32_t>(data, at) == 0) {
            at += 4;
            continue;
        }
        if (at + 8 > data.size())
            break;
        const std::string where = "items." + std::to_string(type);
        const int record = Get<int32_t>(data, at + 4);
        at += 8;
        if (record < 0 || record > 2) {
            problems.push_back(where + ": no item, its record type is " + std::to_string(record) + " (the game skips 8 bytes)");
            continue;
        }
        const Bytes stream = Part(data, at, STREAM);
        at += STREAM;
        if (stream.size() < STREAM) {
            problems.push_back(where + ": the file ends in it");
            break;
        }
        const auto add = [&](S_Values &values, E_Part part, size_t offset, const std::string &name) {
            ForFields(part, [&](const S_ItemField &field) {
                const std::string text = ItemValue(field, Part(stream, offset + field.offset), name, codePage, problems);
                if (!text.empty())
                    values.Set(field.key, text);
            });
        };
        S_Item item;
        item.record = record;
        item.own.Set("record", Quoted(RECORD_TYPES[record].name));
        item.own.Set("components", "");
        std::vector<std::string> keys;
        size_t offset = COMPONENTS_OFFSET;
        for (int place = 0; place < 2; ++place) {
            const int kind = Get<int32_t>(stream, offset);
            offset += 4;
            if (kind >= 1 && kind <= COMPONENT_COUNT) {
                const S_Component &component = COMPONENTS[kind - 1];
                if (!item.components.empty() && item.components[0].first == &component) {
                    problems.push_back(where + " has two components " + component.key + ": the second is left out");
                } else {
                    keys.push_back(Quoted(component.key));
                    item.components.push_back({&component, {}});
                    add(item.components.back().second, component.part, offset, where + "." + component.key);
                }
                offset += component.size;
            } else if (kind != 0) {
                problems.push_back(where + " has a component of the unknown kind " + std::to_string(kind) + ": left out");
            }
        }
        item.own.Set("components", ListText(keys));
        add(item.own, PART_HEAD, 0, where);
        add(item.own, RECORD_TYPES[record].part, offset + RESERVED, where);
        items[type] = std::move(item);
    }
    return items;
}

// What the game gives a new part.
void AddStartValues(S_Values &values, E_Part part)
{
    ForFields(part, [&](const S_ItemField &field) {
        values.Set(field.key, field.type == TYPE_FLOAT ? NumberText(static_cast<float>(field.start))
                              : field.type == TYPE_INT ? IntText(field, static_cast<int>(field.start))
                              : field.type == TYPE_BOOL ? FlagText(field.start != 0.0) : "\"\"");
    });
}

const S_Values *FindComponent(const S_Item &item, const S_Component *component)
{
    for (const auto &one : item.components) {
        if (one.first == component)
            return &one.second;
    }
    return nullptr;
}

S_Values Changed(const S_Values &values, const S_Values &old)
{
    S_Values changed;
    for (const S_Entry &entry : values.entries) {
        const S_Entry *before = old.Find(entry.key);
        if (!before || before->text != entry.text)
            changed.entries.push_back(entry);
    }
    return changed;
}

// What the game starts from when it changes `old` into an item of `item`'s record and components: another record's values
// and a component that it had not start anew.
S_Item StartOf(const S_Item &item, const S_Item &old)
{
    S_Item start = old;
    if (item.record != old.record) {
        ForFields(RECORD_TYPES[old.record].part, [&](const S_ItemField &field) { start.own.Remove(field.key); });
        AddStartValues(start.own, RECORD_TYPES[item.record].part);
    }
    start.components.clear();
    for (const auto &component : item.components) {
        start.components.push_back({component.first, {}});
        if (const S_Values *before = FindComponent(old, component.first))
            start.components.back().second = *before;
        else
            AddStartValues(start.components.back().second, component.first->part);
    }
    return start;
}

void AddItem(Sections &sections, int type, const S_Values &own, const std::vector<std::pair<const S_Component *, S_Values>> &components)
{
    const std::vector<std::string> path = {"items", std::to_string(type)};
    if (!own.entries.empty())
        sections.push_back({path, own});
    for (const auto &component : components) {
        if (!component.second.entries.empty())
            sections.push_back({{path[0], path[1], component.first->key}, component.second});
    }
}

// --- materials ---------------------------------------------------------------------------------------------------------

constexpr size_t MATERIAL_RECORD = 0x100;
constexpr size_t MATERIAL_NAME = 0x20;
constexpr size_t MATERIALS = 256;
constexpr size_t WITHOUT_KEY = 0x60, WITHOUT_KEY_END = 0xD8;   // 0 in every known table; nothing reads it

enum E_MaterialType { MATERIAL_NOTE, MATERIAL_INT, MATERIAL_FLOAT, MATERIAL_COST };
struct S_MaterialField {
    const char *key;
    E_MaterialType type;
    size_t offset;
};
const S_MaterialField MATERIAL_FIELDS[] = {
#define MATERIAL_FIELD(key, type, offset, start, use) {key, MATERIAL_##type, offset},
#include "game/material_fields.inc"
};

std::vector<S_Values> ReadMaterials(Bytes data, int codePage, Problems &problems)
{
    if (const size_t rest = data.size() % MATERIAL_RECORD)
        problems.push_back("the file ends within a material: its last " + std::to_string(rest) + " bytes are left out");
    std::vector<S_Values> materials;
    for (size_t number = 0; number < std::min(data.size() / MATERIAL_RECORD, MATERIALS); ++number) {
        const Bytes record = data.substr(number * MATERIAL_RECORD, MATERIAL_RECORD);
        const std::string where = "materials." + std::to_string(number);
        if (record.substr(WITHOUT_KEY, WITHOUT_KEY_END - WITHOUT_KEY).find_first_not_of('\0') != Bytes::npos)
            problems.push_back(where + " has values between 0x60 and 0xd8, which have no key: left out");
        S_Values values;
        for (const S_MaterialField &field : MATERIAL_FIELDS) {
            const int value = Get<int32_t>(record, field.offset);
            if (field.type == MATERIAL_NOTE)
                values.Set(field.key, NoteText(UpToNul(record.substr(field.offset, MATERIAL_NAME)), codePage));
            else if (field.type != MATERIAL_FLOAT)
                values.Set(field.key, field.type == MATERIAL_COST && value == -1 ? "\"impenetrable\"" : std::to_string(value));
            else if (std::isfinite(Get<float>(record, field.offset)))
                values.Set(field.key, NumberText(Get<float>(record, field.offset)));
            else
                problems.push_back(where + "." + field.key + " is not a number: left out");
        }
        materials.push_back(std::move(values));
    }
    if (data.size() / MATERIAL_RECORD > MATERIALS)
        problems.push_back("there are more than 256 materials: the rest is left out, no surface can have them");
    return materials;
}

}  // namespace

S_Converted ConvertItems(const Files &files, const Files *base, int codePage)
{
    S_Converted made;
    made.what = "items";
    const ItemMap items = ReadItems(TheFile(files, "items.sav"), codePage, made.problems);
    if (items.empty())
        throw S_Stop{"no items in it"};
    Problems none;
    const ItemMap others = base ? ReadItems(TheFile(*base, "items.sav"), codePage, none) : ItemMap();
    std::set<int> types;
    for (const ItemMap *map : {&items, &others}) {
        for (const auto &item : *map)
            types.insert(item.first);
    }
    bool kept = false;
    for (const int type : types) {
        const auto item = items.find(type), other = others.find(type);
        const size_t before = made.sections.size();
        if (item == items.end()) {
            S_Values gone;
            gone.Set("present", "false");
            AddItem(made.sections, type, gone, {});
        } else if (other == others.end()) {
            AddItem(made.sections, type, item->second.own, item->second.components);
        } else {
            const S_Item start = StartOf(item->second, other->second);
            std::vector<std::pair<const S_Component *, S_Values>> changes;
            for (size_t i = 0; i < start.components.size(); ++i) {
                changes.push_back({start.components[i].first, Changed(item->second.components[i].second, start.components[i].second)});
                kept |= start.components[i].second.entries.size() != item->second.components[i].second.entries.size();
            }
            AddItem(made.sections, type, Changed(item->second.own, start.own), changes);
            kept |= start.own.entries.size() != item->second.own.entries.size();
        }
        made.count += made.sections.size() > before;
    }
    if (kept)
        made.problems.push_back("What is left out keeps the value that it has in the other table");
    return made;
}

S_Converted ConvertMaterials(const Files &files, const Files *base, int codePage)
{
    S_Converted made;
    made.what = "materials";
    const std::vector<S_Values> materials = ReadMaterials(TheFile(files, "hdmaterials.def"), codePage, made.problems);
    if (materials.empty())
        throw S_Stop{"no materials in it"};
    Problems none;
    const std::vector<S_Values> others = base ? ReadMaterials(TheFile(*base, "hdmaterials.def"), codePage, none) : std::vector<S_Values>();
    if (materials.size() < others.size())
        made.problems.push_back("the table has " + std::to_string(materials.size()) + " materials, the other " + std::to_string(others.size()) +
                                ": a file cannot take any away");
    for (size_t number = 0; number < materials.size(); ++number) {
        const S_Values changed = Changed(materials[number], number < others.size() ? others[number] : S_Values());
        if (!changed.entries.empty())
            made.sections.push_back({{"materials", std::to_string(number)}, changed});
    }
    made.count = made.sections.size();
    return made;
}
