// OpenHD2's table of the animations (see anim_table.h).
#include "game/anim_table.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <functional>

#include "common/fnv.h"
#include "game/human_anim_tables.h"
#include "game/table_fields.h"

namespace anim_table {

namespace {

using namespace table_check;
using namespace table_fields;
using NameList = std::vector<std::string>;

constexpr float LONGEST_TIME = 3600000.0f;              // ms
constexpr float LONGEST_BLEND = 60000.0f;
constexpr float LONGEST_FILE = 19.0f;                   // (the records have 0x14 bytes)
constexpr size_t SHORTEST_FILE = 5;                     // (the game takes shorter ones for none)

// --- the names

// Those of `count` numbers from `first` on in one of the lists of human_anim_ids.inc.
NameList NamesOf(const char *list, int first, int count)
{
    static const struct {
        const char *list;
        int number;
        const char *name;
    } IDS[] = {
#define ANIM_ID(LIST, NAME, NUMBER) {#LIST, NUMBER, #NAME},
#include "game/human_anim_ids.inc"
#undef ANIM_ID
    };
    NameList names(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        char text[16];
        std::snprintf(text, sizeof text, "unknown_%02x", static_cast<unsigned>(first + i));
        names[static_cast<size_t>(i)] = text;
    }
    for (const auto &id : IDS) {
        if (std::strcmp(id.list, list) != 0 || id.number < first || id.number >= first + count)
            continue;
        std::string &name = names[static_cast<size_t>(id.number - first)];
        name = id.name;
        for (char &c : name)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return names;
}

const NameList &MovementNames()
{
    static const NameList names = [] {
        NameList all = NamesOf("HUMAN_ANIM", 0, HUMAN_ANIM_NONE);
        // (There are no slots of these.)
        for (int id = C_HumanAnimTable::BLOCK1_IDS; id < HUMAN_ANIM_FIRST_6X; ++id)
            all[static_cast<size_t>(id)].clear();
        return all;
    }();
    return names;
}

const NameList &CarryNames()
{
    static const NameList names = NamesOf("CARRY_ANIM", 0, C_CarryAnimTable::IDS);
    return names;
}

const NameList &ActivityNames()
{
    static const NameList names = NamesOf("ACTIVITY", 0, C_ActivityAnimTable::IDS);
    return names;
}

const NameList &DogNames()
{
    static const NameList names = NamesOf("DOG_ANIM", 0, DOG_ANIM_NONE);
    return names;
}

const NameList STANCES = {"standing", "crouching", "lying"};
const NameList PACES = {"slow", "walk", "run", "limping", "guard", "sprint"};
// The carry tables: the first for empty hands and what is held in one way ("fixed" and "equipment" of items.toml).
const NameList CARRY_TABLE_NAMES = {"hands", "smg", "sidearm", "rifle", "lmg", "launcher"};
// The seat weapons' tables by the weapon's projectile_type of items.toml, and their stances. (The game never reads the last.)
const NameList SEAT_WEAPONS = {"0", "1", "2"};
const NameList SEAT_STANCES = {"standing", "crouching", "lying", "unused"};

// Where an animation starts that takes the place of another: S_HumanAnimSlot::flags of each (1 is in every used slot).
const NameList STARTS = {"beginning", "time_left", "share"};
constexpr uint32_t START_FLAGS[] = {1 | 2, 1 | 4, 1 | 8};

// --- the values

const Fields<S_SlotChange> &SlotFields(bool weighted)
{
    using T = S_SlotChange;
    static const Fields<T> all = {
        Text("file", &T::file, 0, LONGEST_FILE),
        Field("blend", &T::blend, 0.0f, LONGEST_BLEND),
        Name("start", &T::start, STARTS),
        Field("weight", &T::weight, 0.0f, 1.0f),
    };
    static const Fields<T> unweighted(all.begin(), all.end() - 1);
    return weighted ? all : unweighted;
}

const Fields<S_SlotChange> &SeatWeaponFields()
{
    static const Fields<S_SlotChange> fields = {Text("file", &S_SlotChange::file, 0, LONGEST_FILE)};
    return fields;
}

const Fields<S_SlotChange> &DogFields()
{
    using T = S_SlotChange;
    static const Fields<T> fields = {Text("file", &T::file, 0, LONGEST_FILE), Field("blend", &T::blend, 0.0f, LONGEST_BLEND)};
    return fields;
}

// A choice of S_Deaths and the like: at least one of `names`, each once.
template <class T, class F> S_Field<T> Choice(const char *key, const NameList &names, F choice)
{
    S_Field<T> field = table_fields::Names<T>(key, nullptr, names);
    field.smallest = 1.0f;
    field.place = [choice](T &object) -> void * { return &choice(object).list; };
    return field;
}

const Fields<S_Deaths> &DeathFields()
{
    static const NameList NAMES = NamesOf("HUMAN_ANIM", HUMAN_ANIM_FIRST_DEATH, HUMAN_ANIM_LAST_DEATH - HUMAN_ANIM_FIRST_DEATH + 1);
    const auto field = [](const char *key, auto choice) { return Choice<S_Deaths>(key, NAMES, choice); };
#define DEATH(KEY, MEMBER) field(KEY, [](S_Deaths &deaths) -> S_Choice & { return deaths.MEMBER; })
    static const Fields<S_Deaths> fields = {
        DEATH("standing_forward", standing.forward),
        DEATH("standing_backward", standing.backward),
        DEATH("standing_left", standing.left),
        DEATH("standing_right", standing.right),
        DEATH("standing_in_place", standing.inPlace),
        DEATH("standing_blast", standing.blast),
        DEATH("standing_backstab", standing.backstab),
        DEATH("crouching_forward", crouching.forward),
        DEATH("crouching_backward", crouching.backward),
        DEATH("crouching_left", crouching.left),
        DEATH("crouching_right", crouching.right),
        DEATH("crouching_in_place", crouching.inPlace),
        DEATH("crouching_blast", crouching.blast),
        DEATH("crouching_backstab", crouching.backstab),
        DEATH("crouching_seat", crouchingSeat),
        DEATH("lying", lying),
        DEATH("lying_in_place", lyingInPlace),
        DEATH("lying_blast", lyingBlast),
        DEATH("lying_backstab", lyingBackstab),
        DEATH("chair", chair),
        DEATH("floor", floor),
        DEATH("astride", astride),
        DEATH("car", car),
        DEATH("tied_up", tiedUp),
        DEATH("drowned", drowned),
    };
#undef DEATH
    return fields;
}

const Fields<S_DogDeaths> &DogDeathFields()
{
    static const NameList NAMES = NamesOf("DOG_ANIM", DOG_ANIM_DEATH_LYING_1, DOG_ANIM_DEATH_3 - DOG_ANIM_DEATH_LYING_1 + 1);
    static const Fields<S_DogDeaths> fields = {
        Choice<S_DogDeaths>("standing", NAMES, [](S_DogDeaths &deaths) -> S_Choice & { return deaths.standing; }),
        Choice<S_DogDeaths>("lying", NAMES, [](S_DogDeaths &deaths) -> S_Choice & { return deaths.lying; }),
    };
    return fields;
}

const Fields<S_HitReactions> &HitReactionFields()
{
    static const NameList NAMES = NamesOf("ACTIVITY", ACTIVITY_FIRST_HIT, ACTIVITY_LAST_HIT - ACTIVITY_FIRST_HIT + 1);
    const auto field = [](const char *key, auto choice) { return Choice<S_HitReactions>(key, NAMES, choice); };
#define HIT(KEY, MEMBER) field(KEY, [](S_HitReactions &hits) -> S_Choice & { return hits.MEMBER; })
    static const Fields<S_HitReactions> fields = {
        HIT("head_front", head.front),
        HIT("head_behind", head.behind),
        HIT("left_arm_front", leftArm.front),
        HIT("left_arm_behind", leftArm.behind),
        HIT("right_arm_front", rightArm.front),
        HIT("right_arm_behind", rightArm.behind),
        HIT("body_front", body.front),
        HIT("body_behind", body.behind),
        HIT("body_left", bodyLeft),
        HIT("body_right", bodyRight),
        HIT("left_leg_front", leftLeg.front),
        HIT("left_leg_behind", leftLeg.behind),
        HIT("right_leg_front", rightLeg.front),
        HIT("right_leg_behind", rightLeg.behind),
    };
#undef HIT
    return fields;
}

const Fields<S_Reloads> &ReloadFields()
{
    using T = S_Reloads;
    static const NameList NAMES = NamesOf("CARRY_ANIM", CARRY_ANIM_RELOAD_1, 3);
    static const Fields<T> fields = {Name("mag1", &T::mag1, NAMES), Name("mag2", &T::mag2, NAMES), Name("mag3", &T::mag3, NAMES)};
    return fields;
}

const Fields<S_Fidgets> &FidgetFields()
{
    using T = S_Fidgets;
    static const NameList STANDING = NamesOf("HUMAN_ANIM", HUMAN_ANIM_STAND_FIDGET_1, HUMAN_ANIM_STAND_FIDGET_7 - HUMAN_ANIM_STAND_FIDGET_1 + 1);
    static const NameList CROUCHING =
        NamesOf("HUMAN_ANIM", HUMAN_ANIM_CROUCH_FIDGET_1, HUMAN_ANIM_CROUCH_FIDGET_5 - HUMAN_ANIM_CROUCH_FIDGET_1 + 1);
    static const Fields<T> fields = {
        Choice<T>("standing", STANDING, [](T &fidgets) -> S_Choice & { return fidgets.standing; }),
        Choice<T>("crouching", CROUCHING, [](T &fidgets) -> S_Choice & { return fidgets.crouching; }),
        Field("first_after", &T::first, 0.0f, LONGEST_TIME),
        Field("next_after", &T::next, 0.0f, LONGEST_TIME),
    };
    return fields;
}

const Fields<S_MenuSoldier> &MenuSoldierFields()
{
    using T = S_MenuSoldier;
    static const Fields<T> fields = {
        Text("idle_1", &T::idle1), Text("idle_2", &T::idle2),       Text("idle_3", &T::idle3),
        Text("hands", &T::hands),  Text("smg", &T::smg),            Text("sidearm", &T::sidearm),
        Text("rifle", &T::rifle),  Text("lmg", &T::lmg),            Text("launcher", &T::launcher),
    };
    return fields;
}

// --- the slots: a table of tables, whose names say which slot it is

using Path = std::vector<int>;

struct S_Slots {
    const char *name;
    // The names that follow those of `path`; null: these are a slot's.
    const NameList *(*next)(const Path &path);
    int (*slot)(const Path &path);
    const Fields<S_SlotChange> &(*fields)();
    // Those that a slot of `path` belongs to: one after the other.
    void (*add)(S_Animations &table, const Path &path, const S_SlotChange &change);
};

const NameList *NextOfMovement(const Path &path)
{
    if (path.empty())
        return &MovementNames();
    if (path.size() == 1)
        return &STANCES;
    return path.size() == 2 && path[0] >= HUMAN_ANIM_FIRST_6X ? &PACES : nullptr;
}

int SlotOfMovement(const Path &path)
{
    if (path[0] < HUMAN_ANIM_FIRST_6X)
        return path[0] * 3 + path[1];
    return C_HumanAnimTable::BLOCK1_IDS * 3 + ((path[0] - HUMAN_ANIM_FIRST_6X) * 3 + path[1]) * 6 + path[2];
}

const Fields<S_SlotChange> &Unweighted() { return SlotFields(false); }
const Fields<S_SlotChange> &Weighted() { return SlotFields(true); }

// (In the order in which they count.)
const S_Slots SLOTS[] = {
    {"movement", &NextOfMovement, &SlotOfMovement, &Unweighted,
     [](S_Animations &table, const Path &, const S_SlotChange &change) {
         table.movement[0].push_back(change);
         table.movement[1].push_back(change);
     }},
    {"movement_1", &NextOfMovement, &SlotOfMovement, &Unweighted,
     [](S_Animations &table, const Path &, const S_SlotChange &change) { table.movement[0].push_back(change); }},
    {"movement_2", &NextOfMovement, &SlotOfMovement, &Unweighted,
     [](S_Animations &table, const Path &, const S_SlotChange &change) { table.movement[1].push_back(change); }},
    {"carry",
     [](const Path &path) {
         return path.empty() ? &CARRY_TABLE_NAMES : path.size() == 1 ? &CarryNames() : path.size() == 2 ? &STANCES : nullptr;
     },
     [](const Path &path) { return path[1] * 3 + path[2]; }, &Weighted,
     [](S_Animations &table, const Path &path, const S_SlotChange &change) { table.carry[path[0]].push_back(change); }},
    {"activities", [](const Path &path) { return path.empty() ? &ActivityNames() : path.size() == 1 ? &STANCES : nullptr; },
     [](const Path &path) { return path[0] * 3 + path[1]; }, &Unweighted,
     [](S_Animations &table, const Path &, const S_SlotChange &change) { table.activities.push_back(change); }},
    {"seat_weapons", [](const Path &path) { return path.empty() ? &SEAT_WEAPONS : path.size() == 1 ? &SEAT_STANCES : nullptr; },
     [](const Path &path) { return path[0] + path[1] * 3; }, &SeatWeaponFields,
     [](S_Animations &table, const Path &, const S_SlotChange &change) { table.seatWeapons.push_back(change); }},
    {"dogs", [](const Path &path) { return path.empty() ? &DogNames() : nullptr; }, [](const Path &path) { return path[0]; }, &DogFields,
     [](S_Animations &table, const Path &, const S_SlotChange &change) { table.dogs.push_back(change); }},
};

int PlaceOf(const NameList &names, const std::string &name)
{
    for (size_t i = 0; i < names.size(); ++i) {
        if (!name.empty() && names[i] == name)
            return static_cast<int>(i);
    }
    return -1;
}

void CheckSlots(toml_file::S_Value &table, const std::string &name, const S_Slots &slots, Path &path, Problems &problems)
{
    const NameList *next = slots.next(path);
    if (!next) {
        if (!Check(table, name, slots.fields(), problems))
            return;
        Keep(table, [&](const std::string &key, toml_file::S_Value &value) {
            return key != "file" || IsRight(value.text.empty() || value.text.size() >= SHORTEST_FILE, value, name + ".file",
                                            "a text of 5 to 19 plain characters, or an empty one", problems);
        });
        return;
    }
    if (!IsTable(table, name, problems))
        return;
    Keep(table, [&](const std::string &key, toml_file::S_Value &value) {
        const int place = PlaceOf(*next, key);
        if (place < 0) {
            Say(problems, value, name + "." + key, "is not known");
            return false;
        }
        path.push_back(place);
        CheckSlots(value, name + "." + key, slots, path, problems);
        path.pop_back();
        return value.kind == toml_file::TABLE;
    });
}

// (What was checked.)
void ReadSlots(const toml_file::S_Value &table, const S_Slots &slots, Path &path, S_Animations &animations)
{
    const NameList *next = slots.next(path);
    if (!next) {
        S_SlotChange change;
        Apply(change, &table, slots.fields());
        change.slot = slots.slot(path);
        slots.add(animations, path, change);
        return;
    }
    for (const toml_file::S_Entry &entry : table.entries) {
        path.push_back(PlaceOf(*next, entry.key));
        ReadSlots(entry.value, slots, path, animations);
        path.pop_back();
    }
}

// --- the file

// The tables of a struct each: `section(name, struct, fields)`.
template <class F> void ForEachStruct(S_Animations &table, F section)
{
    section("deaths", table.deaths, DeathFields());
    section("dog_deaths", table.dogDeaths, DogDeathFields());
    section("hits", table.hits, HitReactionFields());
    section("reloads", table.reloads, ReloadFields());
    section("fidgets", table.fidgets, FidgetFields());
    section("menu_soldier", table.menuSoldier, MenuSoldierFields());
}

void CheckAnimations(toml_file::S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &key, toml_file::S_Value &value) {
        bool known = false;
        S_Animations names;
        ForEachStruct(names, [&](const char *name, auto &, const auto &fields) {
            if (key == name) {
                Check(value, key, fields, problems);
                known = true;
            }
        });
        for (const S_Slots &slots : SLOTS) {
            if (key == slots.name) {
                Path path;
                CheckSlots(value, key, slots, path, problems);
                known = true;
            }
        }
        return known;
    });
}

void ReadAnimations(S_Animations &table, Problems &problems)
{
    const toml_file::S_Value values = data_tables::Read("animations", &CheckAnimations, problems);
    ForEachStruct(table, [&](const char *name, auto &object, const auto &fields) { Apply(object, values.Find(name), fields); });
    for (const S_Slots &slots : SLOTS) {
        Path path;
        if (const toml_file::S_Value *entry = values.Find(slots.name))
            ReadSlots(*entry, slots, path, table);
    }
}

using AnimationTable = C_Table<S_Animations, &ReadAnimations>;

// --- the original's records

// Where a record has its values; -1: it does not have that one.
struct S_Record {
    int size, name, flags, blend, weight;
};
constexpr int NAME_SIZE = 0x14;
constexpr S_Record MOVEMENT_RECORD = {C_HumanAnimTable::RECORD_SIZE, 0x08, 0x00, 0x04, -1};
constexpr S_Record CARRY_RECORD = {C_CarryAnimTable::RECORD_SIZE, 0x04, 0x00, 0x1C, 0x18};
constexpr S_Record ACTIVITY_RECORD = {C_ActivityAnimTable::RECORD_SIZE, 0x08, 0x00, 0x04, -1};
constexpr S_Record SEAT_WEAPON_RECORD = {C_SeatWeaponAnimTable::RECORD_SIZE, 0x00, -1, -1, -1};

template <class T> void Write(uint8_t *record, int offset, T value)
{
    if (offset >= 0)
        std::memcpy(record + offset, &value, sizeof value);
}

void WriteName(uint8_t *name, const std::string &file)
{
    std::memset(name, 0, NAME_SIZE);
    std::memcpy(name, file.data(), std::min<size_t>(file.size(), NAME_SIZE - 1));
}

bool HasFile(const uint8_t *name)
{
    const auto *text = reinterpret_cast<const char *>(name);
    return std::find(text, text + NAME_SIZE, '\0') - text >= static_cast<std::ptrdiff_t>(SHORTEST_FILE);
}

void Change(uint8_t *records, const S_Record &layout, const std::vector<S_SlotChange> &changes)
{
    constexpr float USUAL_BLEND = 200.0f;
    for (const S_SlotChange &change : changes) {
        uint8_t *record = records + static_cast<ptrdiff_t>(change.slot) * layout.size;
        // (The other values of an empty slot can be anything.)
        if (!HasFile(record + layout.name)) {
            Write(record, layout.flags, START_FLAGS[0]);
            Write(record, layout.blend, USUAL_BLEND);
            Write(record, layout.weight, 1.0f);
        }
        if (change.file != S_SlotChange().file)
            WriteName(record + layout.name, change.file);
        if (change.start >= 0)
            Write(record, layout.flags, START_FLAGS[change.start]);
        if (change.blend >= 0.0f)
            Write(record, layout.blend, change.blend);
        if (change.weight >= 0.0f)
            Write(record, layout.weight, change.weight);
    }
}

}  // namespace

const S_Animations &Get() { return AnimationTable::Get(); }

// (The tables follow each other in the file: LoadHumanAnimTables.)
void ChangeSoldiers(uint8_t *records)
{
    const S_Animations &table = Get();
    for (const std::vector<S_SlotChange> &changes : table.movement) {
        Change(records, MOVEMENT_RECORD, changes);
        records += C_HumanAnimTable::RECORDS_SIZE;
    }
    for (int i = 0; i < CARRY_ANIM_TABLES; ++i) {
        if (i < CARRY_TABLES)
            Change(records, CARRY_RECORD, table.carry[i]);
        records += C_CarryAnimTable::RECORDS_SIZE;
    }
    Change(records, ACTIVITY_RECORD, table.activities);
    records += C_ActivityAnimTable::RECORDS_SIZE;
    Change(records, SEAT_WEAPON_RECORD, table.seatWeapons);
}

void ChangeDogs(uint8_t *records)
{
    static_assert(DOG_NAME_SIZE == NAME_SIZE);
    for (const S_SlotChange &change : Get().dogs) {
        uint8_t *record = records + static_cast<ptrdiff_t>(change.slot) * DOG_RECORD_SIZE;
        if (change.file != S_SlotChange().file)
            WriteName(record, change.file);
        if (change.blend >= 0.0f)
            Write(record, DOG_NAME_SIZE, static_cast<int32_t>(change.blend));
    }
}

void AddTo(C_Fnv &sum)
{
    const S_Animations &table = Get();
    uint32_t number = 0;
    const auto add = [&](const std::vector<S_SlotChange> &changes) {
        ++number;
        for (const S_SlotChange &change : changes) {
            if (change.file == S_SlotChange().file)
                continue;
            sum.Add(number);
            sum.Add(static_cast<uint32_t>(change.slot));
            sum.Add(change.file.c_str(), change.file.size() + 1);
        }
    };
    for (const std::vector<S_SlotChange> &changes : table.movement)
        add(changes);
    for (const std::vector<S_SlotChange> &changes : table.carry)
        add(changes);
    add(table.activities);
    add(table.seatWeapons);
    add(table.dogs);
}

void Forget() { AnimationTable::Forget(); }

}  // namespace anim_table
