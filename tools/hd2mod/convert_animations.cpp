// Tables\anim.sav and Tables\dog_anim.sav, and Tables\FpvAnims.sav (see convert.h).
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "convert.h"

namespace {

// --- the bodies' animations, as anim_table.cpp reads them ------------------------------------------------------------------

const char *const STANCES[] = {"standing", "crouching", "lying"};
const char *const SEAT_STANCES[] = {"standing", "crouching", "lying", "unused"};
const char *const PACES[] = {"slow", "walk", "run", "limping", "guard", "sprint"};
const char *const CARRY_TABLES[] = {"hands", "smg", "sidearm", "rifle", "lmg", "launcher", nullptr};    // (the game never reads the seventh)
// The ids of the body's animations: those with three slots, and from FIRST_WAY on those with six more for each.
constexpr int MOVEMENT_IDS = 166, FIRST_WAY = 190, WAYS = 16;
constexpr int CARRY_IDS = 91, ACTIVITY_IDS = 75, SEAT_WEAPONS = 3, DOG_ANIMS = 23;
constexpr size_t SHORTEST_FILE = 5;                     // the game takes shorter names for none
constexpr size_t FILE_SIZE = 0x14;

// Where a record has its values; -1: it does not have them.
struct S_Layout {
    size_t size, file;
    int flags, blend, weight;
};
const S_Layout MOVEMENT = {0x1C, 0x08, 0x00, 0x04, -1}, CARRY = {0x20, 0x04, 0x00, 0x1C, 0x18}, SEAT_WEAPON = {0x14, 0x00, -1, -1, -1},
               DOG = {0x18, 0x00, -1, 0x14, -1};

struct S_Slot {
    std::vector<std::string> path;                      // empty: of no use
    const S_Layout *layout;
    S_Values values;                                    // none: an empty one
};

struct S_AnimName {
    const char *list;
    const char *name;
    int number;
};
const S_AnimName ANIM_NAMES[] = {
#define ANIM_ID(list, name, number) {#list, #name, number},
#include "game/human_anim_ids.inc"
#undef ANIM_ID
};

std::string AnimName(const char *list, int number)
{
    for (const S_AnimName &one : ANIM_NAMES) {
        if (one.number != number || std::string(one.list) != list)
            continue;
        std::string name = one.name;
        for (char &c : name)
            c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        return name;
    }
    char text[24];
    std::snprintf(text, sizeof text, "unknown_%02x", static_cast<unsigned>(number));
    return text;
}

std::vector<S_Slot> SoldierSlots()
{
    std::vector<S_Slot> slots;
    for (const char *table : {"movement_1", "movement_2"}) {
        for (int number = 0; number < MOVEMENT_IDS; ++number) {
            for (const char *stance : STANCES)
                slots.push_back({{table, AnimName("HUMAN_ANIM", number), stance}, &MOVEMENT, {}});
        }
        for (int number = FIRST_WAY; number < FIRST_WAY + WAYS; ++number) {
            for (const char *stance : STANCES) {
                for (const char *pace : PACES)
                    slots.push_back({{table, AnimName("HUMAN_ANIM", number), stance, pace}, &MOVEMENT, {}});
            }
        }
    }
    for (const char *table : CARRY_TABLES) {
        for (int number = 0; number < CARRY_IDS; ++number) {
            for (const char *stance : STANCES) {
                slots.push_back({{}, &CARRY, {}});
                if (table)
                    slots.back().path = {"carry", table, AnimName("CARRY_ANIM", number), stance};
            }
        }
    }
    for (int number = 0; number < ACTIVITY_IDS; ++number) {
        for (const char *stance : STANCES)
            slots.push_back({{"activities", AnimName("ACTIVITY", number), stance}, &MOVEMENT, {}});
    }
    for (const char *stance : SEAT_STANCES) {
        for (int weapon = 0; weapon < SEAT_WEAPONS; ++weapon)
            slots.push_back({{"seat_weapons", std::to_string(weapon), stance}, &SEAT_WEAPON, {}});
    }
    return slots;
}

std::vector<S_Slot> DogSlots()
{
    std::vector<S_Slot> slots;
    for (int number = 0; number < DOG_ANIMS; ++number)
        slots.push_back({{"dogs", AnimName("DOG_ANIM", number)}, &DOG, {}});
    return slots;
}

S_Values ReadSlot(Bytes record, const S_Layout &layout, const std::string &where, Problems &problems)
{
    S_Values values;
    const Bytes file = UpToNul(record.substr(layout.file, FILE_SIZE));
    if (file.size() < SHORTEST_FILE) {
        if (!file.empty())
            problems.push_back(where + ".file is shorter than 5 characters, no name for the game: left out");
        return values;
    }
    if (file.size() == FILE_SIZE || !IsPlain(file)) {
        problems.push_back(where + ".file has more than 19 characters or other than plain ones: left out");
        return values;
    }
    values.Set("file", Quoted(std::string(file)));
    if (layout.flags >= 0) {
        const uint32_t flags = Get<uint32_t>(record, static_cast<size_t>(layout.flags));
        if (flags == 3 || flags == 5 || flags == 9)
            values.Set("start", Quoted(flags == 3 ? "beginning" : flags == 5 ? "time_left" : "share"));
        else
            problems.push_back(where + " has flags that are not known: left out");
    }
    const auto number = [&](const char *key, int offset) {
        if (offset < 0)
            return;
        const float value = Get<float>(record, static_cast<size_t>(offset));
        if (&layout == &DOG)
            values.Set(key, std::to_string(Get<int32_t>(record, static_cast<size_t>(offset))));
        else if (std::isfinite(value))
            values.Set(key, NumberText(value));
        else
            problems.push_back(where + "." + key + " is not a number: left out");
    };
    number("blend", layout.blend);
    number("weight", layout.weight);
    return values;
}

std::vector<S_Slot> ReadSlots(Bytes data, Problems &problems)
{
    std::vector<S_Slot> slots = data.size() == DOG_ANIMS * DOG.size ? DogSlots() : SoldierSlots();
    size_t size = 0;
    for (const S_Slot &slot : slots)
        size += slot.layout->size;
    if (data.size() != size)
        throw S_Stop{std::to_string(data.size()) + " bytes, neither an anim.sav nor a dog_anim.sav of the game's version 1.12"};
    size_t at = 0;
    for (S_Slot &slot : slots) {
        std::string where;
        for (const std::string &part : slot.path)
            where += (where.empty() ? "" : ".") + part;
        if (!slot.path.empty())
            slot.values = ReadSlot(data.substr(at, slot.layout->size), *slot.layout, where, problems);
        at += slot.layout->size;
    }
    return slots;
}

// --- the first person's, as fpv_anim_table.cpp reads them ----------------------------------------------------------------------

constexpr int FPV_TABLE = 0x3039, FPV_ITEM = 100, FPV_EVENT = 2000, FPV_FILE = 1000, ITEMS = 0x8000;
constexpr size_t VARIANTS = 4, LONGEST_FILE = 63;
const char *const EVENTS[] = {"idle", "idle_empty", "fire", "fire_last", "aim_fire", "aim_fire_last", "reload", "jammed", "draw", "put_away",
                              "put_away_empty", "aim_in", "aim_out"};
constexpr int EVENT_COUNT = sizeof EVENTS / sizeof EVENTS[0];

using Variant = std::pair<std::string, int>;            // a file, and up to which of 100 it is played
using ItemEvents = std::map<int, std::vector<Variant>>; // by the events' numbers

Variant ReadVariant(Bytes data, const std::string &where, Problems &problems)
{
    std::vector<S_Chunk> inner;
    if (data.size() >= 6) {
        const uint32_t size = Get<uint32_t>(data, 2);
        inner = Chunks(data.substr(0, std::max<uint32_t>(size, 6)), where, problems);
    }
    if (inner.empty() || inner[0].id != FPV_FILE)
        return {"", 0};
    const Bytes file = UpToNul(inner[0].content);
    if (file.size() > LONGEST_FILE || !IsPlain(file)) {
        problems.push_back(where + ": a file's name has more than 63 characters or other than plain ones: left out");
        return {"", 0};
    }
    const int upTo = GetOr<int32_t>(Part(data, 6 + inner[0].content.size()), 0);
    if (upTo < 0 || upTo > 100)
        problems.push_back(where + ": " + std::to_string(upTo) + " is not from 0 to 100: the nearest of them is written, which is played the same");
    return {std::string(file), std::min(std::max(upTo, 0), 100)};
}

std::map<int, ItemEvents> ReadFpvItems(Bytes data, Problems &problems)
{
    const std::vector<S_Chunk> root = Chunks(data, "the file", problems);
    if (root.empty() || root[0].id != FPV_TABLE)
        throw S_Stop{"not a table of first-person animations"};
    std::map<int, ItemEvents> items;
    for (const S_Chunk &item : Chunks(root[0].content, "the table", problems)) {
        const int number = item.id - FPV_ITEM;
        const std::string where = "items." + std::to_string(number);
        if (number < 0 || number >= ITEMS) {
            problems.push_back(where + " is not an item: left out");
            continue;
        }
        for (const S_Chunk &event : Chunks(item.content, where, problems)) {
            const int kind = event.id - FPV_EVENT;
            if (kind < 0 || kind >= EVENT_COUNT) {
                problems.push_back(where + " has a chunk " + std::to_string(event.id) + ", which is no event: left out");
                continue;
            }
            const std::string name = where + "." + EVENTS[kind];
            std::vector<Variant> variants;
            for (const S_Chunk &variant : Chunks(event.content, name, problems))
                variants.push_back(ReadVariant(variant.content, name, problems));
            if (variants.size() > VARIANTS) {
                problems.push_back(name + " has more than 4 files: the game does not read the rest");
                variants.resize(VARIANTS);
            }
            while (!variants.empty() && variants.back() == Variant("", 0))
                variants.pop_back();
            if (!variants.empty())
                items[number][kind] = std::move(variants);
        }
    }
    return items;
}

std::string EventText(const std::vector<Variant> &variants)
{
    if (variants.empty())
        return "\"\"";
    std::vector<std::string> files, both;
    bool alike = true;                                  // the numbers that a list of files without any has
    for (size_t i = 0; i < variants.size(); ++i) {
        const Variant &variant = variants[i];
        files.push_back(Quoted(variant.first));
        both.push_back("{file = " + files.back() + ", up_to = " + std::to_string(variant.second) + "}");
        alike = alike && !variant.first.empty() && variant.second == static_cast<int>(100 * (i + 1) / variants.size());
    }
    return !alike ? ListText(both) : files.size() == 1 ? files[0] : ListText(files);
}

void AddChanged(S_Values &values, const ItemEvents &events, const ItemEvents &old)
{
    static const std::vector<Variant> none;
    for (int kind = 0; kind < EVENT_COUNT; ++kind) {
        const auto now = events.find(kind), before = old.find(kind);
        const std::vector<Variant> &variants = now == events.end() ? none : now->second;
        if (variants != (before == old.end() ? none : before->second))
            values.Set(EVENTS[kind], EventText(variants));
    }
}

}  // namespace

S_Converted ConvertAnimations(const Files &files, const Files *base, int)
{
    S_Converted made;
    made.what = "slots";
    for (const auto &file : files) {                    // (soldiers' and dogs': one TOML file has both)
        std::vector<S_Slot> slots = ReadSlots(file.second, made.problems);
        if (base && base->count(file.first)) {
            Problems none;
            const std::vector<S_Slot> others = ReadSlots(base->at(file.first), none);
            if (others.size() != slots.size())
                throw S_Stop{"one is a table of soldiers and the other of dogs"};
            for (size_t i = 0; i < slots.size(); ++i) {
                // (An animation in a slot that had none: with all of its values. One that is not there any more has no file.)
                if (!slots[i].values.entries.empty())
                    slots[i].values = Difference(slots[i].values, others[i].values, {});
                else if (!others[i].values.entries.empty())
                    slots[i].values.Set("file", "\"\"");
            }
        }
        // What both of the bodies' tables have, once.
        constexpr size_t BODY = (MOVEMENT_IDS + WAYS * 6) * 3;
        const bool soldiers = slots.size() > 2 * BODY;
        for (size_t i = 0; i < slots.size(); ++i) {
            S_Slot &slot = slots[i];
            if (slot.values.entries.empty() || (soldiers && i >= BODY && i < 2 * BODY && slot.values == slots[i - BODY].values))
                continue;
            if (soldiers && i < BODY && slot.values == slots[i + BODY].values)
                slot.path[0] = "movement";
            made.sections.push_back({slot.path, slot.values});
        }
    }
    made.count = made.sections.size();
    return made;
}

S_Converted ConvertFpvAnimations(const Files &files, const Files *base, int)
{
    S_Converted made;
    made.what = "items";
    Problems none;
    std::map<int, ItemEvents> items = ReadFpvItems(TheFile(files, "fpvanims.sav"), made.problems);
    const std::map<int, ItemEvents> others = base ? ReadFpvItems(TheFile(*base, "fpvanims.sav"), none) : std::map<int, ItemEvents>();
    std::map<int, S_Values> changes;
    for (const auto &item : items) {
        S_Values &best = changes[item.first];
        const auto old = others.find(item.first);
        AddChanged(best, item.second, old == others.end() ? ItemEvents() : old->second);
        if (old != others.end())
            continue;
        // A new one: like another that has most of it, if that is shorter. (Those of the base, which are there without this file, and
        // of the new ones those before: never in a circle.)
        for (const auto &other : items) {
            if (other.first >= item.first && !others.count(other.first))
                continue;
            S_Values values;
            values.Set("like", std::to_string(other.first));
            AddChanged(values, item.second, other.second);
            if (values.entries.size() < best.entries.size())
                best = std::move(values);
        }
    }
    for (const auto &old : others) {
        if (!items.count(old.first))
            AddChanged(changes[old.first], {}, old.second);
    }
    for (const auto &change : changes) {
        if (!change.second.entries.empty())
            made.sections.push_back({{"items", std::to_string(change.first)}, change.second});
    }
    made.count = made.sections.size();
    return made;
}
