// The materials' table (see material_table.h).
#include "game/material_table.h"

#include <algorithm>
#include <cstring>

#include "common/fnv.h"
#include "game/data_tables.h"
#include "game/table_check.h"
#include "game/table_schema.h"

namespace {

using namespace table_check;
using toml_file::S_Value;

// --- hdmaterials.def's values (material_fields.inc) -------------------------------------------------

enum E_Type { TYPE_NOTE, TYPE_INT, TYPE_FLOAT, TYPE_COST };
enum E_Use { USE_LOOK, USE_RULE };

struct S_Field {
    const char *key;
    E_Type type;
    int offset;
    float start;                                        // a new material's
    E_Use use;
};
const S_Field FIELDS[] = {
#define MATERIAL_FIELD(key, type, offset, start, use) {key, TYPE_##type, offset, start, USE_##use},
#include "game/material_fields.inc"
};

const char *const IMPENETRABLE = "impenetrable";

// --- the port's own values ------------------------------------------------------------------------

struct S_Name {
    const char *name;
    int number;
};
const S_Name BORDERS[] = {
    {"none", MATERIAL_NO_BORDER},
    {"stops_shots", MATERIAL_BORDER_STOPS_SHOTS},
    {"passes_shots", MATERIAL_BORDER_PASSES_SHOTS},
};
const S_Name DAMAGES[] = {
    {"environment", MATERIAL_DAMAGE_ENVIRONMENT},
    {"cold_water", MATERIAL_DAMAGE_COLD_WATER},
    {"swamp", MATERIAL_DAMAGE_SWAMP},
};
const S_Name FOOTPRINTS[] = {
    {"none", MATERIAL_FOOTPRINT_NONE},
    {"snow", MATERIAL_FOOTPRINT_SNOW},
    {"sand", MATERIAL_FOOTPRINT_SAND},
    {"dirt", MATERIAL_FOOTPRINT_DIRT},
};

using Bands = float[3];

struct S_Rule {
    const char *key;
    E_Use use;
    bool S_MaterialRules::*flag;                        // one of these four
    float S_MaterialRules::*number;
    int S_MaterialRules::*choice;
    Bands S_MaterialRules::*bands;                      // each 0 to 1
    float smallest, largest;                            // number
    const S_Name *names;                                // choice
    int nameCount;
};

constexpr S_Rule Flag(const char *key, bool S_MaterialRules::*member, E_Use use)
{
    return {key, use, member, nullptr, nullptr, nullptr, 0.0f, 0.0f, nullptr, 0};
}
constexpr S_Rule Number(const char *key, float S_MaterialRules::*member, float smallest, float largest)
{
    return {key, USE_RULE, nullptr, member, nullptr, nullptr, smallest, largest, nullptr, 0};
}
template <int COUNT> constexpr S_Rule Choice(const char *key, int S_MaterialRules::*member, const S_Name (&names)[COUNT], E_Use use)
{
    return {key, use, nullptr, nullptr, member, nullptr, 0.0f, 0.0f, names, COUNT};
}

const S_Rule RULES[] = {
    Flag("water", &S_MaterialRules::water, USE_RULE),
    Flag("minefield", &S_MaterialRules::minefield, USE_RULE),
    Flag("always_solid", &S_MaterialRules::alwaysSolid, USE_RULE),
    Flag("fragile", &S_MaterialRules::fragile, USE_RULE),
    Choice("border", &S_MaterialRules::border, BORDERS, USE_RULE),
    Number("ground_damage", &S_MaterialRules::groundDamage, -1.0f, 1000.0f),
    Number("dog_ground_damage", &S_MaterialRules::dogGroundDamage, -1.0f, 1000.0f),
    Choice("ground_damage_kind", &S_MaterialRules::groundDamageKind, DAMAGES, USE_RULE),
    Number("body_bounce", &S_MaterialRules::bodyBounce, 0.0f, 1.0f),
    Flag("strafe_shots", &S_MaterialRules::strafeShots, USE_RULE),
    Flag("strafe_dust", &S_MaterialRules::strafeDust, USE_LOOK),
    Flag("step_dust", &S_MaterialRules::stepDust, USE_LOOK),
    Choice("footprint", &S_MaterialRules::footprint, FOOTPRINTS, USE_LOOK),
    Flag("pass_effect", &S_MaterialRules::passEffect, USE_LOOK),
    Flag("tyre_squeal", &S_MaterialRules::tyreSqueal, USE_LOOK),
    Flag("skid_marks", &S_MaterialRules::skidMarks, USE_LOOK),
    {"sound_absorption", USE_LOOK, nullptr, nullptr, nullptr, &S_MaterialRules::soundAbsorption, 0.0f, 0.0f, nullptr, 0},
};

// --- looking up -----------------------------------------------------------------------------------

const S_Field *FindField(const std::string &key)
{
    const S_Field *found = std::find_if(std::begin(FIELDS), std::end(FIELDS), [&](const S_Field &field) { return key == field.key; });
    return found != std::end(FIELDS) ? found : nullptr;
}

const S_Rule *FindRule(const std::string &key)
{
    const S_Rule *found = std::find_if(std::begin(RULES), std::end(RULES), [&](const S_Rule &rule) { return key == rule.key; });
    return found != std::end(RULES) ? found : nullptr;
}

const S_Name *FindChoice(const S_Rule &rule, const std::string &name)
{
    const S_Name *end = rule.names + rule.nameCount;
    const S_Name *found = std::find_if(rule.names, end, [&](const S_Name &known) { return name == known.name; });
    return found != end ? found : nullptr;
}

// --- checking -------------------------------------------------------------------------------------

bool CheckField(const S_Field &field, const S_Value &value, std::string &wanted)
{
    switch (field.type) {
    case TYPE_NOTE:
        wanted = "a text";
        return value.kind == toml_file::TEXT;
    case TYPE_COST:
        wanted = std::string("a whole number or \"") + IMPENETRABLE + "\"";
        return value.kind == toml_file::TEXT ? value.text == IMPENETRABLE : IsInt32(value);
    case TYPE_INT:
        wanted = "a whole number";
        return IsInt32(value);
    default:
        wanted = "a number";
        return IsNumber(value);
    }
}

bool CheckRule(const S_Rule &rule, const S_Value &value, std::string &wanted)
{
    if (rule.flag) {
        wanted = "true or false";
        return value.kind == toml_file::FLAG;
    }
    if (rule.number) {
        wanted = "a number from " + NumberText(rule.smallest) + " to " + NumberText(rule.largest);
        return IsNumberIn(value, rule.smallest, rule.largest);
    }
    if (rule.choice) {
        wanted = "one of: ";
        for (int i = 0; i < rule.nameCount; ++i)
            wanted += (i ? ", " : "") + std::string(rule.names[i].name);
        return value.kind == toml_file::TEXT && FindChoice(rule, value.text);
    }
    wanted = "three numbers from 0 to 1, as [0.1, 0.2, 0.3]";
    return value.kind == toml_file::ARRAY && value.elements.size() == 3 &&
           std::all_of(value.elements.begin(), value.elements.end(), [](const S_Value &band) { return IsNumberIn(band, 0.0f, 1.0f); });
}

void CheckMaterial(S_Value &material, const std::string &name, Problems &problems)
{
    Keep(material, [&](const std::string &key, S_Value &value) {
        const std::string full = name + "." + key;
        std::string wanted;
        if (const S_Field *field = FindField(key))
            return IsRight(CheckField(*field, value, wanted), value, full, wanted, problems);
        if (const S_Rule *rule = FindRule(key))
            return IsRight(CheckRule(*rule, value, wanted), value, full, wanted, problems);
        Say(problems, value, full, "is not known");
        return false;
    });
}

// --- applying -------------------------------------------------------------------------------------

template <class T> void WriteAt(S_MaterialDef &record, int offset, T value)
{
    static_assert(sizeof value == 4, "the records have nothing else");
    std::memcpy(reinterpret_cast<char *>(&record) + offset, &value, sizeof value);
}

S_MaterialDef NewRecord()
{
    S_MaterialDef record = {};
    for (const S_Field &field : FIELDS) {
        if (field.type == TYPE_FLOAT)
            WriteAt(record, field.offset, field.start);
        else if (field.type != TYPE_NOTE)
            WriteAt(record, field.offset, static_cast<int32_t>(field.start));
    }
    return record;
}

void WriteField(S_MaterialDef &record, const S_Field &field, const S_Value &value)
{
    if (field.type == TYPE_FLOAT)
        WriteAt(record, field.offset, static_cast<float>(value.number));
    else if (field.type != TYPE_NOTE)
        WriteAt(record, field.offset, value.kind == toml_file::TEXT ? int32_t{-1} : static_cast<int32_t>(value.integer));
}

void WriteRule(S_MaterialRules &rules, const S_Rule &rule, const S_Value &value)
{
    if (rule.flag)
        rules.*rule.flag = value.flag;
    else if (rule.number)
        rules.*rule.number = static_cast<float>(value.number);
    else if (rule.choice)
        rules.*rule.choice = FindChoice(rule, value.text)->number;
    else
        std::transform(value.elements.begin(), value.elements.end(), rules.*rule.bands,
                       [](const S_Value &band) { return static_cast<float>(band.number); });
}

template <class T> void AddBits(C_Fnv &sum, const T &value)
{
    uint32_t bits;
    static_assert(sizeof value == sizeof bits, "32 bits");
    std::memcpy(&bits, &value, sizeof bits);
    sum.Add(bits);
}

}  // namespace

void CheckMaterialLayer(S_Value &layer, Problems &problems)
{
    Keep(layer, [&](const std::string &key, S_Value &materials) {
        if (key != "materials") {
            Say(problems, materials, key, "is not known");
            return false;
        }
        if (!IsTable(materials, key, problems))
            return false;
        Keep(materials, [&](const std::string &name, S_Value &material) {
            const std::string full = key + "." + name;
            if (EntryNumber(name, MAX_MATERIALS) < 0) {
                Say(problems, material, full, "is not a material: 0 to " + std::to_string(MAX_MATERIALS - 1));
                return false;
            }
            if (!IsTable(material, full, problems))
                return false;
            CheckMaterial(material, full, problems);
            return true;
        });
        return true;
    });
}

void ApplyMaterialLayers(S_MaterialTable &table, const S_Value &values, Problems &problems)
{
    const S_Value *materials = values.Find("materials");
    if (!materials)
        return;
    // New materials: those past the table's end that have a name. (Our own file has rules for materials that a mod's
    // hdmaterials.def may be without: they alone do not make one, and neither does a change of its values.)
    size_t count = table.records.size();
    for (const toml_file::S_Entry &entry : materials->entries) {
        if (entry.value.Find("name"))
            count = std::max(count, static_cast<size_t>(EntryNumber(entry.key, MAX_MATERIALS)) + 1);
    }
    table.records.resize(count, NewRecord());
    for (const toml_file::S_Entry &entry : materials->entries) {
        const size_t id = static_cast<size_t>(EntryNumber(entry.key, MAX_MATERIALS));
        bool said = false;
        for (const toml_file::S_Entry &value : entry.value.entries) {
            if (const S_Rule *rule = FindRule(value.key)) {
                WriteRule(table.rules[id], *rule, value.value);
            } else if (const S_Field *field = FindField(value.key)) {
                if (id < count) {
                    WriteField(table.records[id], *field, value.value);
                } else if (!said) {
                    Say(problems, value.value, "materials." + entry.key, "is a new material and has no \"name\"");
                    said = true;
                }
            }
        }
    }
}

bool ReadGameMaterialTable(S_MaterialTable &table, Problems &problems)
{
    std::string file;
    const bool read = data_tables::ReadGameFile("tables\\hdmaterials.def", file);
    table = S_MaterialTable();
    table.records.resize(file.size() / sizeof(S_MaterialDef));
    if (!table.records.empty())
        std::memcpy(static_cast<void *>(table.records.data()), file.data(), table.records.size() * sizeof(S_MaterialDef));
    ApplyMaterialLayers(table, data_tables::Read("materials", CheckMaterialLayer, problems, {{"materials"}, "name"}), problems);
    return read;
}

uint32_t MaterialTableChecksum(const S_MaterialTable &table)
{
    C_Fnv sum;
    sum.Add(static_cast<uint32_t>(table.records.size()));
    for (const S_MaterialDef &record : table.records) {
        for (const S_Field &field : FIELDS) {
            if (field.use != USE_RULE)
                continue;
            uint32_t value;
            std::memcpy(&value, reinterpret_cast<const char *>(&record) + field.offset, sizeof value);
            sum.Add(value);
        }
    }
    // (Of every number: they count for those past the table too.)
    for (const S_MaterialRules &rules : table.rules) {
        for (const S_Rule &rule : RULES) {
            if (rule.use != USE_RULE)
                continue;
            if (rule.flag)
                sum.Add(static_cast<uint32_t>(rules.*rule.flag));
            else if (rule.number)
                AddBits(sum, rules.*rule.number);
            else if (rule.choice)
                AddBits(sum, rules.*rule.choice);
        }
    }
    return sum.Get();
}

void DescribeMaterials(table_schema::S_Schema &schema)
{
    table_schema::S_Node node;
    node.path = "materials.*";
    node.part = "record";
    node.size = sizeof(S_MaterialDef);
    for (const S_Field &field : FIELDS) {
        table_schema::S_Field about;
        about.key = field.key;
        about.rule = field.use == USE_RULE;
        about.offset = field.offset;
        about.start = field.start;
        about.type = field.type == TYPE_NOTE ? table_schema::TEXT : field.type == TYPE_FLOAT ? table_schema::NUMBER : table_schema::WHOLE;
        about.stored = field.type == TYPE_NOTE ? "text32" : field.type == TYPE_FLOAT ? "float32" : "int32";
        if (field.type == TYPE_COST) {
            about.names = {IMPENETRABLE};
            about.numbers = {-1};
        }
        node.fields.push_back(std::move(about));
    }
    for (const S_Rule &rule : RULES) {
        table_schema::S_Field about;
        about.key = rule.key;
        about.rule = rule.use == USE_RULE;
        about.limited = rule.number || rule.bands;
        about.smallest = rule.smallest;
        about.largest = rule.bands ? 1.0f : rule.largest;
        about.type = rule.flag ? table_schema::FLAG : rule.choice ? table_schema::NAME : table_schema::NUMBER;
        for (int i = 0; i < rule.nameCount; ++i)
            about.names.push_back(rule.names[i].name);
        if (rule.bands) {
            about.list = true;
            about.fewest = about.most = 3;
        }
        node.fields.push_back(std::move(about));
    }
    table_schema::S_Table table;
    table.name = "materials";
    table.entries.push_back({"materials.*", {}, MAX_MATERIALS, "name"});
    table.nodes.push_back(std::move(node));
    schema.tables.push_back(std::move(table));
}
