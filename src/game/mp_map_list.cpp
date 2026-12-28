// The map list and OpenHD2's changes of it (see mp_map_list.h).
#include "common/crt.h"
#include "game/mp_map_list.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <utility>

#include "game/compat_112.h"
#include "game/data_tables.h"
#include "game/table_check.h"
#include "game/xml_node.h"

namespace mp_map_list {

const char *const GAME_TYPES[MP_GAME_TYPES] = {"deathmatch", "occupation", "objectives", "cooperative"};

namespace {

using namespace table_check;
using toml_file::S_Value;

// The map list's files: the current directory's first.
const char *const MAP_LIST_FILES[] = {"mpmaplist.txt", "GameData\\mpmaplist.txt"};
// GAMESTYLE's types (compared with their case) and the list each fills.
struct S_GameStyle {
    const char *name;
    int type;
};
const S_GameStyle GAME_STYLES[] = {
    {"deathmatch", 0}, {"hd2multiplayer", 2}, {"teamplay", 1}, {"cooperative", 3},
};
// A MAP short of its name or directory gets this for both.
const char *const UNKNOWN_MAP = " UNKNOWN ";
// ALLOWEDITEMS' versions: below the first, the old list (the items' ids in the text); the second's
// ITEM elements (the original compares the double with these floats).
constexpr float OLD_ITEMS_VERSION = 1e-8f;
constexpr float ITEMS_VERSION = 0.1f;
constexpr double VERSION_TOLERANCE = 1e-8;

// An attribute's number (atoi), -1 without the attribute.
int IntAttribute(const C_XmlNode *node, const char *name)
{
    const char *value = node->GetAttribute(name);
    return value ? std::atoi(value) : -1;
}

// The ITEMs among the element's (ALLOWEDITEMS version 0.1) appended to the map's items.
void LoadItems(C_XmlNode *node, C_MpMap *map)           // 0x006186e0 (ECX unused)
{
    for (C_XmlNode *item = node->Next(); item; item = node->Next()) {
        if (!item->IsNamed("ITEM"))
            continue;
        S_MpMapItem entry;
        entry.itemId = IntAttribute(item, "item_id");
        entry.count = IntAttribute(item, "item_num");
        entry.ammo = IntAttribute(item, "ammo_num");
        map->items.push_back(entry);
    }
}

// --- maps.toml: checking

const char *const EVERY_MAP = "every_map";
// The clients get an item's numbers and the planes' kinds in 8 bits, 255 of which is "none", the texts' in 16 with a sign, how
// many items and objectives there are in 8, and each text in up to 4 KB.
constexpr float MOST_BYTE = 254.0f;
constexpr float MOST_SHORT = 32767.0f;
constexpr size_t MOST_ENTRIES = 255;
constexpr size_t LONGEST_PRESETS = 0xFFF;
constexpr size_t LONGEST_NAME = 63;

// The sides of an objective, by S_MpMapObjective::team.
const char *const SIDES[] = {"axis", "allied", "none"};
constexpr int SIDE_ALLIED = 1, SIDE_NONE = 2;

int IndexIn(const char *const *names, int count, const std::string &name)
{
    for (int i = 0; i < count; ++i) {
        if (name == names[i])
            return i;
    }
    return -1;
}

int GameType(const std::string &name) { return IndexIn(GAME_TYPES, MP_GAME_TYPES, name); }

// Names of maps, folders and presets: a server's commands have them as they are, the list of presets between quotes.
bool IsPlainName(const std::string &name)
{
    S_Value value;
    value.kind = toml_file::TEXT;
    value.text = name;
    return !name.empty() && IsName(value, LONGEST_NAME) && name.find('"') == std::string::npos;
}
bool IsPlainName(const S_Value &value) { return value.kind == toml_file::TEXT && IsPlainName(value.text); }

bool IsWhole(const S_Value &value, float largest)
{
    return value.kind == toml_file::INTEGER && IsNumberIn(value, -1.0f, largest);
}

std::string WholeText(float largest) { return "a whole number from -1 (none) to " + NumberText(largest); }

// An item of a map: how many, or how many and how much ammunition, or false.
bool IsItem(const S_Value &value)
{
    if (value.kind == toml_file::ARRAY) {
        return value.elements.size() == 2 && std::all_of(value.elements.begin(), value.elements.end(),
                                                         [](const S_Value &number) { return IsWhole(number, MOST_BYTE); });
    }
    return IsWhole(value, MOST_BYTE) || (value.kind == toml_file::FLAG && !value.flag);
}

bool CheckItems(S_Value &items, const std::string &name, Problems &problems)
{
    if (!IsTable(items, name, problems))
        return false;
    Keep(items, [&](const std::string &key, S_Value &value) {
        const std::string item = name + "." + key;
        if (EntryNumber(key, MAX_ITEM_TYPES) < 0) {
            Say(problems, value, item, "is not an item: 0 to " + std::to_string(MAX_ITEM_TYPES - 1));
            return false;
        }
        return IsRight(IsItem(value), value, item,
                       "how many there are, as 1, or that and how much ammunition, as [1, 20] (up to " + NumberText(MOST_BYTE) +
                           " each), or false", problems);
    });
    return true;
}

// axis and allied, each a whole number.
bool CheckSides(S_Value &sides, const std::string &name, float largest, Problems &problems)
{
    if (!IsTable(sides, name, problems))
        return false;
    Keep(sides, [&](const std::string &key, S_Value &value) {
        const std::string side = name + "." + key;
        if (key != "axis" && key != "allied") {
            Say(problems, value, side, "is not known");
            return false;
        }
        return IsRight(IsWhole(value, largest), value, side, WholeText(largest), problems);
    });
    return true;
}

// (A wrong one leaves the whole list out: the missions know the objectives by their places in it.)
bool CheckObjectives(S_Value &objectives, const std::string &name, Problems &problems)
{
    if (!IsRight(objectives.kind == toml_file::ARRAY && objectives.elements.size() <= MOST_ENTRIES &&
                     std::all_of(objectives.elements.begin(), objectives.elements.end(),
                                 [](const S_Value &objective) { return objective.kind == toml_file::TABLE; }),
                 objectives, name, "a list of up to " + std::to_string(MOST_ENTRIES) + " tables", problems))
        return false;
    bool right = true;
    for (size_t i = 0; i < objectives.elements.size(); ++i) {
        const std::string objective = name + "[" + std::to_string(i) + "]";
        for (const toml_file::S_Entry &entry : objectives.elements[i].entries) {
            const std::string value = objective + "." + entry.key;
            if (entry.key == "side") {
                right &= IsRight(entry.value.kind == toml_file::TEXT &&
                                     IndexIn(SIDES, SIDE_NONE + 1, entry.value.text) >= 0,
                                 entry.value, value, "\"allied\", \"axis\" or \"none\"", problems);
            } else if (entry.key == "allied_text" || entry.key == "axis_text" || entry.key == "points" ||
                       entry.key == "vip_uniform") {
                right &= IsRight(IsWhole(entry.value, MOST_SHORT), entry.value, value, WholeText(MOST_SHORT), problems);
            } else {
                Say(problems, entry.value, value, "is not known");
            }
        }
    }
    return right;
}

bool CheckPresets(const S_Value &presets, const std::string &name, Problems &problems)
{
    size_t length = 0;
    for (const S_Value &preset : presets.elements)
        length += preset.text.size() + 3;               // (its quotes and a space)
    return IsRight(presets.kind == toml_file::ARRAY && length <= LONGEST_PRESETS &&
                       std::all_of(presets.elements.begin(), presets.elements.end(),
                                   [](const S_Value &preset) { return IsPlainName(preset); }),
                   presets, name, "a list of presets' names, as [\"Allied gunner\", \"Axis gunner\"]", problems);
}

bool CheckMapValue(const std::string &key, S_Value &value, const std::string &name, Problems &problems)
{
    if (key == "directory" || key == "like") {
        return IsRight(IsPlainName(value), value, name,
                       key == "like" ? "a map's name" : "the name of a folder in Missions", problems);
    }
    if (key == "present" || key == "frontline")
        return IsRight(value.kind == toml_file::FLAG, value, name, "true or false", problems);
    if (key == "description")
        return IsRight(IsWhole(value, MOST_SHORT), value, name, WholeText(MOST_SHORT), problems);
    if (key == "aircraft")
        return CheckSides(value, name, MOST_BYTE, problems);
    if (key == "balance")
        return CheckSides(value, name, 100.0f, problems);
    if (key == "objectives")
        return CheckObjectives(value, name, problems);
    if (key == "presets")
        return CheckPresets(value, name, problems);
    if (key == "items")
        return CheckItems(value, name, problems);
    Say(problems, value, name, "is not known");
    return false;
}

// "objectives.\"MG34 Stand\""
std::string MapText(int type, const std::string &name) { return std::string(GAME_TYPES[type]) + ".\"" + name + "\""; }

void CheckMaps(S_Value &layer, Problems &problems)
{
    Keep(layer, [&](const std::string &section, S_Value &table) {
        const int type = GameType(section);
        if (type < 0 && section != EVERY_MAP) {
            Say(problems, table, section, "is not known");
            return false;
        }
        if (!IsTable(table, section, problems))
            return false;
        Keep(table, [&](const std::string &key, S_Value &value) {
            if (type < 0) {
                if (key == "items")
                    return CheckItems(value, section + "." + key, problems);
                Say(problems, value, section + "." + key, "is not known");
                return false;
            }
            const std::string name = MapText(type, key);
            if (!IsPlainName(key)) {
                Say(problems, value, name, "is not a map's name: up to " + std::to_string(LONGEST_NAME) +
                                               " plain characters without quotes");
                return false;
            }
            if (!IsTable(value, name, problems))
                return false;
            Keep(value, [&](const std::string &part, S_Value &one) {
                return CheckMapValue(part, one, name + "." + part, problems);
            });
            return true;
        });
        return true;
    });
}

// --- taking over

// The entries in the order of the files, each file's by the lines. (The tree has them by their names.)
std::vector<const toml_file::S_Entry *> InFileOrder(const S_Value &table)
{
    std::vector<const std::string *> files;
    std::vector<std::pair<std::pair<size_t, int>, const toml_file::S_Entry *>> placed;
    for (const toml_file::S_Entry &entry : table.entries) {
        const std::string *const file = entry.value.file.get();
        const size_t at = static_cast<size_t>(std::find(files.begin(), files.end(), file) - files.begin());
        if (at == files.size())
            files.push_back(file);
        placed.push_back({{at, entry.value.line}, &entry});
    }
    std::stable_sort(placed.begin(), placed.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    std::vector<const toml_file::S_Entry *> entries;
    for (const auto &one : placed)
        entries.push_back(one.second);
    return entries;
}

// (As C_MpGameSetup::FindMap: case ignored, the last first.)
C_MpMap *Find(const S_MpMapGroup &group, const std::string &name)
{
    for (size_t i = group.maps.size(); i-- > 0;) {
        if (_stricmp(name.c_str(), group.maps[i]->GetName()) == 0)
            return group.maps[i];
    }
    return nullptr;
}

// An item that is there keeps its place, a new one comes before the first of a higher number, as in the original's lists: of two
// weapons with the same ammunition, the first one's amount counts (C_GameMenu).
void ChangeItems(C_MpMap &map, const S_Value &changes)
{
    std::map<int, const S_Value *> byNumber;
    for (const toml_file::S_Entry &entry : changes.entries)
        byNumber[EntryNumber(entry.key, MAX_ITEM_TYPES)] = &entry.value;
    for (const auto &change : byNumber) {
        const int number = change.first;
        const S_Value &value = *change.second;
        const auto isIt = [number](const S_MpMapItem &item) { return item.itemId == number; };
        auto place = std::find_if(map.items.begin(), map.items.end(), isIt);
        if (value.kind != toml_file::FLAG) {
            if (place == map.items.end()) {
                place = std::find_if(map.items.begin(), map.items.end(),
                                     [number](const S_MpMapItem &item) { return item.itemId > number; });
                place = map.items.insert(place, S_MpMapItem());
            }
            const bool both = value.kind == toml_file::ARRAY;
            *place = {number, static_cast<int>(both ? value.elements[0].integer : value.integer),
                      both ? static_cast<int>(value.elements[1].integer) : -1};
            ++place;
        }
        map.items.erase(std::remove_if(place, map.items.end(), isIt), map.items.end());
    }
}

S_MpMapObjective ObjectiveOf(const S_Value &value)
{
    const auto number = [&value](const char *key, int none) {
        const S_Value *found = value.Find(key);
        return found ? static_cast<int>(found->integer) : none;
    };
    S_MpMapObjective objective;
    objective.axisText = number("axis_text", -1);
    objective.alliedText = number("allied_text", -1);
    objective.points = number("points", 0);
    objective.type = value.Find("vip_uniform") ? 1 : -1;
    objective.vipUniform = number("vip_uniform", -1);
    const S_Value *side = value.Find("side");
    const int team = side ? IndexIn(SIDES, SIDE_NONE + 1, side->text) : SIDE_ALLIED;
    objective.team = team == SIDE_NONE ? -1 : team;
    return objective;
}

void ChangeSides(const S_Value &changes, int &axis, int &allied)
{
    if (const S_Value *value = changes.Find("axis"))
        axis = static_cast<int>(value->integer);
    if (const S_Value *value = changes.Find("allied"))
        allied = static_cast<int>(value->integer);
}

void ChangeMap(C_MpMap &map, const S_Value &changes)
{
    if (const S_Value *value = changes.Find("directory"))
        map.directory = value->text.c_str();
    if (const S_Value *value = changes.Find("frontline"))
        map.frontline = value->flag ? 1 : 0;
    if (const S_Value *value = changes.Find("description"))
        map.description = static_cast<int>(value->integer);
    if (const S_Value *value = changes.Find("aircraft"))
        ChangeSides(*value, map.aircraftAxis, map.aircraftAllied);
    if (const S_Value *value = changes.Find("balance"))
        ChangeSides(*value, map.balancedAxis, map.balancedAllied);
    if (const S_Value *value = changes.Find("objectives")) {
        map.objectives.clear();
        for (const S_Value &objective : value->elements)
            map.objectives.push_back(ObjectiveOf(objective));
    }
    if (const S_Value *value = changes.Find("presets")) {
        std::string presets;
        for (const S_Value &preset : value->elements)
            presets += (presets.empty() ? "\"" : " \"") + preset.text + "\"";
        map.presets = presets.c_str();
    }
    if (const S_Value *value = changes.Find("items"))
        ChangeItems(map, *value);
}

// What `like` takes over. (Not what is the map's own: its folder, objectives and description.)
void CopyRules(C_MpMap &map, const C_MpMap &other)
{
    map.items = other.items;
    map.presets = other.presets;
    map.aircraftAxis = other.aircraftAxis;
    map.aircraftAllied = other.aircraftAllied;
    map.balancedAxis = other.balancedAxis;
    map.balancedAllied = other.balancedAllied;
}

}  // namespace

bool ReadOriginal(S_MpMapGroup (&maps)[MP_GAME_TYPES])
{
    C_XmlNode root;
    if (!root.Load(MAP_LIST_FILES[0]) && !root.Load(MAP_LIST_FILES[1]))
        return false;

    if (root.Next()->IsNamed("MAP_LIST")) {
        S_MpMapGroup *group = nullptr;
        C_MpMap *map = nullptr;
        // The old ALLOWEDITEMS' last id (the original's is not initialised before the first).
        int itemId = 0;
        for (C_XmlNode *node = root.Next(); node; node = root.Next()) {
            if (node->IsNamed("GAMESTYLE")) {
                // (A GAMESTYLE without a type: the original compares a null pointer.)
                const char *type = node->GetAttribute("type");
                const S_GameStyle *style = nullptr;
                for (const S_GameStyle &known : GAME_STYLES)
                    if (type && std::strcmp(type, known.name) == 0) {
                        style = &known;
                        break;
                    }
                if (!style)
                    break;
                group = &maps[style->type];
            } else if (node->IsNamed("MAP")) {
                if (!group)
                    break;
                const char *name = node->GetAttribute("name");
                const char *directory = node->GetAttribute("dir");
                // (The original formats the attributes, as C_fstr's format.)
                if (name && directory) {
                    map = new C_MpMap(C_str(name), C_str(directory));
                    const char *mode = node->GetAttribute("mode");
                    map->frontline = mode && _stricmp(mode, "FRONTLINE") == 0 ? 1 : 0;
                } else {
                    map = new C_MpMap(C_str(UNKNOWN_MAP), C_str(UNKNOWN_MAP));
                }
                map->description = IntAttribute(node, "desc");
                group->maps.push_back(map);
            } else if (node->IsNamed("OBJECTIVE")) {
                S_MpMapObjective objective;
                objective.alliedText = IntAttribute(node, "allied_text");
                objective.axisText = IntAttribute(node, "axis_text");
                objective.points = IntAttribute(node, "value");
                objective.vipUniform = -1;
                objective.team = -1;
                const char *type = node->GetAttribute("type");
                if (type && _stricmp(type, "VIP") == 0) {
                    objective.type = 1;
                    objective.vipUniform = IntAttribute(node, "vip_uniform_id");
                } else {
                    objective.type = -1;
                }
                const char *side = node->GetAttribute("side");
                if (!side || _stricmp(side, "ALLIED") == 0)
                    objective.team = 1;
                else if (_stricmp(side, "AXIS") == 0)
                    objective.team = 0;
                // Fix: before any MAP, nothing (the original adds it to a null map).
                if (map)
                    map->AddObjective(objective);
            } else if (node->IsNamed("AIRCRAFTATACK")) {
                const char *allied = node->GetAttribute("allied");
                const char *axis = node->GetAttribute("axis");
                // Fix: before any MAP, nothing (the original writes through a null map).
                if (allied && map)
                    map->aircraftAllied = std::atoi(allied);
                if (axis && map)
                    map->aircraftAxis = std::atoi(axis);
            } else if (node->IsNamed("BALANCED")) {
                const char *allied = node->GetAttribute("allied");
                const char *axis = node->GetAttribute("axis");
                if (!allied || !axis)
                    break;
                if (map) {                          // (fix, as above)
                    map->balancedAllied = std::atoi(allied);
                    map->balancedAxis = std::atoi(axis);
                }
            } else if (node->IsNamed("ALLOWEDITEMS")) {
                const char *text = node->GetAttribute("version");
                const double version = text ? std::atof(text) : 0.0;
                if (version >= OLD_ITEMS_VERSION) {
                    if (std::fabs(version - ITEMS_VERSION) < VERSION_TOLERANCE && map)   // (fix: map)
                        LoadItems(node, map);
                    continue;
                }
                // The old list: the ids in the text, separated by spaces. (As the original: a sign is not
                // skipped (a negative id repeats for ever); spaces at the end add the last id again.)
                const char *p = node->GetText().c_str();
                while (*p != '\0') {
                    while (std::isspace(static_cast<unsigned char>(*p)))
                        ++p;
                    if (std::sscanf(p, "%d", &itemId) == 0)
                        break;
                    if (map)                        // (fix, as above)
                        map->items.push_back({itemId, -1, -1});
                    while (std::isdigit(static_cast<unsigned char>(*p)))
                        ++p;
                }
            } else if (node->IsNamed("ALLOWEDPRESETS")) {
                if (map)                            // (fix, as above)
                    map->presets = C_str(node->GetText().c_str());
            } else if (!node->IsNamed("ZONEGRAPH")) {
                break;
            }
        }
    }
    return true;
}

void Change(S_MpMapGroup (&maps)[MP_GAME_TYPES], std::vector<std::string> &problems)
{
    const S_Value values = data_tables::Read("maps", &CheckMaps, problems,
                                             {{GAME_TYPES[0], GAME_TYPES[1], GAME_TYPES[2], GAME_TYPES[3]}, "directory"});
    struct S_Change {
        int type;
        C_MpMap *map;
        std::string name;                               // for messages
        const S_Value *values;
    };
    // (Two mods can write a map's name in other letters, large and small: then there are two changes of it.)
    std::vector<S_Change> changes;
    for (int type = 0; type < MP_GAME_TYPES; ++type) {
        const S_Value *section = values.Find(GAME_TYPES[type]);
        if (!section)
            continue;
        for (const toml_file::S_Entry *entry : InFileOrder(*section)) {
            const std::string name = MapText(type, entry->key);
            C_MpMap *map = Find(maps[type], entry->key);
            if (!map) {
                const S_Value *directory = entry->value.Find("directory"), *present = entry->value.Find("present");
                // (One for another mod's map is not to make one when that mod is not there.)
                if (!directory) {
                    if (!present || present->flag)
                        Say(problems, entry->value, name, "is a new map and has no \"directory\"");
                    continue;
                }
                map = new C_MpMap(C_str(entry->key.c_str()), C_str(directory->text.c_str()));
                maps[type].maps.push_back(map);
            }
            changes.push_back({type, map, name, &entry->value});
        }
    }

    if (const S_Value *every = values.Find(EVERY_MAP)) {
        if (const S_Value *items = every->Find("items")) {
            for (S_MpMapGroup &group : maps) {
                for (C_MpMap *map : group.maps)
                    ChangeItems(*map, *items);
            }
        }
    }

    // (One that is like another has what the other has in the end: that one first.)
    enum E_State { NOT_YET, UNDER_WAY, DONE };
    std::map<const C_MpMap *, E_State> states;
    const std::function<void(C_MpMap *)> change = [&](C_MpMap *map) {
        if (states[map] != NOT_YET)
            return;
        states[map] = UNDER_WAY;
        for (const S_Change &one : changes) {
            if (one.map != map)
                continue;
            if (const S_Value *like = one.values->Find("like")) {
                // "Africa1" of the same game type, or "occupation.Africa2".
                const size_t point = like->text.find('.');
                const int type = point == std::string::npos ? -1 : GameType(like->text.substr(0, point));
                C_MpMap *other = type < 0 ? Find(maps[one.type], like->text) : Find(maps[type], like->text.substr(point + 1));
                if (other)
                    change(other);
                if (!other)
                    Say(problems, *like, one.name + ".like", "is not a map: \"" + like->text + "\"");
                else if (states[other] == UNDER_WAY)
                    Say(problems, *like, one.name + ".like", "goes round in a circle");
                else
                    CopyRules(*map, *other);
            }
            ChangeMap(*map, *one.values);
        }
        states[map] = DONE;
    };
    for (const S_Change &one : changes)
        change(one.map);

    std::vector<C_MpMap *> gone;
    for (const S_Change &one : changes) {
        const S_Value *present = one.values->Find("present");
        if (present && !present->flag)
            gone.push_back(one.map);
        else if (present)
            gone.erase(std::remove(gone.begin(), gone.end(), one.map), gone.end());
    }
    for (int type = 0; type < MP_GAME_TYPES; ++type) {
        std::vector<C_MpMap *> left;
        for (C_MpMap *map : maps[type].maps) {
            if (std::find(gone.begin(), gone.end(), map) != gone.end()) {
                delete map;
                continue;
            }
            // (More would garble what the clients get.)
            if (map->items.size() > MOST_ENTRIES) {
                problems.push_back(MapText(type, map->GetName()) + " allows " + std::to_string(map->items.size()) +
                                   " items: only the first " + std::to_string(MOST_ENTRIES) + " are used");
                map->items.resize(MOST_ENTRIES);
            }
            left.push_back(map);
        }
        maps[type].maps.swap(left);
    }
}

}  // namespace mp_map_list
