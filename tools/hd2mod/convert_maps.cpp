// mpmaplist.txt, the map list of network games (see convert.h), as mp_map_list.cpp reads it.
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <memory>
#include <optional>
#include <set>

#include "convert.h"

namespace {

struct S_Style {
    const char *type;                                   // in the list
    const char *name;                                   // in maps.toml
};
const S_Style STYLES[] = {{"deathmatch", "deathmatch"}, {"teamplay", "occupation"}, {"hd2multiplayer", "objectives"}, {"cooperative", "cooperative"}};
constexpr int ITEMS = 0x8000, BYTE_MOST = 254, SHORT_MOST = 32767, PERCENT = 100;
constexpr size_t MOST_ITEMS = 255, LONGEST_NAME = 63;
const char *const SIDES[2] = {"allied", "axis"};

using Amounts = std::pair<int, int>;                    // of the item and of its ammunition
using ItemList = std::vector<std::pair<int, Amounts>>;  // in their order
using ItemMap = std::map<int, Amounts>;
using ItemChanges = std::map<int, std::optional<Amounts>>;     // none: not allowed
using Objective = std::vector<std::pair<std::string, std::string>>;    // its values as TOML

struct S_Map {
    std::string directory;
    bool frontline = false;
    int description = -1;
    int aircraft[2] = {-1, -1}, balance[2] = {-1, -1};
    std::vector<Objective> objectives;
    std::vector<std::string> presets;
    ItemList items;
};
using Key = std::pair<std::string, std::string>;        // the type of the game and the name
struct S_List {
    std::vector<std::pair<Key, std::shared_ptr<S_Map>>> maps;   // in the list's order

    const S_Map *Find(const Key &key) const
    {
        for (const auto &map : maps) {
            if (map.first == key)
                return map.second.get();
        }
        return nullptr;
    }
};

bool IsSpace(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
std::string Lower(std::string text)
{
    for (char &c : text)
        c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
    return text;
}
std::string NameOf(const Key &key) { return key.first + "." + Quoted(key.second); }

// --- the list ------------------------------------------------------------------------------------------------------------------

using Attributes = std::map<std::string, std::string>;
struct S_Element {
    std::string name;
    Attributes attributes;
    std::string text;
};

Attributes ReadAttributes(const std::string &text)
{
    Attributes attributes;
    size_t at = 0;
    while (at < text.size()) {
        while (at < text.size() && IsSpace(text[at]))
            ++at;
        const size_t start = at;
        while (at < text.size() && !IsSpace(text[at]) && text[at] != '=')
            ++at;
        const std::string name = text.substr(start, at - start);
        while (at < text.size() && IsSpace(text[at]))
            ++at;
        if (at >= text.size() || text[at] != '=')
            continue;
        if (name.empty()) {
            ++at;
            continue;
        }
        const size_t open = text.find('"', at), close = open == std::string::npos ? open : text.find('"', open + 1);
        if (close == std::string::npos)
            break;
        attributes[name] = text.substr(open + 1, close - open - 1);
        at = close + 1;
    }
    return attributes;
}

// The elements after MAP_LIST in their order.
std::vector<S_Element> ReadElements(std::string text)
{
    for (size_t at = 0; (at = text.find("<!--", at)) != std::string::npos;) {
        const size_t end = text.find("-->", at + 4);
        if (end == std::string::npos)
            break;
        text.erase(at, end + 3 - at);
    }
    const size_t first = static_cast<size_t>(std::find_if_not(text.begin(), text.end(), IsSpace) - text.begin());
    if (text.compare(first, 2, "<?") == 0) {
        const size_t end = text.find("?>", first + 2);
        if (end != std::string::npos)
            text.erase(0, end + 2);
    }
    std::vector<S_Element> found;
    std::vector<std::string> opened;
    for (size_t at = 0; (at = text.find('<', at)) != std::string::npos;) {
        const bool closing = text.compare(at + 1, 1, "/") == 0;
        const size_t start = at + 1 + closing;
        size_t end = start;
        while (end < text.size() && !IsSpace(text[end]) && text[end] != '/' && text[end] != '>')
            ++end;
        const size_t close = text.find('>', end);
        if (end == start || close == std::string::npos) {
            ++at;
            continue;
        }
        const std::string name = text.substr(start, end - start);
        const size_t tag = at;
        at = close + 1;
        if (closing) {
            if (opened.empty() || opened.back() != name)
                throw S_Stop{"</" + name + "> in line " + std::to_string(std::count(text.begin(), text.begin() + static_cast<ptrdiff_t>(tag), '\n') + 1) +
                             " closes nothing: the game does not read such a list"};
            opened.pop_back();
            if (opened.empty())
                break;
            continue;
        }
        const bool empty = close > end && text[close - 1] == '/';
        S_Element element;
        element.name = name;
        element.attributes = ReadAttributes(text.substr(end, close - end - empty));
        if (!empty) {
            element.text = text.substr(at, text.find('<', at) - at);
            opened.push_back(name);
        }
        found.push_back(std::move(element));
    }
    if (!opened.empty() || found.empty() || found[0].name != "MAP_LIST")
        throw S_Stop{"not a map list"};
    found.erase(found.begin());
    return found;
}

// As C's atoi; -1 without the attribute.
int Number(const std::string &text) { return static_cast<int>(std::min(std::max(std::strtoll(text.c_str(), nullptr, 10), -2000000000LL), 2000000000LL)); }
int Number(const Attributes &attributes, const char *name)
{
    const auto found = attributes.find(name);
    return found == attributes.end() ? -1 : Number(found->second);
}
std::string Text(const Attributes &attributes, const char *name)
{
    const auto found = attributes.find(name);
    return found == attributes.end() ? std::string() : found->second;
}

int Within(int value, int largest, const std::string &where, Problems &problems)
{
    const int kept = std::min(std::max(value, -1), largest);
    if (kept != value)
        problems.push_back(where + ": " + std::to_string(value) + " is not from -1 to " + std::to_string(largest) + ": " + std::to_string(kept) + " in its place");
    return kept;
}

bool IsName(const std::string &name)
{
    return !name.empty() && name.size() <= LONGEST_NAME && IsPlain(name) && name.find('"') == std::string::npos;
}

Objective ReadObjective(const Attributes &attributes, const std::string &where, Problems &problems)
{
    Objective objective;
    const auto add = [&](const char *key, const char *attribute) {
        objective.push_back({key, std::to_string(Within(Number(attributes, attribute), SHORT_MOST, where + "." + key, problems))});
    };
    add("allied_text", "allied_text");
    add("axis_text", "axis_text");
    add("points", "value");
    if (Lower(Text(attributes, "type")) == "vip")
        add("vip_uniform", "vip_uniform_id");
    const std::string side = attributes.count("side") ? Lower(Text(attributes, "side")) : "allied";
    objective.push_back({"side", Quoted(side == SIDES[0] || side == SIDES[1] ? side : "none")});
    return objective;
}

void AddItem(S_Map &map, int item, int count, int ammunition, const std::string &where, Problems &problems)
{
    if (item < 0 || item >= ITEMS) {
        problems.push_back(where + " allows the item " + std::to_string(item) + ", which is not from 0 to 32767: left out");
    } else if (std::any_of(map.items.begin(), map.items.end(), [item](const auto &one) { return one.first == item; })) {
        problems.push_back(where + " allows the item " + std::to_string(item) + " twice: the first counts");
    } else {
        const std::string name = where + ", item " + std::to_string(item);
        count = Within(count, BYTE_MOST, name, problems);
        map.items.push_back({item, {count, Within(ammunition, BYTE_MOST, name, problems)}});
    }
}

void ReadPresets(S_Map &map, const std::string &text, const std::string &where, Problems &problems)
{
    map.presets.clear();
    std::string rest;
    bool right = true;
    for (size_t at = 0; at < text.size();) {
        const size_t open = text.find('"', at), close = open == std::string::npos ? open : text.find('"', open + 1);
        rest += text.substr(at, close == std::string::npos ? close : open - at);
        if (close == std::string::npos)
            break;
        const std::string preset = text.substr(open + 1, close - open - 1);
        if (IsName(preset))
            map.presets.push_back(preset);
        else
            right = false;
        at = close + 1;
    }
    if (!right || !std::all_of(rest.begin(), rest.end(), IsSpace))
        problems.push_back(where + ": its presets have something other than plain names between quotes, which is left out");
}

S_List ReadList(const std::string &file, Problems &problems)
{
    S_List list;
    const char *type = nullptr;
    std::shared_ptr<S_Map> map;
    std::string where;
    bool oldItems = false;
    for (const S_Element &element : ReadElements(file)) {
        const Attributes &attributes = element.attributes;
        const std::string &name = element.name;
        const auto style = std::find_if(std::begin(STYLES), std::end(STYLES), [&](const S_Style &one) { return Text(attributes, "type") == one.type; });
        if (name == "GAMESTYLE" && style != std::end(STYLES)) {
            type = style->name;
        } else if (name == "MAP" && type) {
            map = std::make_shared<S_Map>();
            map->directory = Text(attributes, "dir");
            map->frontline = Lower(Text(attributes, "mode")) == "frontline";
            map->description = Within(Number(attributes, "desc"), SHORT_MOST, "a description", problems);
            const Key key = {type, Text(attributes, "name")};
            where = NameOf(key);
            if (!IsName(key.second) || !IsName(map->directory)) {
                problems.push_back(where + ": its name or its directory is empty, has more than 63 characters or other than plain ones: left out");
                continue;
            }
            const auto same = std::find_if(list.maps.begin(), list.maps.end(), [&](const auto &other) {
                return other.first.first == key.first && Lower(other.first.second) == Lower(key.second);
            });
            if (same != list.maps.end()) {
                problems.push_back(where + " is there twice: the last counts");
                list.maps.erase(same);
            }
            list.maps.push_back({key, map});
        } else if (name == "OBJECTIVE") {
            if (map)
                map->objectives.push_back(ReadObjective(attributes, where + ".objectives", problems));
        } else if (name == "AIRCRAFTATACK" || name == "BALANCED") {
            const bool aircraft = name == "AIRCRAFTATACK";
            if (!aircraft && !(attributes.count(SIDES[0]) && attributes.count(SIDES[1]))) {
                problems.push_back(where + ": BALANCED is short of a side, where the game stops reading");
                break;
            }
            for (int side = 0; map && side < 2; ++side) {
                if (attributes.count(SIDES[side]))
                    (aircraft ? map->aircraft : map->balance)[side] =
                        Within(Number(attributes, SIDES[side]), aircraft ? BYTE_MOST : PERCENT,
                               where + (aircraft ? ".aircraft." : ".balance.") + SIDES[side], problems);
            }
        } else if (name == "ALLOWEDITEMS") {
            oldItems = Text(attributes, "version").find_first_not_of(" 0.") == std::string::npos;
            for (size_t at = 0; oldItems && map && at < element.text.size();) {
                while (at < element.text.size() && IsSpace(element.text[at]))
                    ++at;
                const size_t start = at;
                while (at < element.text.size() && !IsSpace(element.text[at]))
                    ++at;
                if (at > start)
                    AddItem(*map, Number(element.text.substr(start, at - start)), -1, -1, where, problems);
            }
        } else if (name == "ITEM") {
            if (map && !oldItems)
                AddItem(*map, Number(attributes, "item_id"), Number(attributes, "item_num"), Number(attributes, "ammo_num"), where, problems);
        } else if (name == "ALLOWEDPRESETS") {
            if (map)
                ReadPresets(*map, element.text, where, problems);
        } else if (name != "ZONEGRAPH") {
            problems.push_back(name + " after " + (where.empty() ? "the start" : where) + " is not known: the game stops reading there");
            break;
        }
    }
    for (const auto &one : list.maps) {
        if (one.second->items.size() > MOST_ITEMS)
            problems.push_back(NameOf(one.first) + " allows " + std::to_string(one.second->items.size()) + " items: the game takes 255");
    }
    return list;
}

// --- what is different -----------------------------------------------------------------------------------------------------------

ItemMap Sorted(const ItemList &items) { return ItemMap(items.begin(), items.end()); }

// As the game changes them: what is there keeps its place, a new one comes before the first of a higher number.
ItemList Changed(const ItemList &items, const ItemChanges &changes)
{
    ItemList result;
    std::set<int> there;
    for (const auto &item : items) {
        there.insert(item.first);
        const auto change = changes.find(item.first);
        if (change == changes.end())
            result.push_back(item);
        else if (change->second)
            result.push_back({item.first, *change->second});
    }
    for (const auto &change : changes) {
        if (!there.count(change.first) && change.second)
            result.insert(std::find_if(result.begin(), result.end(), [&](const auto &other) { return other.first > change.first; }),
                          {change.first, *change.second});
    }
    return result;
}

ItemChanges ChangesOf(const ItemMap &items, const ItemMap &wanted)
{
    ItemChanges changes;
    for (const auto &item : items) {
        if (!wanted.count(item.first))
            changes[item.first] = std::nullopt;
    }
    for (const auto &item : wanted) {
        const auto old = items.find(item.first);
        if (old == items.end() || old->second != item.second)
            changes[item.first] = item.second;
    }
    return changes;
}

S_Values ItemValues(const ItemChanges &changes)
{
    S_Values values;
    for (const auto &change : changes) {
        const std::string number = std::to_string(change.first);
        if (!change.second)
            values.Set(number, "false");
        else if (change.second->second == -1)
            values.Set(number, std::to_string(change.second->first));
        else
            values.Set(number, ListText({std::to_string(change.second->first), std::to_string(change.second->second)}));
    }
    return values;
}

// What makes `map` of `old`, but for its directory and its items.
void AddRules(S_Values &values, const S_Map &map, const S_Map &old)
{
    if (map.description != old.description)
        values.Set("description", std::to_string(map.description));
    if (map.frontline != old.frontline)
        values.Set("frontline", FlagText(map.frontline));
    const auto sides = [&](const char *key, const int *now, const int *before) {
        std::string text;
        for (int side = 0; side < 2; ++side) {
            if (now[side] != before[side])
                text += (text.empty() ? "" : ", ") + std::string(SIDES[side]) + " = " + std::to_string(now[side]);
        }
        if (!text.empty())
            values.Set(key, "{" + text + "}");
    };
    sides("aircraft", map.aircraft, old.aircraft);
    sides("balance", map.balance, old.balance);
    if (map.presets != old.presets) {
        std::vector<std::string> names;
        for (const std::string &preset : map.presets)
            names.push_back(Quoted(preset));
        values.Set("presets", ListText(names));
    }
    if (map.objectives == old.objectives)
        return;
    std::string text;
    for (const Objective &objective : map.objectives) {
        std::string line;
        for (const auto &value : objective) {
            if (value.first != "side" || value.second != "\"allied\"")
                line += (line.empty() ? "" : ", ") + value.first + " = " + value.second;
        }
        text += "    {" + line + "},\n";
    }
    values.Set("objectives", text.empty() ? "[]" : "[\n" + text + "]");
}

// The map of the other list that allows nearly the same as the new one: at most a third of the items is to be changed.
const std::pair<Key, std::shared_ptr<S_Map>> *Alike(const Key &key, const S_Map &map, const S_List &list, const S_List &base)
{
    const std::pair<Key, std::shared_ptr<S_Map>> *best = nullptr;
    size_t least = 0;
    bool otherType = false;
    const ItemMap items = Sorted(map.items);
    for (const auto &old : base.maps) {
        const auto there = std::find_if(list.maps.begin(), list.maps.end(), [&](const auto &one) { return one.first == old.first; });
        if (there == list.maps.end())
            continue;
        const size_t changes = ChangesOf(Sorted(there->second->items), items).size() + (there->second->presets != map.presets);
        const bool other = old.first.first != key.first;
        if (!best || changes < least || (changes == least && !other && otherType)) {
            best = &*there;
            least = changes;
            otherType = other;
        }
    }
    return best && least * 3 <= map.items.size() ? best : nullptr;
}

// What is the same in all maps, and is new or other in more than one that was there.
ItemChanges EveryMap(const S_List &list, const S_List &base)
{
    ItemChanges every;
    if (list.maps.empty())
        return every;
    std::vector<ItemMap> now, before;
    for (const auto &map : list.maps) {
        now.push_back(Sorted(map.second->items));
        if (const S_Map *old = base.Find(map.first))
            before.push_back(Sorted(old->items));
    }
    for (const auto &item : now[0]) {
        const auto has = [&item](const ItemMap &map) {
            const auto found = map.find(item.first);
            return found != map.end() && found->second == item.second;
        };
        if (std::all_of(now.begin(), now.end(), has) && std::count_if(before.begin(), before.end(), has) + 1 < static_cast<ptrdiff_t>(before.size()))
            every[item.first] = item.second;
    }
    return every;
}

}  // namespace

S_Converted ConvertMaps(const Files &files, const Files *base, int)
{
    S_Converted made;
    made.what = "maps";
    Problems none;
    const S_List list = ReadList(TheFile(files, "mpmaplist.txt"), made.problems);
    const S_List others = base ? ReadList(TheFile(*base, "mpmaplist.txt"), none) : S_List();
    const ItemChanges every = base ? EveryMap(list, others) : ItemChanges();
    if (!every.empty())
        made.sections.push_back({{"every_map", "items"}, ItemValues(every)});
    std::string moved;
    std::set<Key> changedMaps;
    for (const auto &one : list.maps) {
        const Key &key = one.first;
        const S_Map &map = *one.second;
        S_Values values;
        S_Map start;                                    // what the game begins with
        if (const S_Map *old = others.Find(key)) {
            start = *old;
            start.items = Changed(old->items, every);
            if (map.directory != old->directory)
                values.Set("directory", Quoted(map.directory));
        } else {
            values.Set("directory", Quoted(map.directory));
            const auto *other = base ? Alike(key, map, list, others) : nullptr;
            if (other) {
                const bool here = other->first.first == key.first && other->first.second.find('.') == std::string::npos;
                values.Set("like", Quoted(here ? other->first.second : other->first.first + "." + other->first.second));
                std::copy(std::begin(other->second->aircraft), std::end(other->second->aircraft), start.aircraft);
                std::copy(std::begin(other->second->balance), std::end(other->second->balance), start.balance);
                start.presets = other->second->presets;
                start.items = other->second->items;
            } else {
                start.items = Changed({}, every);
            }
        }
        AddRules(values, map, start);
        const ItemChanges changes = ChangesOf(Sorted(start.items), Sorted(map.items));
        const ItemList together = Changed(start.items, changes);
        if (Sorted(together) != Sorted(map.items))
            throw S_Stop{NameOf(key) + " is not the same when it is put together again"};
        if (together != map.items)
            moved += (moved.empty() ? "" : ", ") + NameOf(key);
        if (!values.entries.empty())
            made.sections.push_back({{key.first, key.second}, values});
        if (!changes.empty())
            made.sections.push_back({{key.first, key.second, "items"}, ItemValues(changes)});
        if (!values.entries.empty() || !changes.empty())
            changedMaps.insert(key);
    }
    if (!moved.empty())
        made.problems.push_back("Items in another order (of two weapons with the same ammunition, the first one's amount counts): " + moved);
    size_t gone = 0;
    std::vector<Key> order;
    for (const auto &old : others.maps) {
        if (list.Find(old.first)) {
            order.push_back(old.first);
            continue;
        }
        S_Values values;
        values.Set("present", "false");
        made.sections.push_back({{old.first.first, old.first.second}, values});
        changedMaps.insert(old.first);
        ++gone;
    }
    if (gone)
        made.problems.push_back(std::to_string(gone) + " maps of the other list are not in this one, and are taken out (present = false)");
    std::vector<Key> wanted;
    for (const auto &one : list.maps) {
        wanted.push_back(one.first);
        if (!others.Find(one.first))
            order.push_back(one.first);
    }
    const auto byType = [](const Key &a, const Key &b) { return a.first < b.first; };
    std::stable_sort(order.begin(), order.end(), byType);
    std::stable_sort(wanted.begin(), wanted.end(), byType);
    if (order != wanted)
        made.problems.push_back("The maps are in another order: new ones come after those of the other list");
    made.count = changedMaps.size();
    return made;
}
