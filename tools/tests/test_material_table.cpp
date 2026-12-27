// The materials' table (src/game/material_table.h): every value the files can give, what a wrong file does, what is in the
// checksum, and that data/tables/materials.toml is the original's code.
//
// With arguments it compares real tables instead (they are the game's, so not in ctest):
//   test_material_table HDMATERIALS.DEF MATERIALS.TOML [BASE.DEF]   that the file, over BASE.DEF or alone, makes the same
//                                                                   table (tools/tables/convert_materials.py)
#include "game/material_table.h"

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "game/data_tables.h"

S_MaterialRules g_materialRules[MAX_MATERIALS + 1];

namespace {

using Problems = std::vector<std::string>;

int g_failed;
std::string g_file, g_layer;                            // hdmaterials.def ("": none) and Tables\OpenHD2\materials.toml
bool g_useBuiltIn = true;

#define CHECK(condition) Check((condition), #condition, __LINE__)
bool Check(bool right, const char *what, int line)
{
    if (!right) {
        ++g_failed;
        std::printf("line %d: %s\n", line, what);
    }
    return right;
}

}  // namespace

// The game's files.
bool data_tables::ReadGameFile(const std::string &path, std::string &content)
{
    CHECK(path == "tables\\hdmaterials.def");
    content = g_file;
    return !g_file.empty();
}

toml_file::S_Value data_tables::Read(const char *name, CheckFunction check, Problems &problems, const S_NewEntries &)
{
    toml_file::S_Value values, over;
    std::string error;
    if (g_useBuiltIn) {
        CHECK(toml_file::Parse(BuiltIn(name), "materials.toml", values, error));
        check(values, problems);
        CHECK(problems.empty());
    }
    if (!toml_file::Parse(g_layer, "test.toml", over, error))
        problems.push_back(error);
    check(over, problems);
    toml_file::Merge(values, std::move(over));
    return values;
}

namespace {

// `count` records of zeros with `layer` over the built-in file.
S_MaterialTable Make(size_t count, const std::string &layer, Problems &problems)
{
    g_file.assign(count * sizeof(S_MaterialDef), '\0');
    g_layer = layer;
    S_MaterialTable table;
    CHECK(ReadGameMaterialTable(table, problems) == (count != 0));
    return table;
}

S_MaterialTable Make(size_t count, const std::string &layer)
{
    Problems problems;
    S_MaterialTable table = Make(count, layer, problems);
    for (const std::string &problem : problems)
        std::printf("  %s\n", problem.c_str());
    CHECK(problems.empty());
    return table;
}

struct S_TestField {
    std::string key, type;
    size_t offset;
    bool rule;
};
const S_TestField FIELDS[] = {
#define MATERIAL_FIELD(key, type, offset, start, use) {key, #type, offset, std::string(#use) == "RULE"},
#include "game/material_fields.inc"
};

template <class T> T At(const S_MaterialDef &record, size_t offset)
{
    T value;
    std::memcpy(&value, reinterpret_cast<const char *>(&record) + offset, sizeof value);
    return value;
}

// Every value of a record has its key, and goes to its member alone.
void TestFields()
{
    const std::pair<const char *, size_t> members[] = {
#define MEMBER(key, member) {key, offsetof(S_MaterialDef, member)}
        MEMBER("name", name), MEMBER("footstep_sound", footstepSound), MEMBER("dog_footstep_sound", dogFootstepSound),
        MEMBER("absorption", absorption), MEMBER("penetration_cost", penetrationCost), MEMBER("hit_sound", hitSound),
        MEMBER("alternate_hit_sound", hitSoundAlternate), MEMBER("unknown_38", unknown38), MEMBER("hit_effect", hitEffect),
        MEMBER("unknown_40", unknown40[0]), MEMBER("unknown_44", unknown40[1]), MEMBER("unknown_48", unknown40[2]),
        MEMBER("explosion_effect", explosionEffect), MEMBER("decal", decal), MEMBER("explosion_decal", explosionDecal),
        MEMBER("unknown_58", unknown58), MEMBER("unknown_5c", unknown5C), MEMBER("car_friction", carFriction),
        MEMBER("car_bounce", carBounce), MEMBER("car_unknown_e0", carUnknownE0), MEMBER("car_unknown_e4", carUnknownE4),
        MEMBER("car_unknown_e8", carUnknownE8), MEMBER("car_unknown_ec", carUnknownEC), MEMBER("car_unknown_f0", carUnknownF0),
        MEMBER("car_dust_effect", carDustEffect), MEMBER("car_skid_effect", carSkidEffect),
        MEMBER("car_contact_effect", carContactEffect),
#undef MEMBER
    };
    constexpr size_t COUNT = sizeof members / sizeof members[0];
    if (!CHECK(COUNT == sizeof FIELDS / sizeof FIELDS[0]))
        return;
    const uint32_t before = MaterialTableChecksum(Make(3, ""));
    size_t covered = 0x78;                              // (0x60 to 0xD7: no key)
    for (size_t i = 0; i < COUNT; ++i) {
        const S_TestField &field = FIELDS[i];
        if (!CHECK(field.key == members[i].first && field.offset == members[i].second))
            std::printf("  %s\n", field.key.c_str());
        covered += field.type == "NOTE" ? 0x20 : 4;
        const S_MaterialTable table = Make(3, "[materials.1]\n" + field.key + " = " +
                                                  (field.type == "NOTE" ? "\"Kámen\"" : field.type == "FLOAT" ? "1.5" : "-7") + "\n");
        S_MaterialDef expected = {};
        const float number = 1.5f;
        const int32_t integer = -7;
        if (field.type != "NOTE")
            std::memcpy(reinterpret_cast<char *>(&expected) + field.offset,
                        field.type == "FLOAT" ? static_cast<const void *>(&number) : &integer, 4);
        CHECK(table.records.size() == 3 && std::memcmp(&table.records[1], &expected, sizeof expected) == 0);
        const S_MaterialDef zero = {};
        CHECK(std::memcmp(&table.records[0], &zero, sizeof zero) == 0 && std::memcmp(&table.records[2], &zero, sizeof zero) == 0);
        // What only shows or sounds is not in the checksum.
        if (!CHECK((MaterialTableChecksum(table) != before) == field.rule))
            std::printf("  %s\n", field.key.c_str());
    }
    CHECK(covered == sizeof(S_MaterialDef));
    CHECK(Make(1, "[materials.0]\npenetration_cost = \"impenetrable\"\n").records[0].penetrationCost == MATERIAL_IMPENETRABLE);
    CHECK(Make(1, "[materials.0]\npenetration_cost = 60\nabsorption = 5\n").records[0].penetrationCost == 60);
}

void TestNewMaterials()
{
    // A name makes one; those between are as new. The built-in file's rules make none.
    const S_MaterialTable table = Make(98, "[materials.120]\nname = \"Linoleum\"\nabsorption = 20\nwater = true\n");
    CHECK(Make(98, "").records.size() == 98 && table.records.size() == 121);
    for (const size_t id : {size_t{98}, size_t{119}, size_t{120}}) {
        const S_MaterialDef &record = table.records[id];
        CHECK(record.absorption == (id == 120 ? 20u : 0u) && record.penetrationCost == MATERIAL_IMPENETRABLE);
        CHECK(record.footstepSound == -1 && record.dogFootstepSound == -1 && record.hitSound == -1 && record.decal == -1);
        CHECK(record.hitEffect == 0 && record.explosionEffect == 0 && record.carFriction == 0.0f && record.name[0] == '\0');
    }
    CHECK(table.rules[120].water && !table.rules[119].water && table.records[97].hitSound == 0);
    CHECK(MaterialTableChecksum(Make(98, "")) != MaterialTableChecksum(Make(101, "")));

    // Without a name: said once, its rules count all the same.
    Problems problems;
    const S_MaterialTable without = Make(98, "[materials.98]\nhit_sound = 3\ndecal = 1\nwater = true\n", problems);
    CHECK(without.records.size() == 98 && without.rules[98].water && without.rules[98].minefield);
    CHECK(problems == Problems{"test.toml, line 3: materials.98 is a new material and has no \"name\""});   // ("decal")
    CHECK(Make(0, "").records.empty() && Make(0, "").rules[70].water);

    // A table that does not end with a whole record; the original's end counts.
    g_file.assign(2 * sizeof(S_MaterialDef) + 17, '\1');
    g_layer.clear();
    S_MaterialTable cut;
    problems.clear();
    CHECK(ReadGameMaterialTable(cut, problems) && cut.records.size() == 2 && cut.records[1].absorption == 0x01010101);
}

void TestWrongValues()
{
    const std::pair<const char *, const char *> wrong[] = {
        {"[materials.256]\nwater = true", "line 1: materials.256 is not a material: 0 to 255"},
        {"[materials.07]\nwater = true", "line 1: materials.07 is not a material: 0 to 255"},
        {"[materials.wood]\nwater = true", "line 1: materials.wood is not a material: 0 to 255"},
        {"[surfaces]", "line 1: surfaces is not known"},
        {"materials = 3", "line 1: materials is not a table"},
        {"[materials]\n5 = true", "line 2: materials.5 is not a table"},
        {"[materials.5]\nwet = true", "line 2: materials.5.wet is not known"},
        {"[materials.5]\nwater = 1", "line 2: materials.5.water has to be true or false"},
        {"[materials.5]\nabsorption = 1.5", "line 2: materials.5.absorption has to be a whole number"},
        {"[materials.5]\npenetration_cost = \"none\"",
         "line 2: materials.5.penetration_cost has to be a whole number or \"impenetrable\""},
        {"[materials.5]\nhit_sound = 3000000000", "line 2: materials.5.hit_sound has to be a whole number"},
        {"[materials.5]\ncar_friction = nan", "line 2: materials.5.car_friction has to be a number"},
        {"[materials.5]\nname = 5", "line 2: materials.5.name has to be a text"},
        {"[materials.5]\nborder = \"yes\"", "line 2: materials.5.border has to be one of: none, stops_shots, passes_shots"},
        {"[materials.5]\nbody_bounce = 1.1", "line 2: materials.5.body_bounce has to be a number from 0 to 1"},
        {"[materials.5]\nground_damage = -2", "line 2: materials.5.ground_damage has to be a number from -1 to 1000"},
        {"[materials.5]\nsound_absorption = [0.1, 0.2]",
         "line 2: materials.5.sound_absorption has to be three numbers from 0 to 1, as [0.1, 0.2, 0.3]"},
        {"[materials.5]\nsound_absorption = [0.1, 0.2, 2]",
         "line 2: materials.5.sound_absorption has to be three numbers from 0 to 1, as [0.1, 0.2, 0.3]"},
    };
    const uint32_t before = MaterialTableChecksum(Make(20, ""));
    for (const auto &[text, problem] : wrong) {
        Problems problems;
        const S_MaterialTable table = Make(20, text, problems);
        if (!CHECK(problems == Problems{std::string("test.toml, ") + problem}))
            std::printf("  %s\n", problems.empty() ? "nothing said" : problems[0].c_str());
        CHECK(MaterialTableChecksum(table) == before);
    }
    // The rest of such a material counts.
    Problems problems;
    const S_MaterialTable table = Make(20, "[materials.5]\nwater = 1\nfragile = true\nabsorption = 9\n", problems);
    CHECK(problems.size() == 1 && table.rules[5].fragile && !table.rules[5].water && table.records[5].absorption == 9);
}

// The port's values: read, and in the checksum when they change the play.
void TestRules()
{
    const uint32_t before = MaterialTableChecksum(Make(20, ""));
    const std::pair<const char *, bool> rules[] = {
        {"water = true", true}, {"minefield = true", true}, {"always_solid = true", true}, {"fragile = true", true},
        {"border = \"stops_shots\"", true}, {"border = \"passes_shots\"", true}, {"ground_damage = 0.5", true},
        {"dog_ground_damage = 0.5", true}, {"ground_damage_kind = \"swamp\"", true}, {"body_bounce = 0.4", true},
        {"strafe_shots = true", true}, {"strafe_dust = true", false}, {"step_dust = true", false},
        {"footprint = \"snow\"", false}, {"pass_effect = true", false}, {"tyre_squeal = true", false},
        {"skid_marks = true", false}, {"sound_absorption = [0.1, 0.2, 1]", false}};
    for (const auto &[text, counts] : rules) {
        // (Of a material past the table too.)
        for (const char *id : {"5", "200"}) {
            if (!CHECK((MaterialTableChecksum(Make(20, std::string("[materials.") + id + "]\n" + text)) != before) == counts))
                std::printf("  %s\n", text);
        }
    }
    const S_MaterialRules all = Make(20, "[materials.5]\nwater = true\nminefield = true\nalways_solid = true\nfragile = true\n"
                                         "border = \"passes_shots\"\nground_damage = 0.5\ndog_ground_damage = -1\n"
                                         "ground_damage_kind = \"swamp\"\nbody_bounce = 0\nstrafe_shots = true\n"
                                         "strafe_dust = true\nstep_dust = true\nfootprint = \"dirt\"\npass_effect = true\n"
                                         "tyre_squeal = true\nskid_marks = true\nsound_absorption = [0, 0.25, 1]\n").rules[5];
    CHECK(all.water && all.minefield && all.alwaysSolid && all.fragile && all.border == MATERIAL_BORDER_PASSES_SHOTS);
    CHECK(all.groundDamage == 0.5f && all.dogGroundDamage == -1.0f && all.groundDamageKind == MATERIAL_DAMAGE_SWAMP);
    CHECK(all.bodyBounce == 0.0f && all.strafeShots && all.strafeDust && all.stepDust);
    CHECK(all.footprint == MATERIAL_FOOTPRINT_DIRT && all.passEffect && all.tyreSqueal && all.skidMarks);
    CHECK(all.soundAbsorption[0] == 0.0f && all.soundAbsorption[1] == 0.25f && all.soundAbsorption[2] == 1.0f);
}

// --- the original's code --------------------------------------------------------------------------

float OriginalBodyBounce(int material)                  // 0x007ce420
{
    if ((material >= 0x0B && material <= 0x14) || (material >= 0x42 && material <= 0x48) || (material >= 0x55 && material <= 0x5F))
        return 0.5f;
    if ((material >= 0x15 && material <= 0x1E) || (material >= 0x26 && material <= 0x41))
        return 0.25f;
    if ((material >= 0x1F && material <= 0x25) || (material >= 0x49 && material <= 0x54))
        return 0.75f;
    return 1.0f;
}

const char *OriginalFootprint(int material)             // 0x0084f548
{
    switch (material) {
    case 34: case 35: case 36: case 91: return "s_";
    case 41: case 42: case 86: return "a_";
    case 43: case 44: return "d_";
    default: return "";
    }
}

void TestOriginalRules()
{
    const S_MaterialTable table = Make(98, "");
    std::copy(table.rules.begin(), table.rules.end(), g_materialRules);
    for (int id = -6; id < 300; ++id) {
        const S_MaterialRules &rules = GetMaterialRules(id);
        const int failed = g_failed;
        CHECK(rules.water == (id == 0x1F || id == 0x20 || id == 0x46));
        CHECK(rules.minefield == (id == 0x44 || id == 0x45 || id == 0x62));
        CHECK(rules.alwaysSolid == (id == 0x43 || id == 0x55));
        CHECK(rules.fragile == (id == 62));
        CHECK(rules.border == (id == 76 ? MATERIAL_BORDER_STOPS_SHOTS : id == 77 ? MATERIAL_BORDER_PASSES_SHOTS : MATERIAL_NO_BORDER));
        CHECK(rules.groundDamage == (id == 0x46 ? 0.12f : id == 0x47 ? 0.16f : id == 0x5A ? 0.14f
                                     : id == 0x48 || id == 0x5D ? -1.0f : 0.0f));
        CHECK(rules.dogGroundDamage == (id == 0x46 ? 0.01f : id == 0x47 ? 0.03f : id == 0x5A ? 0.02f : id == 0x48 ? 0.5f
                                        : id == 0x5D ? -1.0f : 0.0f));
        CHECK(rules.groundDamageKind == (id == 0x46 ? MATERIAL_DAMAGE_COLD_WATER : id == 0x5D ? MATERIAL_DAMAGE_SWAMP
                                                                                              : MATERIAL_DAMAGE_ENVIRONMENT));
        CHECK(rules.bodyBounce == OriginalBodyBounce(id));
        CHECK(rules.strafeShots == (id == 42) && rules.strafeDust == (id == 42 || id == 0x44));
        CHECK(rules.stepDust == (id == 0x29 || id == 0x2A));
        const char *const prints[] = {"", "s_", "a_", "d_"};
        CHECK(std::string(prints[rules.footprint]) == OriginalFootprint(id));
        CHECK(rules.passEffect == ((id > 30 && id < 35) || id == 41 || id == 43 || id == 62 || id == 70));
        const bool hard = id == 0x30 || (id >= 0x33 && id <= 0x37) || id == 0x40 || id == 0x41 || id == 0x5F;
        CHECK(rules.tyreSqueal == hard && rules.skidMarks == hard);
        if (g_failed != failed)
            std::printf("  material %d\n", id);
    }
}

// --- real tables -----------------------------------------------------------------------------------

std::string ReadFile(const char *path)
{
    std::string data;
    if (FILE *file = std::fopen(path, "rb")) {
        char buffer[4096];
        for (size_t size; (size = std::fread(buffer, 1, sizeof buffer, file)) != 0;)
            data.append(buffer, size);
        std::fclose(file);
    }
    return data;
}

int CompareTables(const char *real, const char *toml, const char *base)
{
    const std::string expected = ReadFile(real);
    g_useBuiltIn = false;
    g_file = base ? ReadFile(base) : std::string();
    g_layer = ReadFile(toml);
    S_MaterialTable table;
    Problems problems;
    CHECK(ReadGameMaterialTable(table, problems) == !g_file.empty());
    for (const std::string &problem : problems)
        std::printf("%s\n", problem.c_str());
    const size_t count = expected.size() / sizeof(S_MaterialDef);
    if (count == 0 || g_layer.empty() || table.records.size() != count) {
        std::printf("%zu records, not %zu\n", table.records.size(), count);
        return 1;
    }
    for (size_t id = 0; id < count; ++id) {
        const char *made = reinterpret_cast<const char *>(&table.records[id]);
        // (Without the names, which the game does not load.)
        constexpr size_t NAME = sizeof S_MaterialDef::name;
        if (std::memcmp(made + NAME, expected.data() + id * sizeof(S_MaterialDef) + NAME, sizeof(S_MaterialDef) - NAME) != 0) {
            std::printf("material %zu is different\n", id);
            ++g_failed;
        }
    }
    std::printf("%zu materials, %d different\n", count, g_failed);
    return g_failed != 0 || !problems.empty();
}

}  // namespace

int main(int argc, char **argv)
{
    if (argc > 2)
        return CompareTables(argv[1], argv[2], argc > 3 ? argv[3] : nullptr);
    TestFields();
    TestNewMaterials();
    TestWrongValues();
    TestRules();
    TestOriginalRules();
    if (g_failed == 0)
        std::printf("material table: all right\n");
    return g_failed != 0;
}
