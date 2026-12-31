// The item table and the holsters (src/game/item_table.h, holster_table.h): every value the files can give, against the
// item classes that read them (item_defs.cpp itself, with a faked engine), what a wrong file does, and that the files of
// data/tables are the original's code.
//
// With arguments it compares real tables instead (they are the game's, so not in ctest):
//   test_item_table ITEMS.SAV                          that each item is worn where the original's code has it
//   test_item_table ITEMS.SAV ITEMS.TOML [BASE.SAV]    and that the file, over BASE.SAV or alone, makes the same table
//                                                      (hd2mod convert)
#include "game/item_table.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "game/burst_times.h"
#include "game/data_tables.h"
#include "game/holster_table.h"
#include "game/items_module.h"
#include "game/resource_cache.h"
#include "ls3d/igraph.h"

// --- what item_defs.cpp needs of the game and the engine --------------------------------------------

namespace {

// Model files: the name of each, and of the one mesh in it. The driver and the model that is open are fakes whose method
// tables have only what C_ItemDef::GetModel calls, in the slots of i3d.h.
std::map<std::string, std::string> g_modelFiles;
std::string g_openMesh;                                 // of the file that is open
int g_meshFrame;                                        // stands for the mesh

struct S_FakeEngine {
    void **methods;
};
uint32_t __stdcall FakeRelease(S_FakeEngine *) { return 0; }
I3D_frame *__stdcall FakeFindChildFrame(S_FakeEngine *, const char *name, uint32_t)
{
    return !name || g_openMesh == name ? reinterpret_cast<I3D_frame *>(&g_meshFrame) : nullptr;
}
void *g_driverMethods[0x100 / 4], *g_modelMethods[0x100 / 4];
S_FakeEngine g_fakeDriver = {g_driverMethods}, g_fakeModel = {g_modelMethods};
I3D_frame *__stdcall FakeCreateFrame(S_FakeEngine *, int) { return reinterpret_cast<I3D_frame *>(&g_fakeModel); }

}  // namespace

template <class T> C_ResourceCache<T>::~C_ResourceCache() {}
template <class T> HRESULT C_ResourceCache<T>::OpenInto(T *, const char *name, uint32_t, void *, void *, int)
{
    const auto file = g_modelFiles.find(name);
    if (file == g_modelFiles.end())
        return I3D_OK + 1;
    g_openMesh = file->second;
    return I3D_OK;
}
I3D_model *C_ModelCache::Create() { return nullptr; }
void C_ModelCache::Duplicate(I3D_model *, I3D_model *) {}
C_ModelCache g_modelCache;
extern "C" I3D_driver *I3DGetDriver() { return reinterpret_cast<I3D_driver *>(&g_fakeDriver); }
extern "C" IGraph *GetIGraph() { return nullptr; }
bool CloneFrameTree(I3D_frame *&copy, I3D_frame *source, I3D_frame *)
{
    copy = source;
    return true;
}
void ReleaseFrameTree(I3D_frame *) {}
C_ItemDef *GetItemDef(int) { return nullptr; }

namespace {

int g_failed;

#define CHECK(condition) Check((condition), #condition, __LINE__)
bool Check(bool right, const char *what, int line)
{
    if (!right) {
        ++g_failed;
        std::printf("line %d: %s\n", line, what);
    }
    return right;
}

using Problems = std::vector<std::string>;

toml_file::S_Value Layer(const std::string &text, Problems &problems, const char *file = "test.toml")
{
    toml_file::S_Value layer;
    std::string error;
    if (!toml_file::Parse(text, file, layer, error))
        problems.push_back(error);
    CheckItemLayer(layer, problems);
    return layer;
}

ItemTable Empty() { return ItemTable(ITEMS_TABLE_SLOTS); }

// The built-in items.toml, and `text` over it.
ItemTable Apply(ItemTable table, const std::string &text, Problems &problems)
{
    toml_file::S_Value values = Layer(data_tables::BuiltIn("items"), problems, "items.toml");
    toml_file::Merge(values, Layer(text, problems));
    ApplyItemLayers(table, values, problems);
    return table;
}

ItemTable Make(const std::string &text)
{
    Problems problems;
    ItemTable table = Apply(Empty(), text, problems);
    for (const std::string &problem : problems)
        std::printf("  %s\n", problem.c_str());
    CHECK(problems.empty());
    return table;
}

std::unique_ptr<C_ItemDef> Define(const ItemTable &table, int id)
{
    const S_ItemRecord &record = table[static_cast<size_t>(id)];
    std::unique_ptr<C_ItemDef> def;
    if (!record.present)
        return def;
    if (record.type == ITEM_AMMO)
        def.reset(new C_AmmoItemDef(id));
    else if (record.type == ITEM_ANIMATED)
        def.reset(new C_AnimatedItemDef(id));
    else
        def.reset(new C_StaticItemDef(id));
    int size = ITEM_RECORD_STREAM;
    def->SetRules(record.rules);
    def->Load(&size, record.stream.data());
    return def;
}

// --- items.sav's values ---------------------------------------------------------------------------

struct S_TestField {
    const char *part, *key, *type;
};
const S_TestField FIELDS[] = {
#define ITEM_FIELD(part, key, type, offset, start, names, use) {#part, key, #type},
#include "game/item_fields.inc"
};
struct S_TestComponent {
    const char *part, *key;
};
const S_TestComponent COMPONENTS[] = {
#define ITEM_COMPONENT(part, key, size) {#part, key},
#include "game/item_fields.inc"
};

// The part's values as TOML, each different from all others and from what a new item starts with.
std::string Values(const std::string &part, int &next)
{
    std::string text;
    for (const S_TestField &field : FIELDS) {
        if (part != field.part)
            continue;
        const std::string type = field.type, number = std::to_string(++next);
        text += std::string(field.key) + " = ";
        if (type == "INT")
            text += number;
        else if (type == "FLOAT")
            text += number + ".25";
        else if (type == "BOOL")
            text += "true";
        else
            text += "\"t" + number + "\"";
        text += "\n";
    }
    return text;
}

// Every value of every record type and component: what the classes read of the record they write again as it was.
void TestEveryValue()
{
    int next = 1000;
    for (const char *type : {"ammo", "animated", "static"}) {
        for (const S_TestComponent &first : COMPONENTS) {
            for (const S_TestComponent *second : {static_cast<const S_TestComponent *>(nullptr), &COMPONENTS[4]}) {
                if (second && !std::strcmp(second->key, first.key))
                    continue;
                const std::string part = first.part;
                std::string text = "[items.300]\nrecord = \"" + std::string(type) + "\"\ncomponents = [\"" + first.key + "\"";
                text += second ? std::string(", \"") + second->key + "\"]\n" : "]\n";
                const std::string own = !std::strcmp(type, "ammo") ? "AMMO" : !std::strcmp(type, "animated") ? "ANIMATED" : "STATIC";
                text += Values("HEAD", next) + Values(own, next);
                text += std::string("[items.300.") + first.key + "]\n" + Values(part, next);
                if (part == "MELEE" || part == "MINE" || part == "PROJECTILE" || part == "FIREARM")
                    text += Values("WEAPON", next);
                if (second)
                    text += std::string("[items.300.") + second->key + "]\n" + Values(second->part, next);
                const ItemTable table = Make(text);
                const std::unique_ptr<C_ItemDef> def = Define(table, 300);
                if (!CHECK(def != nullptr))
                    continue;
                CHECK(def->GetComponent() && def->GetComponentKind() == &first - COMPONENTS);
                CHECK((def->GetSecondaryComponent() != nullptr) == (second != nullptr));
                std::vector<uint8_t> written(ITEM_RECORD_STREAM);
                int size = ITEM_RECORD_STREAM;
                def->Save(&size, written.data());
                const std::vector<uint8_t> &stream = table[300].stream;
                if (written != stream) {
                    ++g_failed;
                    for (size_t i = 0; i < stream.size(); ++i) {
                        if (written[i] != stream[i]) {
                            std::printf("%s, %s: written differently from 0x%X\n", type, first.key, static_cast<unsigned>(i));
                            break;
                        }
                    }
                }
            }
        }
    }
}

// The names mean what the classes' functions give.
void TestNames()
{
    const ItemTable table = Make(R"(
[items.499]
record = "animated"
components = ["firearm", "scope"]
name = "A rifle, with an accent: \u00E9"
text = 24999
model = "m_rifle"
weight = 4
size = 3
team = "axis"
pouch = 1
carry_mode = "rifle"
behaviour = "rifle"
attachment = "scope"
ammo_item = 498
[items.499.firearm]
damage = 90.5
can_reload = false
muzzle_velocity = 780
reload_time = 3.5
short_name = "eightchr"
[items.499.scope]
aim_mode = "k98"
fov_factor = 0.25
reticle = "my_reticle"
[items.498]
record = "ammo"
rounds = 5
[items.497]
record = "static"
components = ["backpack"]
behaviour = "backpack"
[items.497.backpack]
kind = "radio"
support = "artillery"
)");
    const std::unique_ptr<C_ItemDef> rifle = Define(table, 499), ammo = Define(table, 498), radio = Define(table, 497);
    if (!CHECK(rifle && ammo && radio))
        return;
    CHECK(rifle->GetTextId() == 24999 && rifle->GetWeight() == 4.0f && rifle->GetTeam() == 1);
    CHECK(rifle->GetCarryMode() == 3 && rifle->GetBehaviour() == ITEM_BEHAVIOUR_RIFLE && rifle->GetAmmoItemId() == 498);
    CHECK(rifle->GetUnknown0C() == 1);
    auto *firearm = static_cast<C_FirearmComp *>(rifle->GetComponent());
    CHECK(firearm->GetDamage() == 90.5f);
    auto *scope = static_cast<C_ScopeComp *>(rifle->GetSecondaryComponent());
    CHECK(scope->GetKind() == ICK_SCOPE && scope->GetAimMode() == 1);
    CHECK(rifle->GetRules().reticle == "my_reticle" && !rifle->GetRules().automatic);
    CHECK(rifle->GetRules().recoil == 0.4f && rifle->GetRules().recoilThroughReticle == 1.0f);
    CHECK(ammo->GetAmmoAmount() == 5.0f && ammo->GetBehaviour() == ITEM_BEHAVIOUR_AMMO);
    CHECK(radio->IsSupportRadio() && radio->GetRules().support == ITEM_SUPPORT_ARTILLERY);
}

// --- changing a table -----------------------------------------------------------------------------

void TestChanges()
{
    const ItemTable reloads = Make("[items.10]\nrecord = \"animated\"\ncomponents = [\"firearm\"]\nreload_animation = \"reload_3\"\n");
    CHECK(reloads[10].rules.reloadAnimation == 2);
    const ItemTable first = Make(R"(
[items.10]
record = "animated"
components = ["firearm", "scope"]
behaviour = "smg"
weight = 2.5
[items.10.firearm]
damage = 30.0
[items.10.scope]
fov_factor = 0.5
[items.11]
record = "ammo"
)");
    Problems problems;
    // Only what is given changes.
    ItemTable changed = Apply(first, "[items.10.firearm]\ndamage = 31.0\n", problems);
    CHECK(problems.empty());
    std::unique_ptr<C_ItemDef> def = Define(changed, 10);
    CHECK(static_cast<C_FirearmComp *>(def->GetComponent())->GetDamage() == 31.0f && def->GetWeight() == 2.5f);
    CHECK(changed[11].stream == first[11].stream);
    // An item is taken away; one of its components goes and the other keeps its values.
    changed = Apply(first, "[items.10]\ncomponents = [\"scope\"]\n[items.11]\npresent = false\n", problems);
    CHECK(problems.empty() && !changed[11].present);
    def = Define(changed, 10);
    CHECK(def->GetComponentKind() == ICK_SCOPE && !def->GetSecondaryComponent() && def->GetWeight() == 2.5f);
    CHECK(def->GetBehaviour() == ITEM_BEHAVIOUR_SMG);
    // The checksum: of what counts in play, not of what only shows.
    const uint32_t sum = ItemTableChecksum(first);
    CHECK(ItemTableChecksum(Apply(first, "[items.10]\nmodel = \"other\"\ntext = 5\nname = \"x\"\nholster_slot = 3\n", problems)) == sum);
    CHECK(ItemTableChecksum(Apply(first, "[items.10]\ncase_model = \"case_9x19\"\n", problems)) == sum);
    CHECK(ItemTableChecksum(Apply(first, "[items.10.firearm]\ndamage = 31\n", problems)) != sum);
    CHECK(ItemTableChecksum(Apply(first, "[items.10]\nrecoil = 0.31\n", problems)) != sum);
    CHECK(ItemTableChecksum(Apply(first, "[behaviours.smg]\nautomatic = false\n", problems)) != sum);
    CHECK(ItemTableChecksum(Apply(first, "[items.10]\ntakedown = false\n", problems)) != sum);
    CHECK(ItemTableChecksum(Apply(first, "[items.12]\nrecord = \"ammo\"\n", problems)) != sum);
    CHECK(ItemTableChecksum(changed) != sum);
    ItemTable garbage = first;
    garbage[10].stream[0x45] = 0xCD;                    // (nothing reads it)
    CHECK(ItemTableChecksum(garbage) == sum && problems.empty());
    // items.sav: read as it was written.
    std::vector<uint8_t> file;
    for (const S_ItemRecord &record : first) {
        const int32_t head[2] = {record.present, record.type};
        const auto *bytes = reinterpret_cast<const uint8_t *>(head);
        file.insert(file.end(), bytes, bytes + (record.present ? 8 : 4));
        file.insert(file.end(), record.stream.begin(), record.stream.end());
    }
    const ItemTable again = ReadItemTable(file.data(), file.size());
    CHECK(again[10].stream == first[10].stream && again[11].present && again[11].type == ITEM_AMMO && !again[12].present);
    for (size_t size = 0; size < file.size(); size += 37)
        CHECK(ReadItemTable(file.data(), size).size() == static_cast<size_t>(ITEMS_TABLE_SLOTS));
    // What follows its 500 slots is no item, whatever it looks like.
    const std::vector<uint8_t> slots = file;
    for (const uint8_t filler : {0xCD, 0x01, 0x00}) {
        file = slots;
        file.resize(ITEMS_TABLE_SIZE, filler);
        CHECK(ItemTableChecksum(ReadItemTable(file.data(), file.size())) == ItemTableChecksum(ReadItemTable(slots.data(), slots.size())));
    }
    file = slots;
    const int32_t more[2] = {1, ITEM_AMMO};
    file.insert(file.end(), reinterpret_cast<const uint8_t *>(more), reinterpret_cast<const uint8_t *>(more) + sizeof more);
    file.resize(file.size() + ITEM_RECORD_STREAM);
    CHECK(ReadItemTable(file.data(), file.size()).size() == static_cast<size_t>(ITEMS_TABLE_SLOTS));
}

// The item types that items.sav has no slot for.
// A name in items.toml itself.
void TestOwnNames()
{
    const std::string item = "[items.7]\nrecord = 'static'\n";
    const auto textOf = [](const ItemTable &table) { return Define(table, 7)->GetTextId(); };
    const ItemTable number = Make(item + "text = 1234");
    CHECK(textOf(number) == 1234 && number[7].names.empty() && ItemName(number[7], "english").empty());

    const ItemTable one = Make(item + "text = 'G\xC3\xBCrtel'");
    CHECK(textOf(one) == FIRST_ITEM_TEXT + 7);
    CHECK(ItemName(one[7], "english") == "G\xC3\xBCrtel" && ItemName(one[7], "Czech") == "G\xC3\xBCrtel");

    const ItemTable several = Make(item + "text = { german = 'Pistole', english = 'Pistol', french = 'Pistolet' }");
    CHECK(textOf(several) == FIRST_ITEM_TEXT + 7);
    CHECK(ItemName(several[7], "german") == "Pistole" && ItemName(several[7], "French") == "Pistolet");
    CHECK(ItemName(several[7], "EnglishUS") == "Pistol" && ItemName(several[7], "Czech") == "Pistol");
    CHECK(ItemName(Make(item + "text = { german = 'Pistole' }")[7], "Czech") == "Pistole");

    // Names are no part of what the machines of a network game compare.
    CHECK(ItemTableChecksum(number) == ItemTableChecksum(one) && ItemTableChecksum(number) == ItemTableChecksum(several));
    CHECK(ItemTableChecksum(number) != ItemTableChecksum(Make(item + "text = 1234\nweight = 2.0")));

    // Over another file's: a name for a number, a number for a name, and languages together.
    const auto over = [&item](const std::string &lower, const std::string &higher) {
        Problems problems;
        toml_file::S_Value values = Layer(item + lower, problems);
        toml_file::Merge(values, Layer("[items.7]\n" + higher, problems));
        ItemTable table = Empty();
        ApplyItemLayers(table, values, problems);
        CHECK(problems.empty());
        return table;
    };
    CHECK(ItemName(over("text = 5", "text = 'Knife'")[7], "english") == "Knife");
    CHECK(textOf(over("text = 'Knife'", "text = 5")) == 5 && over("text = 'Knife'", "text = 5")[7].names.empty());
    const ItemTable both = over("text = { english = 'Knife' }", "text = { german = 'Messer' }");
    CHECK(ItemName(both[7], "english") == "Knife" && ItemName(both[7], "german") == "Messer");
    // One of items.sav, and its others stay.
    const ItemTable changed = over("text = 5\nweight = 3.0", "text = 'Knife'");
    CHECK(textOf(changed) == FIRST_ITEM_TEXT + 7 && Define(changed, 7)->GetWeight() == 3.0f);

    for (const char *wrong : {"text = ''", "text = 1.5", "text = {}", "text = { german = 5 }", "text = { German = 'a' }",
                              "text = \"a\\nb\"", "text = ['a']", "text = { english = '' }"}) {
        Problems problems;
        const ItemTable table = Apply(Empty(), item + wrong, problems);
        CHECK(problems.size() == 1 && problems[0].find("items.7.text has to be a text's number, a name") != std::string::npos);
        CHECK(table[7].names.empty() && textOf(table) == 0);
    }
}

void TestHighTypes()
{
    const ItemTable slots = Make("[items.499]\nrecord = \"ammo\"\n");
    CHECK(slots.size() == static_cast<size_t>(ITEMS_TABLE_SLOTS) && slots[499].present);
    if (HD2_COMPAT_112) {
        // (The 1.12-compatible build has none.)
        Problems none;
        CHECK(Apply(slots, "[items.500]\nrecord = \"ammo\"\n", none).size() == slots.size() && none.size() == 1);
        return;
    }
    const ItemTable table = Make(R"(
[items.500]
record = "ammo"
rounds = 5
[items.32767]
record = "animated"
components = ["firearm"]
behaviour = "rifle"
ammo_item = 500
[items.32767.firearm]
damage = 90.5
)");
    if (!CHECK(table.size() == 32768))
        return;
    size_t present = 0;
    for (const S_ItemRecord &record : table)
        present += record.present;
    CHECK(present == 2);
    const std::unique_ptr<C_ItemDef> ammo = Define(table, 500), rifle = Define(table, 32767);
    if (!CHECK(ammo && rifle))
        return;
    CHECK(ammo->GetAmmoAmount() == 5.0f && ammo->GetRules().holsterSlot == 2);
    CHECK(rifle->GetAmmoItemId() == 500 && rifle->GetRules().recoil == 0.4f && !rifle->GetRules().automatic);
    CHECK(static_cast<C_FirearmComp *>(rifle->GetComponent())->GetDamage() == 90.5f);
    // The players of a game need them alike too; the table's length alone is no difference.
    Problems problems;
    CHECK(ItemTableChecksum(Apply(table, "[items.32767.firearm]\ndamage = 91\n", problems)) != ItemTableChecksum(table));
    CHECK(ItemTableChecksum(Apply(slots, "[items.600]\nweight = 1\n", problems)) == ItemTableChecksum(slots));
    CHECK(problems.empty());
}

// Each wrong value is said, with its place, and only it is left out.
void TestProblems()
{
    const std::string past = std::to_string(MAX_ITEM_TYPES), last = std::to_string(MAX_ITEM_TYPES - 1);
    const struct {
        std::string text, problem;
    } wrong[] = {
        {"[items.10]\nwieght = 1\n", "test.toml, line 2: items.10.wieght is not known"},
        {"[items.10]\nweight = \"heavy\"\n", "test.toml, line 2: items.10.weight has to be a number"},
        {"[items.10]\nweight = nan\n", "test.toml, line 2: items.10.weight has to be a number"},
        {"[items.10]\nweight = 1e300\n", "test.toml, line 2: items.10.weight has to be a number"},
        {"[items.10]\nsize = 1.5\n", "test.toml, line 2: items.10.size has to be a whole number"},
        {"[items.10]\nsize = 5000000000\n", "test.toml, line 2: items.10.size has to be a whole number"},
        {"[items.10]\nteam = \"british\"\n", "test.toml, line 2: items.10.team has to be one of: allied, axis, all, none"},
        {"[items.10]\nmodel = \"a_name_of_20_letters\"\n",
         "test.toml, line 2: items.10.model has to be a text of at most 19 plain characters"},
        {"[items." + past + "]\nweight = 1\n", "test.toml, line 1: items." + past + " is not an item type: 0 to " + last},
        {"[items.010]\nweight = 1\n", "test.toml, line 1: items.010 is not an item type: 0 to " + last},
        {"[items]\n10 = 5\n", "test.toml, line 2: items.10 is not a table"},
        {"[items.10]\nstance = \"lying\"\n", "test.toml, line 2: items.10.stance has to be one of: any, still, prone"},
        {"[items.10]\nholster_slot = 14\n", "test.toml, line 2: items.10.holster_slot has to be a whole number from -1 to 13"},
        {"[items.10.firearm]\nsupport = \"artillery\"\n", "test.toml, line 2: items.10.firearm.support is not known"},
        {"[items.10.mine]\ndamage = 5\n", "test.toml, line 2: items.10 has no component mine"},
        {"[items.10]\nrounds = 5\n", "test.toml, line 2: items.10.rounds is not a value of an item whose record is animated"},
        // (Our own file has a value for it too: the wrong one's place counts.)
        {"[items.20]\npresent = true\n", "test.toml, line 2: items.20 is a new item and has no \"record\""},
        {"[items.21]\ncomponents = [\"scope\"]\n", "test.toml, line 2: items.21 is a new item and has no \"record\""},
        {"[items.10]\ncomponents = [\"scope\", \"scope\"]\n",
         "test.toml, line 2: items.10.components has to be at most two different components, as [\"firearm\", \"scope\"]"},
        {"[behaviours.pistol]\nrecoil = 1\n", "test.toml, line 1: behaviours.pistol is not known"},
        {"[behaviours.smg]\ncompass = true\n", "test.toml, line 2: behaviours.smg.compass is not known here"},
        {"[components.mine]\ntrigger_radius = 0\n",
         "test.toml, line 2: components.mine.trigger_radius has to be a number from 0.01 to 50"},
        {"[components.scope]\nsight_tilt = 10\n",
         "test.toml, line 2: components.scope.sight_tilt has to be a number from 0 to 9"},
        {"[item.10]\nweight = 1\n", "test.toml, line 1: item is not known"},
        {"[items.10.enemy]\nfire_range = [5]\n",
         "test.toml, line 2: items.10.enemy.fire_range has to be two numbers from 0 to 10000, the second larger, as [1, 2]"},
        {"[items.10.enemy]\nfight_range = [5, 5]\n",
         "test.toml, line 2: items.10.enemy.fight_range has to be two numbers from 0 to 10000, the second larger, as [1, 2]"},
        {"[behaviours.smg.squad]\nburst = [5, 0.5]\n",
         "test.toml, line 2: behaviours.smg.squad.burst has to be two whole numbers from 0 to 60000, as [1, 2]"},
        {"[behaviours.smg.enemy]\nattack_range = 5\n", "test.toml, line 2: behaviours.smg.enemy.attack_range is not known here"},
        {"[carry_modes.smg]\nsquad = 5\n", "test.toml, line 2: carry_modes.smg.squad is not a table"},
        {"[carry_modes.shoulder]\nrecoil = 1\n", "test.toml, line 1: carry_modes.shoulder is not known"},
    };
    const ItemTable first = Make("[items.10]\nrecord = \"animated\"\ncomponents = [\"firearm\"]\nbehaviour = \"smg\"\n");
    for (const auto &test : wrong) {
        Problems problems;
        const ItemTable table = Apply(first, test.text + "[items.11]\nrecord = \"ammo\"\n", problems);
        if (problems.size() != 1 || problems[0] != test.problem) {
            ++g_failed;
            std::printf("%s-> %s\n", test.text.c_str(), problems.empty() ? "no problem" : problems[0].c_str());
        }
        CHECK(table[10].stream == first[10].stream && table[11].present);
    }
    // Our own file has values for items that a mod's items.sav may be without: nothing to say about those.
    Problems problems;
    Apply(Empty(), "[items.20]\nweight = 1\n", problems);
    CHECK(problems.empty());
}

// --- the models ------------------------------------------------------------------------------------

// The mesh that item `id` of `text` gets; empty: none.
std::string MeshOf(int id, const std::string &text)
{
    const std::unique_ptr<C_ItemDef> def = Define(Make(text), id);
    g_openMesh.clear();
    return CHECK(def != nullptr) && def->GetModel() ? g_openMesh : "";
}

void TestModels()
{
    g_driverMethods[0x54 / 4] = reinterpret_cast<void *>(&FakeCreateFrame);
    g_modelMethods[0x00 / 4] = reinterpret_cast<void *>(&FakeRelease);
    g_modelMethods[0x48 / 4] = reinterpret_cast<void *>(&FakeFindChildFrame);
    const auto item = [](int id, const char *behaviour, const char *model) {
        return "[items." + std::to_string(id) + "]\nrecord = \"static\"\nbehaviour = \"" + behaviour + "\"\nmodel = \"" + model + "\"\n";
    };
    // The original's files, as far as they matter: the knit cap's has another name than item 230 says, the mesh in the
    // civilian hat's another one than its file, and a uniform's has the parts of a soldier.
    g_modelFiles = {{"b_en_kulich1", "b_en_kulich1"}, {"d_ci_cap", "B_ge_lodAF"}, {"cap", "cap"}, {"EN01", "body"}, {"d_foto", "d_foto"}};
    CHECK(MeshOf(300, item(300, "headgear", "cap")) == "cap");
    CHECK(MeshOf(230, item(230, "headgear", "b_en_kulich")) == "b_en_kulich1");
    CHECK(MeshOf(224, item(224, "headgear", "d_ci_cap")) == "B_ge_lodAF");
    // Nothing else gets a mesh of another name, and no model stays none.
    CHECK(MeshOf(300, item(300, "uniform", "EN01")).empty());
    CHECK(MeshOf(300, item(300, "headgear", "missing")).empty());
    CHECK(MeshOf(300, item(300, "headgear", "")).empty());
    // A mod's own: its file for the knit cap, or another item under the number.
    CHECK(MeshOf(230, item(230, "compass_camera", "d_foto")) == "d_foto");
    g_modelFiles["b_en_kulich"] = "b_en_kulich";
    CHECK(MeshOf(230, item(230, "headgear", "b_en_kulich")) == "b_en_kulich");
    // And a file of a mod's for any item.
    CHECK(MeshOf(300, item(300, "headgear", "missing") + "fallback_model = \"cap\"\n") == "cap");
    // Ammunition whose file is missing gets the original's box, after its own fallback_model; one whose file has a mesh of
    // another name gets that mesh.
    const auto ammo = [](const char *model) { return "[items.190]\nrecord = \"ammo\"\nmodel = \"" + std::string(model) + "\"\n"; };
    CHECK(MeshOf(190, ammo("w_ammo_sten")).empty());
    g_modelFiles["w_ammo"] = "w_ammo";
    CHECK(MeshOf(190, ammo("w_ammo_sten")) == "w_ammo");
    CHECK(MeshOf(190, ammo("w_ammo_sten") + "fallback_model = \"cap\"\n") == "cap");
    CHECK(MeshOf(190, ammo("d_ci_cap")) == "B_ge_lodAF");
    CHECK(MeshOf(300, item(300, "headgear", "missing")).empty());
    g_modelFiles["w_ammo_sten"] = "w_ammo_sten";
    CHECK(MeshOf(190, ammo("w_ammo_sten")) == "w_ammo_sten");
}

// The empty cases: at the ammunition or at the weapon; the original's ammunition has them built in.
void TestCaseModels()
{
    const ItemTable table = Make("[items.300]\nrecord = \"ammo\"\n[items.301]\nrecord = \"animated\"\ncase_model = \"mine\"\n"
                                 "[items.187]\nrecord = \"ammo\"\n[items.209]\nrecord = \"ammo\"\n[items.171]\nrecord = \"ammo\"\n"
                                 "[items.203]\nrecord = \"ammo\"\ncase_model = \"\"\n");
    CHECK(table[300].rules.caseModel.empty() && table[301].rules.caseModel == "mine");
    CHECK(table[187].rules.caseModel == "case_9x19" && table[209].rules.caseModel == "case_20x138");
    CHECK(table[171].rules.caseModel.empty() && table[203].rules.caseModel.empty());     // (a revolver's; taken away)
}

// The item's definition with the values of another state of the table, as when the tables are read again.
bool Reload(C_ItemDef &def, const ItemTable &table, int id)
{
    const std::unique_ptr<C_ItemDef> fresh = Define(table, id);
    return def.Reload(*fresh, table[static_cast<size_t>(id)].stream.data());
}

void TestReload()
{
    const std::string gun = "[items.10]\nrecord = \"animated\"\ncomponents = [\"firearm\", \"scope\"]\nbehaviour = \"smg\"\n"
                            "weight = 2.5\nmodel = \"cap\"\nimage = \"one\"\nfpv_model = \"hands\"\n[items.10.firearm]\ndamage = 30.0\n";
    const ItemTable first = Make(gun);
    const std::unique_ptr<C_ItemDef> def = Define(first, 10);
    C_ItemComponent *const firearm = def->GetComponent(), *const scope = def->GetSecondaryComponent();
    Problems problems;
    // The values are new and the objects the same: the soldiers' weapons have them.
    CHECK(Reload(*def, Apply(first, "[items.10]\nweight = 3.5\nbehaviour = \"rifle\"\nreload_animation = \"reload_3\"\nmodel = \"cap2\"\n"
                                    "[items.10.firearm]\ndamage = 31.0\n", problems), 10));
    CHECK(def->GetWeight() == 3.5f && def->GetBehaviour() == ITEM_BEHAVIOUR_RIFLE && def->GetRules().reloadAnimation == 2);
    CHECK(def->GetComponent() == firearm && def->GetSecondaryComponent() == scope && static_cast<C_FirearmComp *>(firearm)->GetDamage() == 31.0f);
    CHECK(def->GetAmmoItemId() == Define(first, 10)->GetAmmoItemId());
    CHECK(std::string(def->GetModelName()) == "cap2" && std::string(def->GetFpvModelName()) == "hands");
    // A model that is loaded stays with its name; the other values are taken all the same.
    CHECK(Reload(*def, first, 10) && def->GetModel() != nullptr);
    CHECK(!Reload(*def, Apply(first, "[items.10]\nmodel = \"cap2\"\nfpv_model = \"new\"\nweight = 4.5\n", problems), 10));
    CHECK(def->GetWeight() == 4.5f && std::string(def->GetModelName()) == "cap" && std::string(def->GetFpvModelName()) == "new");
    // Another kind of item changes nothing.
    CHECK(!Reload(*def, Apply(first, "[items.10]\ncomponents = [\"firearm\"]\nweight = 5.5\n", problems), 10));
    CHECK(!Reload(*def, Make("[items.10]\nrecord = \"static\"\nweight = 5.5\n"), 10));
    CHECK(def->GetWeight() == 4.5f && def->GetComponent() == firearm && def->GetSecondaryComponent() == scope && problems.empty());
}

// --- data/tables: the original's code ---------------------------------------------------------------

// C_HumanEquipment::GetHolsterSlot as the original has it (14: none).
int OriginalHolsterSlot(int typeId, int behaviour, bool ammo, int pouch)
{
    switch (behaviour) {
    case 0: return 1;
    case 2: return 0;
    case 9: return typeId == 0x3D ? 7 : typeId == 0x3F ? 8 : 6;
    case 10: case 11: case 21: return typeId == 0x42 || typeId == 0xFB ? 10 : typeId == 0x43 ? 11 : 9;
    case 13: return typeId == 0x35 ? 12 : typeId == 0x36 ? 13 : 14;
    case 14: return 4;
    default: break;
    }
    if (ammo)
        return pouch == 0 ? 2 : pouch == 1 ? 3 : 14;
    return typeId < 0xEF || typeId == 0xFB || typeId == 0xFD ? 5 : 14;
}

void TestOriginalRules()
{
    // The items with a slot of their own, and the behaviours that the original gives it with.
    const std::map<int, std::vector<int>> own = {{0x3D, {9}}, {0x3F, {9}}, {0x42, {10, 11, 21}}, {0x43, {10, 11, 21}},
                                                 {0xFB, {10, 11, 21}}, {0x35, {13}}, {0x36, {13}}, {0xFD, {3, 20, 22}}};
    for (int behaviour = 0; behaviour <= 22; ++behaviour) {
        std::string text;
        for (int id = 0; id < ITEMS_TABLE_SLOTS; ++id)
            text += "[items." + std::to_string(id) + "]\nrecord = \"" + (id % 2 ? "static" : "animated") +
                    "\"\nbehaviour = " + std::to_string(behaviour) + "\n";
        const ItemTable table = Make(text);
        for (int id = 0; id < ITEMS_TABLE_SLOTS; ++id) {
            const auto known = own.find(id);
            if (known != own.end()) {
                bool given = false;
                for (const int with : known->second)
                    given = given || with == behaviour;
                if (!given)
                    continue;
            }
            const S_ItemRules &rules = table[static_cast<size_t>(id)].rules;
            const int slot = OriginalHolsterSlot(id, behaviour, false, 0);
            if (!CHECK(rules.holsterSlot == (slot == 14 ? ITEM_HOLSTER_NONE : slot)))
                std::printf("  item %d, behaviour %d: slot %d\n", id, behaviour, rules.holsterSlot);
            // The controls and the recoil.
            CHECK(rules.automatic == (behaviour != 2 && behaviour != 4 && behaviour != 6));
            CHECK(rules.stance == (behaviour == 5 ? ITEM_STANCE_PRONE : behaviour == 6 ? ITEM_STANCE_STILL : ITEM_STANCE_ANY));
            const float recoil = behaviour == 2 ? 0.8f : behaviour == 3 ? 0.3f : behaviour == 4 || behaviour == 5 ? 0.4f
                                 : behaviour == 12 ? 0.5f : 1.0f;
            CHECK(rules.recoil == recoil && rules.recoilThroughReticle == (behaviour == 4 ? 1.0f : -1.0f));
            CHECK(rules.reach == 1.2f && rules.backstabReach == 0.5f && rules.takedown == (id != 0x41));
            CHECK(rules.reloadAnimation == -1);                 // (By the magazine: anim_table.h.)
            CHECK(rules.compass == (id == 9) && rules.camera == (id == 0xE5) && rules.equipInHands == (id != 0x105));
        }
    }
    for (int pouch = 0; pouch < 4; ++pouch) {
        const ItemTable table = Make("[items.300]\nrecord = \"ammo\"\npouch = " + std::to_string(pouch) + "\n");
        const int slot = OriginalHolsterSlot(300, ITEM_BEHAVIOUR_AMMO, true, pouch);
        CHECK(table[300].rules.holsterSlot == (slot == 14 ? ITEM_HOLSTER_NONE : slot));
    }
    std::string text;
    const char *const kinds[] = {"mine", "headgear", "uniform", "backpack", "firearm"};
    for (int id = 0; id < ITEMS_TABLE_SLOTS; ++id) {
        const char *kind = id == 0x79 ? "uniform" : id == 243 || id == 244 ? "backpack" : id == 0x105 ? "firearm"
                           : id == 0x46 || id == 0x47 ? "mine" : kinds[id % 5];
        text += "[items." + std::to_string(id) + "]\nrecord = \"static\"\ncomponents = [\"" + kind + "\"]\n";
    }
    const ItemTable table = Make(text);
    for (int id = 0; id < ITEMS_TABLE_SLOTS; ++id) {
        const S_ItemRules &rules = table[static_cast<size_t>(id)].rules;
        CHECK(rules.mineSinkDepth == (id == 0x46 ? 0.07f : id == 0x47 ? 0.08f : 0.0f));
        CHECK(rules.mineTriggerRadius == (id == 0x47 ? 0.4f : 0.15f));
        CHECK(rules.mineStepRadius == 0.5f);
        CHECK(rules.mineTrigger == (id == 0x46 ? ITEM_TRIGGER_HUMANS : id == 0x47 ? ITEM_TRIGGER_VEHICLES : ITEM_TRIGGER_ANY));
        CHECK(rules.helmetPassChance == 0.3f && rules.helmetPassDamage == 5.0f && rules.helmetStopDamage == 0.2f);
        CHECK(rules.fallbackModel == (id == 230 ? "b_en_kulich1" : ""));
        CHECK(rules.bareHeaded == (id == 0x79) && rules.flare == (id == 261) && rules.reticle.empty());
        CHECK(rules.support == (id == 243 ? ITEM_SUPPORT_AIR_ATTACK : id == 244 ? ITEM_SUPPORT_ARTILLERY : ITEM_SUPPORT_NONE));
    }
}

// The enemies' and the squad's tables of bursts as the original has them: the burst far / near, the squared distances of
// near and far, the pause near / far, their squared distances.
struct S_OriginalBursts {
    int burstFar, burstNear, burstNear2, burstFar2;
    int pauseNear, pauseFar, pauseNear2, pauseFar2;
};

// SetBurstTimes as the original has it.
S_BurstTimes OriginalTimes(const S_OriginalBursts &t, float distance2)
{
    S_BurstTimes times = {-1, -1, -1, -1};
    if (t.burstFar == 0)                                // (no table)
        return times;
    if (distance2 <= static_cast<float>(t.burstNear2)) {
        times.burst = t.burstNear;
    } else if (static_cast<float>(t.burstFar2) <= distance2) {
        times.burst = t.burstFar;
    } else {
        const float x = (distance2 - static_cast<float>(t.burstNear2)) / static_cast<float>(t.burstFar2 - t.burstNear2);
        times.burst = static_cast<int>((1.0f - x) * static_cast<float>(t.burstNear - t.burstFar) + static_cast<float>(t.burstFar));
    }
    times.burstSpread = static_cast<int>(static_cast<float>(times.burst) * 0.1f);
    if (distance2 <= static_cast<float>(t.pauseNear2)) {
        times.pause = t.pauseNear;
    } else if (static_cast<float>(t.pauseFar2) <= distance2) {
        times.pause = t.pauseFar;
    } else {
        const float x = (distance2 - static_cast<float>(t.pauseNear2)) / static_cast<float>(t.pauseFar2 - t.pauseNear2);
        times.pause = static_cast<int>(x * static_cast<float>(t.pauseFar - t.pauseNear) + static_cast<float>(t.pauseNear));
    }
    times.pauseSpread = static_cast<int>(static_cast<float>(times.pause) * 0.1f);
    return times;
}

bool IsSameTimes(const S_BurstTimes &first, const S_BurstTimes &second)
{
    return first.burst == second.burst && first.burstSpread == second.burstSpread && first.pause == second.pause &&
           first.pauseSpread == second.pauseSpread;
}

// How the computer's soldiers fight: by the behaviour, the squad's bursts by how the weapon is carried.
void TestSoldiers()
{
    const S_OriginalBursts none = {}, smg = {95, 380, 25, 2500, 580, 1480, 25, 2500},
                           sidearm = {50, 110, 25, 625, 480, 1000, 25, 400}, rifle = {93, 280, 25, 2500, 480, 1780, 100, 10000},
                           heavy = {380, 480, 100, 10000, 1400, 2520, 100, 10000};
    const S_OriginalBursts squad[7] = {none, {95, 380, 25, 2500, 480, 1000, 1, 2500}, {50, 380, 25, 625, 480, 1000, 1, 900},
                                       {93, 380, 25, 4900, 480, 2000, 100, 10000}, {380, 580, 100, 10000, 1200, 2000, 1, 10000},
                                       none, none};
    std::string text;
    for (int id = 0; id < 23 * 7; ++id)
        text += "[items." + std::to_string(id) + "]\nrecord = \"" + (id % 2 ? "static" : "animated") + "\"\nbehaviour = " +
                std::to_string(id / 7) + "\ncarry_mode = " + std::to_string(id % 7) + "\n";
    const ItemTable table = Make(text);
    for (int id = 0; id < 23 * 7; ++id) {
        const S_ItemRules &rules = table[static_cast<size_t>(id)].rules;
        const int behaviour = id / 7;
        // C_EnemyController::GetWeaponRange, GetMinDistance, GetMaxDistance, CanFireMoving, CanFireLying.
        float nearest = 0.0f, farthest = 2.0f, least = 0.0f, most = 0.0f;
        switch (behaviour) {
        case 2: nearest = 5.0f; farthest = 20.0f; most = 30.0f; break;
        case 3: nearest = 6.0f; farthest = 30.0f; most = 70.0f; break;
        case 4: nearest = 10.0f; farthest = 60.0f; most = 250.0f; break;
        case 5: nearest = 15.0f; farthest = 70.0f; most = 300.0f; break;
        case 6: nearest = 8.0f; farthest = 35.0f; least = 4.0f; most = 50.0f; break;
        case 7: nearest = 5.0f; farthest = 15.0f; least = 3.0f; most = 25.0f; break;
        case 9: nearest = 12.0f; farthest = 45.0f; least = 12.0f; most = 45.0f; break;
        case 12: nearest = 10.0f; farthest = 70.0f; least = 5.0f; most = 300.0f; break;
        case 0: most = 2.0f; break;
        default: break;
        }
        CHECK(rules.enemyFightRange[0] == nearest && rules.enemyFightRange[1] == farthest);
        CHECK(rules.enemyFireRange[0] == least);
        // (Behaviours nobody fires with have none: a farthest of 0 is never reached.)
        CHECK(rules.enemyFireRange[1] == most);
        CHECK(rules.enemyFiresWalking == (behaviour == 0 || behaviour == 2 || behaviour == 3 || behaviour == 7 || behaviour == 9));
        const bool standsOnly = behaviour == 0 || behaviour == 6 || behaviour == 7 || behaviour == 9;
        CHECK(rules.enemyLiesDown == (!standsOnly && behaviour != 2));
        // C_SquadController::PickCombatTarget, GetBurstDefaults, HasClearLine, CanFireAt.
        const float range2 = behaviour < 2 ? 1.44f : behaviour == 2 ? 225.0f : behaviour == 3 ? 1600.0f
                             : behaviour == 4 || behaviour == 12 ? 22500.0f : behaviour == 5 ? 4900.0f : behaviour == 6 ? 2500.0f
                             : behaviour == 9 ? 400.0f : 625.0f;
        // (volatile: rounded to a float as the original's number is, not kept with the precision of the x87.)
        const volatile float squared = rules.squadAttackRange * rules.squadAttackRange;
        CHECK(squared == range2);
        int stopMin = 1500, stopSpread = 1000, walkMin = 1500, walkSpread = 1000;
        if (behaviour == 3 || behaviour == 12) {
            stopMin = stopSpread = walkMin = 1000;
            walkSpread = 1500;
        } else if (behaviour == 4) {
            stopMin = 2500;
            stopSpread = walkSpread = 500;
        } else if (behaviour == 5) {
            stopMin = 4500;
            stopSpread = walkMin = walkSpread = 2000;
        }
        CHECK(rules.squadStopTime[0] == stopMin && rules.squadStopTime[1] == stopMin + stopSpread);
        CHECK(rules.squadWalkTime[0] == walkMin && rules.squadWalkTime[1] == walkMin + walkSpread);
        CHECK(rules.squadCrouches == !standsOnly && rules.squadLiesDown == (!standsOnly && behaviour != 2));
        // Both SetBurstTimes, over all distances up to 120 m.
        const S_OriginalBursts &own = behaviour == 2 ? sidearm : behaviour == 3 ? smg : behaviour == 4 ? rifle
                                      : behaviour == 5 || behaviour == 12 ? heavy : none;
        bool same = true;
        for (float distance = 0.0f; distance < 120.0f; distance += 0.03125f) {
            const float distance2 = distance * distance;
            same = same && IsSameTimes(BurstTimesAt(distance2, rules.enemyBurst, rules.enemyBurstRange, rules.enemyPause, rules.enemyPauseRange),
                                       OriginalTimes(own, distance2)) &&
                   IsSameTimes(BurstTimesAt(distance2, rules.squadBurst, rules.squadBurstRange, rules.squadPause, rules.squadPauseRange),
                               OriginalTimes(squad[id % 7], distance2));
        }
        if (!CHECK(same))
            std::printf("  behaviour %d, carry mode %d\n", behaviour, id % 7);
    }
    // An item of its own, and what goes before what.
    Problems problems;
    const std::string rifles = "[items.4]\nrecord = \"animated\"\nbehaviour = \"rifle\"\ncarry_mode = \"rifle\"\n"
                               "[items.5]\nrecord = \"animated\"\nbehaviour = \"rifle\"\ncarry_mode = \"rifle\"\n";
    const ItemTable first = Make(rifles);
    const ItemTable changed = Apply(first, "[behaviours.rifle.squad]\nattack_range = 100\nburst = [1, 2]\n"
                                           "[items.4.squad]\nattack_range = 90\n[items.4.enemy]\nfire_range = [1, 2.5]\n", problems);
    CHECK(problems.empty() && changed[4].rules.squadAttackRange == 90.0f && changed[5].rules.squadAttackRange == 100.0f);
    CHECK(changed[4].rules.squadBurst[0] == 380 && changed[4].rules.enemyFireRange[1] == 2.5f && changed[5].rules.enemyFireRange[1] == 250.0f);
    CHECK(ItemTableChecksum(changed) != ItemTableChecksum(first));
    CHECK(ItemTableChecksum(Apply(first, "[items.4.squad]\nwalk_time = [1500, 2001]\n", problems)) != ItemTableChecksum(first));
    CHECK(ItemTableChecksum(Apply(first, "[items.4.squad]\nwalk_time = [1500, 2000]\n", problems)) == ItemTableChecksum(first));
}

// The front sights: how far each weapon's is, and no other item's.
void TestSights()
{
    const std::map<int, float> distances = {
        {4, 0.797f}, {6, 0.699f}, {7, 0.642f}, {8, 0.714f}, {10, 0.782f}, {11, 0.627f}, {12, 0.784f}, {14, 0.702f},
        {18, 0.602f}, {19, 0.918f}, {20, 0.488f}, {21, 0.517f}, {22, 0.517f}, {23, 0.704f}, {24, 0.493f}, {25, 0.544f},
        {26, 0.712f}, {28, 0.970f}, {29, 0.917f}, {31, 0.710f}, {262, 0.668f}, {263, 0.707f}};
    std::string scopes, none;
    for (int id = 0; id < ITEMS_TABLE_SLOTS; ++id) {
        const std::string item = "[items." + std::to_string(id) + "]\nrecord = \"animated\"\ncomponents = [\"firearm\"";
        scopes += item + ", \"scope\"]\n";
        none += item + "]\n";
    }
    const ItemTable table = Make(scopes), without = Make(none);
    for (int id = 0; id < ITEMS_TABLE_SLOTS; ++id) {
        const S_ItemRules &rules = table[static_cast<size_t>(id)].rules;
        const auto known = distances.find(id);
        CHECK(rules.frontSight == (known == distances.end() ? 0.0f : known->second));
        CHECK(rules.sightTilt == (id == 22 ? 2.0f : 3.0f));
        CHECK(without[static_cast<size_t>(id)].rules.frontSight == 0.0f);
    }
    // A mod's weapon, and one of ours that another file takes the tilt from. Neither counts when a player joins.
    Problems problems;
    const ItemTable changed = Apply(table, "[items.300.scope]\nfront_sight = 0.65\nsight_tilt = 2.5\n[items.4.scope]\nfront_sight = 0\n",
                                    problems);
    CHECK(problems.empty() && changed[300].rules.frontSight == 0.65f && changed[300].rules.sightTilt == 2.5f);
    CHECK(changed[4].rules.frontSight == 0.0f && changed[6].rules.frontSight == 0.699f);
    CHECK(ItemTableChecksum(changed) == ItemTableChecksum(table));
}

// The weapons with a choice of fire modes, what a file can say of them, and that the machines of a game do not compare them.
void TestFireModes()
{
    std::string text;
    for (int id = 0; id < ITEMS_TABLE_SLOTS; ++id)
        text += "[items." + std::to_string(id) + "]\nrecord = \"animated\"\ncomponents = [\"firearm\"]\nbehaviour = \"smg\"\n";
    const ItemTable table = Make(text);
    int single = 0, slow = 0;
    for (const S_ItemRecord &record : table) {
        const S_ItemRules &rules = record.rules;
        if (rules.fireModes[0] == FIRE_MODE_NONE) {
            CHECK(rules.slowDelay == 0.0f && rules.singleDelay == 0.0f);
            continue;
        }
        // (It starts as the original fires it.)
        CHECK(rules.fireModes[0] == FIRE_MODE_AUTOMATIC && rules.fireModes[2] == FIRE_MODE_NONE);
        single += rules.fireModes[1] == FIRE_MODE_SINGLE && rules.singleDelay == 200.0f;
        slow += rules.fireModes[1] == FIRE_MODE_SLOW && rules.slowDelay == 171.0f;
    }
    CHECK(single == 7 && slow == 1 && table[28].rules.fireModes[1] == FIRE_MODE_SLOW);

    Problems problems;
    ItemTable changed = Apply(table, "[items.300]\nfire_modes = [\"single\", \"slow\", \"automatic\"]\nslow_delay = 150\n[items.20]\nfire_modes = []\n",
                              problems);
    const int all[] = {FIRE_MODE_SINGLE, FIRE_MODE_SLOW, FIRE_MODE_AUTOMATIC};
    CHECK(problems.empty() && std::memcmp(changed[300].rules.fireModes, all, sizeof all) == 0 && changed[300].rules.slowDelay == 150.0f);
    CHECK(changed[20].rules.fireModes[0] == FIRE_MODE_NONE && changed[21].rules.fireModes[1] == FIRE_MODE_SINGLE);
    CHECK(ItemTableChecksum(changed) == ItemTableChecksum(table));
    for (const char *wrong : {"\"single\"", "[\"burst\"]", "[1]", "[\"single\", \"single\"]",
                              "[\"automatic\", \"slow\", \"single\", \"automatic\"]"}) {
        problems.clear();
        changed = Apply(table, std::string("[items.20]\nfire_modes = ") + wrong + "\n", problems);
        CHECK(problems.size() == 1 && changed[20].rules.fireModes[1] == FIRE_MODE_SINGLE);
    }
}

// --- the holsters ---------------------------------------------------------------------------------

// HolsterJoint as the original has it.
std::string OriginalJoint(int slot, const std::string &frame, const std::string &model, bool british)
{
    if (slot == 4)
        return "d";
    if (model == "EN06")
        return frame == "1" ? "o" : frame == "83" || frame == "51" ? "d" : "c";
    if (model == "US03")
        return frame == "81" || frame == "82" || frame == "83" ? "d" : "c";
    return frame == "83" || (frame == "42" && british) ? "d" : "c";
}

toml_file::S_Value Holsters(const std::string &text, Problems &problems)
{
    toml_file::S_Value values, over;
    std::string error;
    CHECK(toml_file::Parse(data_tables::BuiltIn("holsters"), "holsters.toml", values, error));
    CHECK(toml_file::Parse(text, "test.toml", over, error));
    equipment::CheckHolsterLayer(values, problems);
    equipment::CheckHolsterLayer(over, problems);
    toml_file::Merge(values, std::move(over));
    return values;
}

void TestHolsters()
{
    // The original's table of frames, in its order.
    const std::pair<int, const char *> frames[] = {
        {0, "1"}, {1, "2"}, {2, "41"}, {2, "42"}, {2, "43"}, {3, "51"}, {3, "52"}, {4, "6"}, {5, "7"}, {6, "81"}, {6, "82"},
        {6, "83"}, {7, "91"}, {7, "92"}, {7, "93"}, {8, "31"}, {8, "32"}, {8, "33"}, {9, "aa"}, {10, "bb"}, {11, "cc"},
        {12, "dd"}, {13, "ee1"}, {13, "ee2"}};
    Problems problems;
    std::map<std::string, equipment::S_HolsterModel> models;
    for (equipment::S_HolsterModel &model : equipment::ReadHolsterModels(Holsters("", problems), problems))
        models[model.model] = model;
    CHECK(problems.empty() && models.size() == 80);
    for (const auto &[name, model] : models) {
        if (!CHECK(model.frames.size() == sizeof frames / sizeof frames[0]))
            continue;
        for (size_t i = 0; i < model.frames.size(); ++i) {
            CHECK(model.frames[i].slot == frames[i].first && model.frames[i].name == frames[i].second);
            CHECK(model.frames[i].joint == OriginalJoint(frames[i].first, frames[i].second, name, model.nation == "british"));
        }
    }
    CHECK(models["EN06"].set == "en_vyb03" && models["US03"].set == "us_vyb2" && models["EN03"].set.empty());
    CHECK(models["NPC_EN08"].nation == "british" && models["GE21B"].set.empty() && models["JA02"].set == "ja_vyb");

    // A model more, one changed (in any case), a frame more; what is wrong is said.
    models.clear();
    const std::string over = "[frames]\nxx = { slot = 5, joint = \"d\" }\nyy = { slot = 14, joint = \"d\" }\n"
                             "[models]\nfr01 = { nation = \"french\", set = \"fr_vyb\", joints = { 7 = \"o\" } }\n"
                             "en01 = { set = \"\" }\n";
    for (equipment::S_HolsterModel &model : equipment::ReadHolsterModels(Holsters(over, problems), problems))
        models[model.model] = model;
    CHECK(models.size() == 81 && models["EN01"].set.empty() && models["EN01"].nation == "british");
    CHECK(models["FR01"].set == "fr_vyb" && models["FR01"].frames.size() == 25 && models["FR01"].frames[8].joint == "o");
    CHECK(models["FR01"].frames[9].name == "xx" && models["FR01"].frames[9].joint == "d");
    CHECK(problems.size() == 3 &&
          problems[0] == "test.toml, line 3: frames.yy.slot has to be a slot from 0 to 13, or -1 for none" &&
          problems[2] == "test.toml, line 5: models.FR01.nation is not one of [nations]: french");
}

// --- real tables -----------------------------------------------------------------------------------

std::vector<uint8_t> ReadFile(const char *path)
{
    std::vector<uint8_t> data;
    if (FILE *file = std::fopen(path, "rb")) {
        uint8_t buffer[4096];
        for (size_t size; (size = std::fread(buffer, 1, sizeof buffer, file)) != 0;)
            data.insert(data.end(), buffer, buffer + size);
        std::fclose(file);
    }
    return data;
}

ItemTable ReadTable(const char *path)
{
    std::vector<uint8_t> data = ReadFile(path);
    data.resize(ITEMS_TABLE_SIZE);
    return ReadItemTable(data.data(), data.size());
}

// The definition as its class writes it: all that is loaded.
std::vector<uint8_t> Written(const ItemTable &table, int id)
{
    std::vector<uint8_t> stream(ITEM_RECORD_STREAM);
    int size = ITEM_RECORD_STREAM;
    if (const std::unique_ptr<C_ItemDef> def = Define(table, id))
        def->Save(&size, stream.data());
    return stream;
}

// (0xCD: what the original's tool left behind a short text's end.)
bool IsSame(const std::vector<uint8_t> &real, const std::vector<uint8_t> &made)
{
    for (size_t i = 0; i < real.size(); ++i) {
        if (real[i] != made[i] && !(real[i] == 0xCD && made[i] == 0))
            return false;
    }
    return true;
}

int CompareFiles(int argc, char **argv)
{
    Problems problems;
    const ItemTable real = ReadTable(argv[1]);
    const ItemTable ours = Apply(real, "", problems);
    int items = 0, different = 0;
    for (int id = 0; id < ITEMS_TABLE_SLOTS; ++id) {
        const std::unique_ptr<C_ItemDef> def = Define(ours, id);
        if (!def)
            continue;
        ++items;
        const int slot = OriginalHolsterSlot(id, def->GetBehaviour(), def->GetRecordType() == ITEM_AMMO, def->GetUnknown0C());
        if (def->GetRules().holsterSlot != (slot == 14 ? ITEM_HOLSTER_NONE : slot)) {
            ++different;
            std::printf("item %d, behaviour %d: worn in slot %d, the original's is %d\n", id, def->GetBehaviour(),
                        def->GetRules().holsterSlot, slot);
        }
    }
    if (argc > 2) {
        const std::vector<uint8_t> bytes = ReadFile(argv[2]);
        ItemTable made = argc > 3 ? ReadTable(argv[3]) : Empty();
        ApplyItemLayers(made, Layer(std::string(bytes.begin(), bytes.end()), problems, argv[2]), problems);
        if (made.size() != real.size()) {
            ++different;
            std::printf("it has items that items.sav has no slot for\n");
        }
        for (int id = 0; id < ITEMS_TABLE_SLOTS; ++id) {
            const S_ItemRecord &a = real[static_cast<size_t>(id)], &b = made[static_cast<size_t>(id)];
            if (a.present != b.present || (a.present && (a.type != b.type || !IsSame(Written(real, id), Written(made, id))))) {
                ++different;
                std::printf("item %d is not the same\n", id);
            }
        }
        // (The port's values are those of the built-in file for both.)
        if (ItemTableChecksum(Apply(made, "", problems)) != ItemTableChecksum(ours)) {
            ++different;
            std::printf("the checksums are not the same\n");
        }
    }
    for (const std::string &problem : problems)
        std::printf("%s\n", problem.c_str());
    std::printf("%s: %d items, %d different, %d problems\n", argv[1], items, different, static_cast<int>(problems.size()));
    return different != 0 || !problems.empty();
}

}  // namespace

int main(int argc, char **argv)
{
    if (argc > 1)
        return CompareFiles(argc, argv);
    TestEveryValue();
    TestNames();
    TestChanges();
    TestOwnNames();
    TestHighTypes();
    TestProblems();
    TestModels();
    TestCaseModels();
    TestReload();
    TestOriginalRules();
    TestSoldiers();
    TestSights();
    TestFireModes();
    TestHolsters();
    std::printf(g_failed ? "%d failed\n" : "all right\n", g_failed);
    return g_failed != 0;
}
