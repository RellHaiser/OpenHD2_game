// The item table (see item_table.h).
#include "game/item_table.h"

#include <algorithm>
#include <cstring>

#include "common/fnv.h"
#include "game/table_check.h"

namespace {

using namespace table_check;
using toml_file::S_Value;

// --- items.sav's values (item_fields.inc) ---------------------------------------------------------

enum E_Part {
    PART_HEAD, PART_AMMO, PART_ANIMATED, PART_STATIC, PART_WEAPON,
    // The components, in the order of E_ItemComponentKind.
    PART_MELEE, PART_MINE, PART_PROJECTILE, PART_FIREARM, PART_SCOPE, PART_UNIFORM, PART_MEDKIT, PART_BACKPACK,
    PART_HEADGEAR, PART_SPECIAL,
};
enum E_Type { TYPE_STRING20, TYPE_STRING8, TYPE_NOTE, TYPE_INT, TYPE_FLOAT, TYPE_BOOL };
enum E_Names {
    NAMES_NONE, NAMES_TEAMS, NAMES_CARRY_MODES, NAMES_BEHAVIOURS, NAMES_ATTACHMENTS, NAMES_AIM_MODES, NAMES_SIDES,
    NAMES_BACKPACKS, NAMES_HEADGEAR,
    // The port's rules' (NAMES below).
    NAMES_STANCES, NAMES_TRIGGERS, NAMES_SUPPORTS,
};
enum E_Use { USE_LOOK, USE_RULE };

struct S_Component {
    const char *key;
    int size;
};
const S_Component COMPONENTS[] = {
#define ITEM_COMPONENT(part, key, size) {key, size},
#include "game/item_fields.inc"
};
constexpr int COMPONENT_COUNT = sizeof COMPONENTS / sizeof COMPONENTS[0];
static_assert(COMPONENT_COUNT == ICK_NONE && PART_SPECIAL - PART_MELEE == ICK_SPECIAL, "a component for each kind");

struct S_Field {
    E_Part part;
    const char *key;
    E_Type type;
    int offset;
    float start;                                        // a new item's or component's
    E_Names names;
    E_Use use;
};
const S_Field FIELDS[] = {
#define ITEM_FIELD(part, key, type, offset, start, names, use) \
    {PART_##part, key, TYPE_##type, offset, start, NAMES_##names, USE_##use},
#include "game/item_fields.inc"
};

struct S_Name {
    E_Names names;
    const char *name;
    int number;
};
const S_Name NAMES[] = {
#define ITEM_NAME(names, name, number) {NAMES_##names, name, number},
#include "game/item_fields.inc"
    {NAMES_STANCES, "any", ITEM_STANCE_ANY},
    {NAMES_STANCES, "still", ITEM_STANCE_STILL},
    {NAMES_STANCES, "prone", ITEM_STANCE_PRONE},
    {NAMES_TRIGGERS, "any", ITEM_TRIGGER_ANY},
    {NAMES_TRIGGERS, "humans", ITEM_TRIGGER_HUMANS},
    {NAMES_TRIGGERS, "vehicles", ITEM_TRIGGER_VEHICLES},
    {NAMES_SUPPORTS, "none", ITEM_SUPPORT_NONE},
    {NAMES_SUPPORTS, "air_attack", ITEM_SUPPORT_AIR_ATTACK},
    {NAMES_SUPPORTS, "artillery", ITEM_SUPPORT_ARTILLERY},
};

const char *const RECORD_TYPES[] = {"ammo", "animated", "static"};   // E_ItemRecordType

// --- the port's own values ------------------------------------------------------------------------

enum E_Place {
    PLACE_HANDLING,     // an item's, or in [behaviours.<name>] every such item's
    PLACE_ITEM,         // an item's alone
    PLACE_COMPONENT,    // a component's, or in [components.<name>] every such component's
};

struct S_Rule {
    E_Place place;
    E_Part part;                                        // PLACE_COMPONENT's
    const char *key;
    float S_ItemRules::*number;                         // one of these four
    int S_ItemRules::*integer;
    bool S_ItemRules::*flag;
    std::string S_ItemRules::*text;
    E_Names names;                                      // integer: its names, NAMES_NONE a number
    float smallest, largest;                            // number, integer
    E_Use use;
};

constexpr S_Rule Number(E_Place place, E_Part part, const char *key, float S_ItemRules::*member, float smallest, float largest)
{
    return {place, part, key, member, nullptr, nullptr, nullptr, NAMES_NONE, smallest, largest, USE_RULE};
}
// (One that only shows, so not in the checksum.)
constexpr S_Rule LookNumber(E_Place place, E_Part part, const char *key, float S_ItemRules::*member, float smallest,
                            float largest)
{
    return {place, part, key, member, nullptr, nullptr, nullptr, NAMES_NONE, smallest, largest, USE_LOOK};
}
constexpr S_Rule Choice(E_Place place, E_Part part, const char *key, int S_ItemRules::*member, E_Names names)
{
    return {place, part, key, nullptr, member, nullptr, nullptr, names, 0.0f, 0.0f, USE_RULE};
}
constexpr S_Rule Flag(E_Place place, E_Part part, const char *key, bool S_ItemRules::*member)
{
    return {place, part, key, nullptr, nullptr, member, nullptr, NAMES_NONE, 0.0f, 0.0f, USE_RULE};
}

const S_Rule RULES[] = {
    {PLACE_HANDLING, PART_HEAD, "holster_slot", nullptr, &S_ItemRules::holsterSlot, nullptr, nullptr, NAMES_NONE,
     ITEM_HOLSTER_NONE, ITEM_HOLSTER_LAST, USE_LOOK},
    Number(PLACE_HANDLING, PART_HEAD, "recoil", &S_ItemRules::recoil, 0.0f, 100.0f),
    Number(PLACE_HANDLING, PART_HEAD, "recoil_through_reticle", &S_ItemRules::recoilThroughReticle, 0.0f, 100.0f),
    Flag(PLACE_HANDLING, PART_HEAD, "automatic", &S_ItemRules::automatic),
    Choice(PLACE_HANDLING, PART_HEAD, "stance", &S_ItemRules::stance, NAMES_STANCES),
    Number(PLACE_HANDLING, PART_HEAD, "reach", &S_ItemRules::reach, 0.0f, 100.0f),
    Number(PLACE_HANDLING, PART_HEAD, "backstab_reach", &S_ItemRules::backstabReach, 0.0f, 100.0f),
    Flag(PLACE_HANDLING, PART_HEAD, "takedown", &S_ItemRules::takedown),
    Flag(PLACE_ITEM, PART_HEAD, "compass", &S_ItemRules::compass),
    Flag(PLACE_ITEM, PART_HEAD, "camera", &S_ItemRules::camera),
    Flag(PLACE_ITEM, PART_HEAD, "equip_in_hands", &S_ItemRules::equipInHands),
    {PLACE_ITEM, PART_HEAD, "fallback_model", nullptr, nullptr, nullptr, &S_ItemRules::fallbackModel, NAMES_NONE, 0.0f, 0.0f,
     USE_LOOK},
    Choice(PLACE_COMPONENT, PART_MINE, "triggered_by", &S_ItemRules::mineTrigger, NAMES_TRIGGERS),
    Number(PLACE_COMPONENT, PART_MINE, "trigger_radius", &S_ItemRules::mineTriggerRadius, 0.01f, 50.0f),
    Number(PLACE_COMPONENT, PART_MINE, "step_radius", &S_ItemRules::mineStepRadius, 0.01f, 50.0f),
    Number(PLACE_COMPONENT, PART_MINE, "sink_depth", &S_ItemRules::mineSinkDepth, -1.0f, 1.0f),
    Flag(PLACE_COMPONENT, PART_FIREARM, "flare", &S_ItemRules::flare),
    {PLACE_COMPONENT, PART_SCOPE, "reticle", nullptr, nullptr, nullptr, &S_ItemRules::reticle, NAMES_NONE, 0.0f, 0.0f,
     USE_LOOK},
    LookNumber(PLACE_COMPONENT, PART_SCOPE, "front_sight", &S_ItemRules::frontSight, 0.0f, 10.0f),
    LookNumber(PLACE_COMPONENT, PART_SCOPE, "sight_tilt", &S_ItemRules::sightTilt, 0.0f, 9.0f),
    Flag(PLACE_COMPONENT, PART_UNIFORM, "bare_headed", &S_ItemRules::bareHeaded),
    Choice(PLACE_COMPONENT, PART_BACKPACK, "support", &S_ItemRules::support, NAMES_SUPPORTS),
    Number(PLACE_COMPONENT, PART_HEADGEAR, "helmet_pass_chance", &S_ItemRules::helmetPassChance, 0.0f, 1.0f),
    Number(PLACE_COMPONENT, PART_HEADGEAR, "helmet_pass_damage", &S_ItemRules::helmetPassDamage, 0.0f, 100.0f),
    Number(PLACE_COMPONENT, PART_HEADGEAR, "helmet_stop_damage", &S_ItemRules::helmetStopDamage, 0.0f, 100.0f),
};

// --- looking up -----------------------------------------------------------------------------------

E_Part PartOf(int component) { return static_cast<E_Part>(PART_MELEE + component); }
bool IsWeapon(E_Part part) { return part >= PART_MELEE && part <= PART_FIREARM; }

int FindComponent(const std::string &key)
{
    for (int i = 0; i < COMPONENT_COUNT; ++i) {
        if (key == COMPONENTS[i].key)
            return i;
    }
    return -1;
}

int FindRecordType(const std::string &key)
{
    for (int i = 0; i < 3; ++i) {
        if (key == RECORD_TYPES[i])
            return i;
    }
    return -1;
}

// The field `key` of the part, a weapon's common ones too.
const S_Field *FindField(E_Part part, const std::string &key)
{
    for (const S_Field &field : FIELDS) {
        if ((field.part == part || (field.part == PART_WEAPON && IsWeapon(part))) && key == field.key)
            return &field;
    }
    return nullptr;
}

const S_Rule *FindRule(E_Place place, E_Part part, const std::string &key)
{
    for (const S_Rule &rule : RULES) {
        if (rule.place == place && (place != PLACE_COMPONENT || rule.part == part) && key == rule.key)
            return &rule;
    }
    return nullptr;
}

bool FindNumber(E_Names names, const std::string &name, int &number)
{
    for (const S_Name &known : NAMES) {
        if (known.names == names && name == known.name) {
            number = known.number;
            return true;
        }
    }
    return false;
}

std::string NamesText(E_Names names)
{
    std::string text;
    for (const S_Name &known : NAMES) {
        if (known.names == names)
            text += (text.empty() ? "" : ", ") + std::string(known.name);
    }
    return text;
}

// --- checking -------------------------------------------------------------------------------------

// Whether `value` is an integer that fits or one of the names; `wanted` what it has to be.
bool IsInteger(const S_Value &value, E_Names names, std::string &wanted)
{
    int number;
    wanted = names == NAMES_NONE ? "a whole number" : "one of: " + NamesText(names);
    if (value.kind == toml_file::INTEGER)
        return IsInt32(value);
    return value.kind == toml_file::TEXT && FindNumber(names, value.text, number);
}

bool CheckField(const S_Field &field, const S_Value &value, std::string &wanted)
{
    switch (field.type) {
    case TYPE_STRING20:
        wanted = "a text of at most 19 plain characters";
        return IsName(value, 19);
    case TYPE_STRING8:
        wanted = "a text of at most 8 plain characters";
        return IsName(value, 8);
    case TYPE_NOTE:
        wanted = "a text";
        return value.kind == toml_file::TEXT;
    case TYPE_INT:
        return IsInteger(value, field.names, wanted);
    case TYPE_FLOAT:
        wanted = "a number";
        return IsNumber(value);
    default:
        wanted = "true or false";
        return value.kind == toml_file::FLAG;
    }
}

bool CheckRule(const S_Rule &rule, const S_Value &value, std::string &wanted)
{
    if (rule.flag) {
        wanted = "true or false";
        return value.kind == toml_file::FLAG;
    }
    if (rule.text) {
        wanted = "a text of at most 63 plain characters";
        return IsName(value, 63);
    }
    if (rule.integer && rule.names != NAMES_NONE) {
        int number;
        wanted = "one of: " + NamesText(rule.names);
        return value.kind == toml_file::TEXT && FindNumber(rule.names, value.text, number);
    }
    wanted = std::string(rule.integer ? "a whole number" : "a number") + " from " + NumberText(rule.smallest) + " to " +
             NumberText(rule.largest);
    return (!rule.integer || value.kind == toml_file::INTEGER) && IsNumberIn(value, rule.smallest, rule.largest);
}

// The port's values alone: those of a behaviour, or of a component.
void CheckRules(S_Value &table, const std::string &name, E_Place place, E_Part part, Problems &problems)
{
    Keep(table, [&](const std::string &key, S_Value &value) {
        const S_Rule *rule = FindRule(place, part, key);
        std::string wanted;
        if (rule)
            return IsRight(CheckRule(*rule, value, wanted), value, name + "." + key, wanted, problems);
        Say(problems, value, name + "." + key, "is not known here");
        return false;
    });
}

// A component of an item: items.sav's values and the port's.
void CheckComponent(S_Value &table, const std::string &name, E_Part part, Problems &problems)
{
    Keep(table, [&](const std::string &key, S_Value &value) {
        std::string wanted;
        if (const S_Field *field = FindField(part, key))
            return IsRight(CheckField(*field, value, wanted), value, name + "." + key, wanted, problems);
        if (const S_Rule *rule = FindRule(PLACE_COMPONENT, part, key))
            return IsRight(CheckRule(*rule, value, wanted), value, name + "." + key, wanted, problems);
        Say(problems, value, name + "." + key, "is not known");
        return false;
    });
}

bool AreComponents(const S_Value &value)
{
    if (value.kind != toml_file::ARRAY || value.elements.size() > 2)
        return false;
    for (const S_Value &element : value.elements) {
        if (element.kind != toml_file::TEXT || FindComponent(element.text) < 0)
            return false;
    }
    return value.elements.size() < 2 || value.elements[0].text != value.elements[1].text;
}

void CheckItem(S_Value &item, const std::string &name, Problems &problems)
{
    Keep(item, [&](const std::string &key, S_Value &value) {
        const std::string full = name + "." + key;
        std::string wanted;
        if (key == "present")
            return IsRight(value.kind == toml_file::FLAG, value, full, "true or false", problems);
        if (key == "record")
            return IsRight(value.kind == toml_file::TEXT && FindRecordType(value.text) >= 0, value, full,
                           "one of: ammo, animated, static", problems);
        if (key == "components")
            return IsRight(AreComponents(value), value, full, "at most two different components, as [\"firearm\", \"scope\"]",
                           problems);
        const int component = FindComponent(key);
        if (component >= 0) {
            if (!IsTable(value, full, problems))
                return false;
            CheckComponent(value, full, PartOf(component), problems);
            return true;
        }
        // (The record types' own have the same meaning where they have the same name.)
        for (const E_Part part : {PART_HEAD, PART_AMMO, PART_ANIMATED, PART_STATIC}) {
            if (const S_Field *field = FindField(part, key))
                return IsRight(CheckField(*field, value, wanted), value, full, wanted, problems);
        }
        for (const E_Place place : {PLACE_HANDLING, PLACE_ITEM}) {
            if (const S_Rule *rule = FindRule(place, PART_HEAD, key))
                return IsRight(CheckRule(*rule, value, wanted), value, full, wanted, problems);
        }
        Say(problems, value, full, "is not known");
        return false;
    });
}

// --- a record's stream ----------------------------------------------------------------------------

constexpr int COMPONENTS_OFFSET = 0x80, RESERVED_AFTER_COMPONENTS = 0x20;
constexpr int COMPONENT_KIND = 0x04;                    // in a component's stream (0x00: 0)

template <class T> T ReadAt(const std::vector<uint8_t> &stream, int offset)
{
    T value;
    std::memcpy(&value, stream.data() + offset, sizeof value);
    return value;
}

template <class T> void WriteAt(std::vector<uint8_t> &stream, int offset, T value)
{
    std::memcpy(stream.data() + offset, &value, sizeof value);
}

// Where a record's parts are: its two components (-1: none) and what its type adds.
struct S_Layout {
    int component[2] = {-1, -1};
    int offset[2] = {};
    int own = 0;
};

// (As C_ItemDef::Load goes through it: a component of an unknown kind has no stream.)
S_Layout LayoutOf(const std::vector<uint8_t> &stream)
{
    S_Layout layout;
    int at = COMPONENTS_OFFSET;
    for (int i = 0; i < 2; ++i) {
        const int kind = ReadAt<int32_t>(stream, at) - 1;
        at += 4;
        if (kind >= 0 && kind < COMPONENT_COUNT) {
            layout.component[i] = kind;
            layout.offset[i] = at;
            at += COMPONENTS[kind].size;
        }
    }
    layout.own = at + RESERVED_AFTER_COMPONENTS;
    return layout;
}

E_Part OwnPart(int recordType)
{
    return recordType == ITEM_AMMO ? PART_AMMO : recordType == ITEM_ANIMATED ? PART_ANIMATED : PART_STATIC;
}

// Where the part is in the stream, -1 for a component the item has not.
int PartOffset(const S_Layout &layout, E_Part part)
{
    if (part == PART_HEAD)
        return 0;
    if (part < PART_MELEE)
        return layout.own;
    for (int i = 0; i < 2; ++i) {
        if (layout.component[i] >= 0 && PartOf(layout.component[i]) == part)
            return layout.offset[i];
    }
    return -1;
}

void WriteField(std::vector<uint8_t> &stream, int partOffset, const S_Field &field, const S_Value &value)
{
    const int at = partOffset + field.offset;
    switch (field.type) {
    case TYPE_STRING20:
    case TYPE_STRING8: {
        const size_t room = field.type == TYPE_STRING20 ? 20 : 8;
        std::memset(stream.data() + at, 0, room);
        std::memcpy(stream.data() + at, value.text.data(), value.text.size());
        break;
    }
    case TYPE_NOTE:
        break;
    case TYPE_INT: {
        int number = 0;
        if (value.kind == toml_file::TEXT)
            FindNumber(field.names, value.text, number);
        else
            number = static_cast<int>(value.integer);
        WriteAt<int32_t>(stream, at, number);
        break;
    }
    case TYPE_FLOAT:
        WriteAt(stream, at, static_cast<float>(value.number));
        break;
    case TYPE_BOOL:
        WriteAt<uint32_t>(stream, at, value.flag);
        break;
    }
}

// The part's starting values.
void StartPart(std::vector<uint8_t> &stream, int partOffset, E_Part part)
{
    for (const S_Field &field : FIELDS) {
        if (field.part != part && !(field.part == PART_WEAPON && IsWeapon(part)))
            continue;
        const int at = partOffset + field.offset;
        if (field.type == TYPE_INT || field.type == TYPE_BOOL)
            WriteAt<int32_t>(stream, at, static_cast<int32_t>(field.start));
        else if (field.type == TYPE_FLOAT)
            WriteAt(stream, at, field.start);
    }
}

// The record with other components or another type: what stays keeps its values, what is new starts.
void Rebuild(S_ItemRecord &record, int type, const int (&components)[2])
{
    std::vector<uint8_t> old(ITEM_RECORD_STREAM);
    S_Layout before;
    if (record.present) {
        old.swap(record.stream);
        before = LayoutOf(old);
    }
    std::vector<uint8_t> &stream = record.stream;
    stream.assign(ITEM_RECORD_STREAM, 0);
    if (record.present)
        std::copy_n(old.begin(), COMPONENTS_OFFSET, stream.begin());
    else
        StartPart(stream, 0, PART_HEAD);
    int at = COMPONENTS_OFFSET;
    for (const int component : components) {
        WriteAt<int32_t>(stream, at, component + 1);
        at += 4;
        if (component < 0)
            continue;
        const int size = COMPONENTS[component].size;
        const int from = record.present ? PartOffset(before, PartOf(component)) : -1;
        if (from >= 0) {
            std::copy_n(old.begin() + from, size, stream.begin() + at);
        } else {
            if (size != 0)
                WriteAt<int32_t>(stream, at + COMPONENT_KIND, component);
            StartPart(stream, at, PartOf(component));
        }
        at += size;
    }
    at += RESERVED_AFTER_COMPONENTS;
    constexpr int OWN_SIZE = 0x14;                      // (the longest)
    if (record.present && record.type == type)
        std::copy_n(old.begin() + before.own, OWN_SIZE, stream.begin() + at);
    else
        StartPart(stream, at, OwnPart(type));
    record.present = true;
    record.type = type;
}

// --- applying -------------------------------------------------------------------------------------

void SetRule(S_ItemRules &rules, const S_Rule &rule, const S_Value &value)
{
    if (rule.number)
        rules.*rule.number = static_cast<float>(value.number);
    else if (rule.flag)
        rules.*rule.flag = value.flag;
    else if (rule.text)
        rules.*rule.text = value.text;
    else if (rule.names != NAMES_NONE)
        FindNumber(rule.names, value.text, rules.*rule.integer);
    else
        rules.*rule.integer = static_cast<int>(value.integer);
}

void SetRules(S_ItemRules &rules, const S_Value *table, E_Place place, E_Part part)
{
    if (!table)
        return;
    for (const toml_file::S_Entry &entry : table->entries) {
        if (const S_Rule *rule = FindRule(place, part, entry.key))
            SetRule(rules, *rule, entry.value);
    }
}

// What the item is and has: a new one, one gone, other components, another record type. False: no item (any more).
bool ApplyKind(S_ItemRecord &record, const S_Value &item, const std::string &name, Problems &problems)
{
    const S_Value *present = item.Find("present"), *type = item.Find("record"), *components = item.Find("components");
    if (present && !present->flag) {
        record = S_ItemRecord();
        return false;
    }
    if (!record.present && !type) {
        // (Our own file changes items that a mod's items.sav may be without; one that is to be new says what it is.)
        if (present || components)
            Say(problems, present ? *present : *components, name, "is a new item and has no \"record\"");
        return false;
    }
    if (record.present && !type && !components)
        return true;
    int kinds[2] = {-1, -1};
    if (components) {
        for (size_t i = 0; i < components->elements.size(); ++i)
            kinds[i] = FindComponent(components->elements[i].text);
    } else if (record.present) {
        const S_Layout layout = LayoutOf(record.stream);
        std::copy_n(layout.component, 2, kinds);
    }
    Rebuild(record, type ? FindRecordType(type->text) : record.type, kinds);
    return true;
}

void ApplyValues(S_ItemRecord &record, const S_Value &item, const std::string &name, Problems &problems)
{
    const S_Layout layout = LayoutOf(record.stream);
    const E_Part own = OwnPart(record.type);
    for (const toml_file::S_Entry &entry : item.entries) {
        const std::string &key = entry.key;
        const int component = FindComponent(key);
        if (component >= 0) {
            const E_Part part = PartOf(component);
            const int offset = PartOffset(layout, part);
            for (const toml_file::S_Entry &value : entry.value.entries) {
                const S_Field *field = FindField(part, value.key);
                if (field && offset >= 0)
                    WriteField(record.stream, offset, *field, value.value);
                // (The port's values alone are not said: our own file has them for items that a mod may have changed.)
                if (field && offset < 0) {
                    Say(problems, value.value, name, "has no component " + key);
                    break;
                }
            }
        } else if (const S_Field *field = FindField(PART_HEAD, key)) {
            WriteField(record.stream, 0, *field, entry.value);
        } else if (const S_Field *ownField = FindField(own, key)) {
            WriteField(record.stream, layout.own, *ownField, entry.value);
        } else if (key != "present" && key != "record" && key != "components" && !FindRule(PLACE_HANDLING, PART_HEAD, key) &&
                   !FindRule(PLACE_ITEM, PART_HEAD, key)) {
            Say(problems, entry.value, name + "." + key,
                std::string("is not a value of an item whose record is ") + RECORD_TYPES[record.type]);
        }
    }
}

// Where an item is worn that no holster_slot is given for: ammunition by its pouch; the rest together, but for the item
// types after 238 (quirk kept), which are not shown.
int HolsterSlotByType(int id, const S_ItemRecord &record)
{
    if (record.type == ITEM_AMMO) {
        const int pouch = ReadAt<int32_t>(record.stream, FindField(PART_HEAD, "pouch")->offset);
        return pouch == 0 ? 2 : pouch == 1 ? 3 : ITEM_HOLSTER_NONE;
    }
    return id < 0xEF ? 5 : ITEM_HOLSTER_NONE;
}

// The port's values, from the general to the item's own.
void ApplyRules(int id, S_ItemRecord &record, const S_Value &values, const S_Value *item)
{
    const S_Layout layout = LayoutOf(record.stream);
    const S_Value *components = values.Find("components"), *behaviours = values.Find("behaviours");
    record.rules = S_ItemRules();
    record.rules.holsterSlot = HolsterSlotByType(id, record);
    if (behaviours && record.type != ITEM_AMMO) {
        const int behaviour = ReadAt<int32_t>(record.stream, layout.own + FindField(OwnPart(record.type), "behaviour")->offset);
        for (const toml_file::S_Entry &entry : behaviours->entries) {
            int number;
            if (FindNumber(NAMES_BEHAVIOURS, entry.key, number) && number == behaviour)
                SetRules(record.rules, &entry.value, PLACE_HANDLING, PART_HEAD);
        }
    }
    for (const int component : layout.component) {
        if (component >= 0 && components)
            SetRules(record.rules, components->Find(COMPONENTS[component].key), PLACE_COMPONENT, PartOf(component));
    }
    if (!item)
        return;
    SetRules(record.rules, item, PLACE_HANDLING, PART_HEAD);
    SetRules(record.rules, item, PLACE_ITEM, PART_HEAD);
    for (const int component : layout.component) {
        if (component >= 0)
            SetRules(record.rules, item->Find(COMPONENTS[component].key), PLACE_COMPONENT, PartOf(component));
    }
}

}  // namespace

ItemTable ReadItemTable(const uint8_t *data, size_t size)
{
    ItemTable table(ITEMS_TABLE_SLOTS);
    size_t at = 0;
    for (S_ItemRecord &record : table) {
        int32_t present, type;
        // (Fix: the table's end; the original reads on.)
        if (at + sizeof present > size)
            break;
        std::memcpy(&present, data + at, sizeof present);
        if (!present) {
            at += sizeof present;
            continue;
        }
        if (at + ITEM_RECORD_HEADER > size)
            break;
        std::memcpy(&type, data + at + sizeof present, sizeof type);
        if (type != ITEM_AMMO && type != ITEM_ANIMATED && type != ITEM_STATIC) {
            // (An unknown record type only skips 8 bytes and desynchronises the rest.)
            at += ITEM_RECORD_HEADER;
            continue;
        }
        if (at + ITEM_SLOT_SIZE > size)
            break;
        record.present = true;
        record.type = type;
        record.stream.assign(data + at + ITEM_RECORD_HEADER, data + at + ITEM_SLOT_SIZE);
        at += ITEM_SLOT_SIZE;
    }
    return table;
}

void CheckItemLayer(S_Value &layer, Problems &problems)
{
    Keep(layer, [&problems](const std::string &key, S_Value &value) {
        if (key != "items" && key != "behaviours" && key != "components") {
            Say(problems, value, key, "is not known");
            return false;
        }
        if (!IsTable(value, key, problems))
            return false;
        Keep(value, [&](const std::string &name, S_Value &entry) {
            const std::string full = key + "." + name;
            int number;
            const int component = FindComponent(name);
            if (key == "items" ? EntryNumber(name, MAX_ITEM_TYPES) < 0
                               : key == "behaviours" ? !FindNumber(NAMES_BEHAVIOURS, name, number) : component < 0) {
                Say(problems, entry, full,
                    key == "items" ? "is not an item type: 0 to " + std::to_string(MAX_ITEM_TYPES - 1) : "is not known");
                return false;
            }
            if (!IsTable(entry, full, problems))
                return false;
            if (key == "items")
                CheckItem(entry, full, problems);
            else if (key == "behaviours")
                CheckRules(entry, full, PLACE_HANDLING, PART_HEAD, problems);
            else
                CheckRules(entry, full, PLACE_COMPONENT, PartOf(component), problems);
            return true;
        });
        return true;
    });
}

void ApplyItemLayers(ItemTable &table, const S_Value &values, Problems &problems)
{
    const S_Value *items = values.Find("items");
    if (items) {
        size_t size = table.size();
        for (const toml_file::S_Entry &entry : items->entries)
            size = std::max(size, static_cast<size_t>(EntryNumber(entry.key, MAX_ITEM_TYPES) + 1));
        table.resize(size);
    }
    std::vector<const S_Value *> own(table.size());
    if (items) {
        for (const toml_file::S_Entry &entry : items->entries) {
            const int id = EntryNumber(entry.key, MAX_ITEM_TYPES);
            if (id < 0)
                continue;
            const std::string name = "items." + entry.key;
            S_ItemRecord &record = table[static_cast<size_t>(id)];
            own[static_cast<size_t>(id)] = &entry.value;
            if (ApplyKind(record, entry.value, name, problems))
                ApplyValues(record, entry.value, name, problems);
        }
    }
    for (size_t id = 0; id < table.size(); ++id) {
        if (table[id].present)
            ApplyRules(static_cast<int>(id), table[id], values, own[id]);
    }
}

uint32_t ItemTableChecksum(const ItemTable &table)
{
    C_Fnv sum;
    for (size_t id = 0; id < table.size(); ++id) {
        const S_ItemRecord &record = table[id];
        if (!record.present)
            continue;
        const S_Layout layout = LayoutOf(record.stream);
        sum.Add(static_cast<uint32_t>(id));
        sum.Add(static_cast<uint32_t>(record.type));
        for (const int component : layout.component)
            sum.Add(static_cast<uint32_t>(component));
        // (By the parts, not the bytes: those nobody reads are whatever the original's tool left there.)
        const auto addPart = [&](E_Part part, int offset) {
            for (const S_Field &field : FIELDS) {
                if (field.use != USE_RULE || (field.part != part && !(field.part == PART_WEAPON && IsWeapon(part))))
                    continue;
                const uint32_t value = ReadAt<uint32_t>(record.stream, offset + field.offset);
                sum.Add(field.type == TYPE_BOOL ? static_cast<uint32_t>((value & 0xFF) != 0) : value);
            }
        };
        addPart(PART_HEAD, 0);
        for (int i = 0; i < 2; ++i) {
            if (layout.component[i] >= 0)
                addPart(PartOf(layout.component[i]), layout.offset[i]);
        }
        addPart(OwnPart(record.type), layout.own);
        for (const S_Rule &rule : RULES) {
            if (rule.use != USE_RULE)
                continue;
            uint32_t value = 0;
            if (rule.number)
                std::memcpy(&value, &(record.rules.*rule.number), sizeof value);
            else if (rule.flag)
                value = record.rules.*rule.flag;
            else
                value = static_cast<uint32_t>(record.rules.*rule.integer);
            sum.Add(value);
        }
    }
    return sum.Get();
}
