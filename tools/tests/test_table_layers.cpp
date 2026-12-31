// The layers of the port's tables (src/game/data_tables.h), the mods' texts (src/game/text_table.h) and their descriptions
// (src/game/mods.h), with made-up mods in the place of the archives.
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "common/archive_files.h"
#include "common/ci_path.h"
#include "common/os_files.h"
#include "common/toml_file.h"
#include "game/data_tables.h"
#include "game/entry_names.h"
#include "game/game_texts.h"
#include "game/mods.h"
#include "game/table_check.h"
#include "game/text_table.h"
#include "game/version_text.h"
#include "ls3d/igraph.h"
#include "ls3d/rw_data.h"

namespace {

using Problems = std::vector<std::string>;
using toml_file::S_Value;

int g_failed;
std::map<std::string, std::vector<S_FileCopy>> g_files;     // by name, the one searched first first
std::vector<S_ModFile> g_mods;                         // those in the Mods folder
std::string g_log;

#define CHECK(condition) Check((condition), #condition, __LINE__)
bool Check(bool right, const char *what, int line)
{
    if (!right) {
        ++g_failed;
        std::printf("line %d: %s\n", line, what);
    }
    return right;
}

S_FileCopy Mod(const char *archive, const std::string &content) { return {FILE_IN_MOD, archive, content}; }
S_FileCopy Loose(const std::string &content) { return {FILE_ON_DISK, "", content}; }

S_Value Parsed(const std::string &text)
{
    S_Value value;
    std::string error;
    if (!CHECK(toml_file::Parse(text, "test", value, error)))
        std::printf("  %s\n", error.c_str());
    return value;
}

// Takes out what is called "wrong".
void CheckLayer(S_Value &layer, Problems &problems)
{
    table_check::Keep(layer, [&problems](const std::string &key, S_Value &value) {
        if (key == "wrong")
            table_check::Say(problems, value, key, "is not known");
        return key != "wrong";
    });
}

// The table with these files of the mods and the game's folder.
S_Value Read(const char *name, const std::vector<S_FileCopy> &files, Problems &problems, const data_tables::S_NewEntries &newEntries = {})
{
    g_files = {{std::string("Tables\\OpenHD2\\") + name + ".toml", files}};
    problems.clear();
    entry_names::Forget();
    return data_tables::Read(name, CheckLayer, problems, newEntries);
}

// "a.b.c" of a table: a number; -1 when there is none.
double At(const S_Value &table, const std::string &path)
{
    const S_Value *value = &table;
    for (size_t at = 0; value && at <= path.size();) {
        const size_t dot = std::min(path.find('.', at), path.size());
        value = value->Find(path.substr(at, dot - at));
        at = dot + 1;
    }
    return value ? value->number : -1.0;
}

bool Has(const std::string &text, const char *part) { return text.find(part) != std::string::npos; }

// One of the problems has both.
bool Said(const Problems &problems, const char *part, const char *other)
{
    return std::any_of(problems.begin(), problems.end(),
                       [&](const std::string &problem) { return Has(problem, part) && Has(problem, other); });
}

void TestValues()
{
    CHECK(toml_file::Same(Parsed("a = 1\nb = [1, 2.0]\nc = {d = 'x', e = true}"),
                          Parsed("c = {e = true, d = 'x'}\nb = [1.0, 2]\na = 1.0")));
    CHECK(!toml_file::Same(Parsed("a = 1"), Parsed("a = 2")) && !toml_file::Same(Parsed("a = 1"), Parsed("a = '1'")));
    CHECK(!toml_file::Same(Parsed("a = [1, 2]"), Parsed("a = [1]")) && !toml_file::Same(Parsed("a = 1"), Parsed("a = 1\nb = 1")));
    CHECK(!toml_file::Same(Parsed("a = true"), Parsed("a = false")) && !toml_file::Same(Parsed("a = {}"), Parsed("b = {}")));
    S_Value table = Parsed("a = 1\nb = 2\n[c]\nd = 3\ne = 4\n[f]\ng = 5\n[h]\n");
    toml_file::RemoveSame(table, Parsed("a = 1\nb = 3\n[c]\nd = 3\ne = 5\nx = 1\n[f]\ng = 5\ni = 6\n"));
    CHECK(toml_file::Same(table, Parsed("b = 2\n[c]\ne = 4\n[h]\n")));
}

void TestLayers()
{
    // No files: the built-in values, whatever they are.
    Problems problems;
    const S_Value builtIn = Read("squad", {}, problems);
    CHECK(problems.empty() && !builtIn.entries.empty());

    // The upper mod's value counts, the lower one's others stay, and the loose file goes before both.
    S_Value table = Read("squad", {Loose("[t]\nc = 30"), Mod("A.dta", "[t]\na = 1\nc = 3"),
                                   Mod("B.dta", "[t]\na = 10\nb = 20\nc = 4\n[u]\nd = 5")}, problems);
    CHECK(problems.empty());
    CHECK(At(table, "t.a") == 1 && At(table, "t.b") == 20 && At(table, "t.c") == 30 && At(table, "u.d") == 5);
    toml_file::RemoveSame(table, builtIn);
    CHECK(toml_file::Same(table, Parsed("[t]\na = 1\nb = 20\nc = 30\n[u]\nd = 5")));

    // An archive searched before the loose files ('+' in load_order.txt) goes before the loose file.
    table = Read("squad", {Mod("A.dta", "[t]\na = 1"), Loose("[t]\na = 2")}, problems);
    CHECK(At(table, "t.a") == 1);

    // A copy of the built-in file changes nothing, neither the loose one nor a mod's; a line changed in it counts.
    const std::string copy = data_tables::BuiltIn("effects");
    const S_Value effects = Parsed(copy).entries.at(0).value;
    const std::string first = effects.entries.at(0).key, second = effects.entries.at(1).key;
    const auto line = [](const std::string &key, int value) { return "[effects]\n" + key + " = " + std::to_string(value) + "\n"; };
    table = Read("effects", {Loose(copy), Mod("Copy.dta", copy), Mod("A.dta", line(first, 9001))}, problems);
    CHECK(At(table, "effects." + first) == 9001 && At(table, "effects." + second) == effects.entries[1].value.number);
    std::string edited = copy;
    const std::string start = "\n" + second;
    const size_t at = edited.find(start), end = edited.find('\n', at + 1);
    if (CHECK(at != std::string::npos))
        edited.replace(at, end - at, start + " = 9002");
    table = Read("effects", {Loose(edited), Mod("A.dta", line(first, 9001))}, problems);
    CHECK(problems.empty() && At(table, "effects." + first) == 9001 && At(table, "effects." + second) == 9002);

    // What is wrong is said with its archive and line; the rest of the file and the other files count.
    table = Read("squad", {Mod("A.dta", "a = 1\nwrong = 2\n"), Mod("B.dta", "b = \n"), Mod("C.dta", "c = 3")}, problems);
    CHECK(At(table, "a") == 1 && At(table, "b") == -1 && At(table, "c") == 3 && problems.size() == 2);
    CHECK(problems.size() == 2 && Has(problems[0], "squad.toml in B.dta, line 1: ") && Has(problems[0], "nothing of the file is used"));
    CHECK(problems.size() == 2 && Has(problems[1], "squad.toml in A.dta, line 2: wrong is not known"));
}

// What a file's `restore` takes back of the lower ones' changes.
void TestRestore()
{
    Problems problems;
    const std::string low = "[sight]\nhalf_angle = 10\nrange = 11\n[t.5]\na = 1\nb = 2\n[t.6]\na = 3\n";
    const auto read = [&](const std::string &high) {
        return Read("squad", {Mod("High.dta", high), Mod("Low.dta", low)}, problems);
    };
    const S_Value builtIn = Read("squad", {}, problems);
    const double angle = At(builtIn, "sight.half_angle");
    CHECK(angle > 0 && angle != 10);

    // One value, one that the built-in file has not, a whole entry; the others stay.
    S_Value table = read("restore.sight.half_angle = true\nrestore.t.5.a = true\nrestore.t.6 = true");
    CHECK(problems.empty() && !table.Find("restore"));
    CHECK(At(table, "sight.half_angle") == angle && At(table, "sight.range") == 11);
    CHECK(At(table, "t.5.a") == -1 && At(table, "t.5.b") == 2 && !table.Find("t")->Find("6"));
    // An entry that has nothing left is gone too: an empty one could count as new.
    table = read("[restore.t.5]\na = true\nb = true\n[restore.t.6]\na = true");
    CHECK(problems.empty() && !table.Find("t"));
    // A section, and all of the file.
    CHECK(toml_file::Same(read("restore = {sight = true, t = true}"), builtIn) && toml_file::Same(read("restore = true"), builtIn));

    // The file's own values come after it, wherever it stands, and those of higher files too; a lower one's stay restored.
    table = read("[t.5]\na = 7\n[restore.t]\n5 = true");
    CHECK(At(table, "t.5.a") == 7 && At(table, "t.5.b") == -1 && At(table, "t.6.a") == 3);
    table = Read("squad", {Loose("sight.half_angle = 20"), Mod("High.dta", "restore.sight = true"), Mod("Low.dta", low)}, problems);
    CHECK(At(table, "sight.half_angle") == 20 && At(table, "sight.range") == At(builtIn, "sight.range"));
    table = Read("squad", {Mod("High.dta", low), Mod("Low.dta", "restore = true")}, problems);
    CHECK(problems.empty() && At(table, "sight.half_angle") == 10);
    // The game folder's file can do it to a mod's.
    table = Read("squad", {Loose("restore.t.5 = true"), Mod("Low.dta", low)}, problems);
    CHECK(!table.Find("t")->Find("5") && At(table, "t.6.a") == 3);
    // A copy of the built-in file with it.
    CHECK(toml_file::Same(read(data_tables::BuiltIn("squad") + "\n[restore]\nsight = true\nt = true"), builtIn) && problems.empty());

    // What no lower file changes needs no word, whether it is there or not.
    CHECK(At(read("restore.sight.dog_range = true\nrestore.nothing.a = true\nrestore.sight.range.a = true"), "sight.range") == 11);
    CHECK(problems.empty());
    // What is no mark is said, and the others count.
    table = read("[restore.sight]\nhalf_angle = 60\nrange = true\n[restore.t]\n5 = false");
    CHECK(At(table, "sight.half_angle") == 10 && At(table, "sight.range") == At(builtIn, "sight.range") && At(table, "t.5.a") == 1);
    CHECK(problems.size() == 2 && Said(problems, "squad.toml in High.dta, line 2: restore.sight.half_angle ", "has to be true, or a table") &&
          Said(problems, "line 5: restore.t.5 ", "has to be true"));

    // The names of the holsters' models are the same in any letters.
    table = Read("squad", {Mod("High.dta", "restore.models.'Soldier.4ds' = true"), Mod("Low.dta", "[models.'SOLDIER.4DS']\na = 1")}, problems);
    CHECK(!table.Find("models"));

    // A new entry of a lower mod: gone, and its number is free for another, without a word.
    const data_tables::S_NewEntries items = {{"items"}, "record"};
    const std::string rifle = "[items.600]\nrecord = 'a'\nw = 1\n[items.'low:gun']\nrecord = 'a'\nw = 5\n";
    table = Read("items", {Mod("High.dta", "restore.items.600 = true\nitems.600 = {record = 'b'}\n[restore.items.'low:gun']\nw = true"),
                           Mod("Low.dta", rifle)}, problems, items);
    CHECK(problems.empty() && table.Find("items")->Find("600")->Find("record")->text == "b" && At(table, "items.600.w") == -1);
    const std::string gun = "items." + std::to_string(entry_names::Find(entry_names::ITEM, "low:gun"));
    CHECK(At(table, gun + ".record") == 0 && At(table, gun + ".w") == -1);
    // A name of a mod that is not there.
    Read("items", {Mod("High.dta", "restore.items.'other:gun' = true")}, problems, items);
    CHECK(problems.empty());
}

void TestNewEntries()
{
    const data_tables::S_NewEntries items = {{"items"}, "record"};
    Problems problems;
    const auto item = [](int number, const char *values) { return "[items." + std::to_string(number) + "]\n" + values + "\n"; };
    // The same number chosen twice: the upper mod's whole. A change of the lower mod's new item, and one that only the lower
    // mod has, are as ever.
    const std::string lower = item(600, "record = 'a'\nw = 1\nx = 1") + item(601, "record = 'a'\nw = 1") + item(602, "record = 'a'\nw = 1") +
                              item(610, "record = 'a'\nw = 1\nx = 1") + item(620, "record = 'a'\nw = 1") + item(5, "w = 1\nx = 1");
    const std::string upper = item(600, "record = 'b'\nw = 2") + item(601, "record = 'a'\nw = 2") + item(602, "record = 'b'\nw = 2") +
                              item(610, "w = 2") + item(5, "w = 2");
    S_Value table = Read("squad", {Mod("Up.dta", upper), Mod("Low.dta", lower)}, problems, items);
    CHECK(At(table, "items.600.w") == 2 && At(table, "items.600.x") == -1);
    CHECK(At(table, "items.610.w") == 2 && At(table, "items.610.x") == 1 && At(table, "items.620.w") == 1);
    CHECK(At(table, "items.5.w") == 2 && At(table, "items.5.x") == 1);
    CHECK(problems.size() == 1 && problems[0] == "Tables\\OpenHD2\\squad.toml in Up.dta: items 600 to 602: "
                                                 "Tables\\OpenHD2\\squad.toml in Low.dta has others of the same number, which are not used");
    // Entries with names.
    Problems named;
    Read("squad", {Mod("Up.dta", "[maps.'My Map']\nrecord = 'b'\n[maps.Fort]\nrecord = 'b'"),
                   Mod("Low.dta", "[maps.'My Map']\nrecord = 'a'\n[maps.Fort]\nrecord = 'a'")}, named, {{"maps"}, "record"});
    CHECK(named.size() == 1 && named[0] == "Tables\\OpenHD2\\squad.toml in Up.dta: maps \"Fort\", \"My Map\": "
                                           "Tables\\OpenHD2\\squad.toml in Low.dta has others of the same name, which are not used");
    // Three mods: each pair is said once.
    table = Read("squad", {Mod("Up.dta", item(600, "record = 'b'\nw = 3") + item(603, "record = 'b'\nw = 3")),
                           Mod("Mid.dta", item(600, "record = 'b'\nw = 2")), Mod("Low.dta", lower + item(603, "record = 'b'\nw = 1"))},
                 problems, items);
    CHECK(At(table, "items.600.w") == 3 && At(table, "items.603.w") == 3 && At(table, "items.601.w") == 1);
    CHECK(problems.size() == 3 && Said(problems, "in Mid.dta: items 600: ", "in Low.dta has") &&
          Said(problems, "in Up.dta: items 600: ", "in Mid.dta has") && Said(problems, "in Up.dta: items 603: ", "in Low.dta has"));
    // One made from the other: nothing to say. One that the lower mod took away is there again.
    table = Read("squad", {Mod("Up.dta", item(600, "x = 1\nrecord = 'a'\nw = 1.0")), Mod("Low.dta", lower)}, problems, items);
    CHECK(problems.empty() && At(table, "items.600.w") == 1);
    table = Read("squad", {Mod("Up.dta", item(5, "record = 'a'\nw = 1")), Mod("Low.dta", item(5, "present = false"))}, problems, items);
    CHECK(problems.empty() && At(table, "items.5.w") == 1 && !table.Find("items")->Find("5")->Find("present"));
    // More than one section: each by itself.
    const std::string sounds = "[shots.90]\nname = 'a'\nx = 1\n[steps.90]\nname = 'a'\nx = 1\n[steps.91]\nname = 'a'\nx = 1\n";
    table = Read("squad", {Mod("Up.dta", "[steps.90]\nname = 'b'\n[steps.91]\nw = 2"), Mod("Low.dta", sounds)}, problems,
                 {{"shots", "steps", "hits"}, "name"});
    CHECK(At(table, "shots.90.x") == 1 && At(table, "steps.90.x") == -1 && At(table, "steps.91.x") == 1 && At(table, "steps.91.w") == 2);
    CHECK(problems.size() == 1 && Said(problems, "in Up.dta: steps 90: ", "in Low.dta has"));
    // A table without such entries: value by value.
    table = Read("squad", {Mod("Up.dta", item(600, "record = 'b'\nw = 2")), Mod("Low.dta", lower)}, problems);
    CHECK(problems.empty() && At(table, "items.600.w") == 2 && At(table, "items.600.x") == 1);
}

void WriteText(const char *path, const std::string &text)
{
    if (FILE *file = std::fopen(ci_path::Resolve(path).c_str(), "w")) {
        std::fwrite(text.data(), 1, text.size(), file);
        std::fclose(file);
    }
}

std::string ReadText(const char *path)
{
    std::string text;
    if (FILE *file = std::fopen(ci_path::Resolve(path).c_str(), "r")) {
        for (int c; (c = std::fgetc(file)) != EOF;)
            text += static_cast<char>(c);
        std::fclose(file);
    }
    return text;
}

// The tables' files of some mods, by the tables' names.
void UseTables(const std::map<std::string, std::vector<S_FileCopy>> &tables)
{
    g_files.clear();
    for (const auto &table : tables)
        g_files["Tables\\OpenHD2\\" + table.first + ".toml"] = table.second;
    entry_names::Forget();
}

void TestNames()
{
    using namespace entry_names;
    const data_tables::S_NewEntries items = {{"items"}, "record"};
    Problems problems;
    const auto read = [&](const char *table, const data_tables::S_NewEntries &newEntries = {}) {
        problems.clear();
        return data_tables::Read(table, CheckLayer, problems, newEntries);
    };

    // A name's number is the same for ever and on every machine: saved games and models have it. These may not change.
    const std::string sten = "[items.'nwm:sten']\nrecord = 'a'\nammo_item = 'nwm:45_acp'\nshell_sound = 'nwm:shell'\nweight = 3\n"
                             "[items.'nwm:sten'.weapon]\nshot_sound = 'nwm:sten_shot'\neffect = 'nwm:smoke'\n"
                             "[items.'nwm:45_acp']\nrecord = 'b'\n";
    const std::string sounds = "[weapon_shooting.'nwm:sten_shot']\nname = 'Sten'\n[falling_hit.'nwm:shell']\nname = 'Shell'\n";
    UseTables({{"items", {Mod("Sten.dta", sten)}}, {"sounds", {Mod("Sten.dta", sounds)}},
               {"particles", {Mod("Sten.dta", "[effects.'nwm:smoke']\nname = 'Smoke'\nlike = 5")}},
               {"car_effects", {Mod("Sten.dta", "[effects.'nwm:smoke']\nname = 'Dust'\nlike = 'nwm:smoke'")}},
               {"materials", {Mod("Sten.dta", "[materials.'nwm:mud']\nname = 'Mud'\nhit_sound = 'nwm:shell'\ncar_dust_effect = 'nwm:smoke'\n"
                                              "hit_effect = 'nwm:smoke'")}},
               {"effects", {Mod("Sten.dta", "[effects]\nexplosions = [43, 'nwm:smoke']\nflare = 'nwm:smoke'\n[smoke.'nwm:smoke']\nradius = 5")}},
               {"tyres", {Mod("Sten.dta", "[types.42.surfaces.'nwm:mud']\nrolling = 1")}},
               {"loadouts", {Mod("Sten.dta", "[presets.70]\nhands = 'nwm:sten'\nhead = -1\nbelt = [['nwm:45_acp', 5], [60, 1]]")}},
               {"campaigns", {Mod("Sten.dta", "[campaigns.0.missions.1]\nkits = [[70, 'nwm:sten', -1]]\n[campaigns.0.missions.1.items]\n"
                                              "'nwm:sten' = 2\n5 = 1")}},
               {"maps", {Mod("Sten.dta", "[every_map.items]\n'nwm:sten' = [1, 20]\n[deathmatch.'My Map'.items]\n'nwm:sten' = false")}},
               {"fpv_animations", {Mod("Sten.dta", "[items.'nwm:sten']\nlike = 'nwm:45_acp'")}},
               {"music", {Mod("Sten.dta", "[tracks]\nmenu = 'nwm:shell'")}}});
    CHECK(Find(ITEM, "nwm:sten") == 20705 && Find(ITEM, "nwm:45_acp") == 17593 && Find(SOUND, "nwm:sten_shot") == 28290);
    CHECK(Find(EFFECT, "nwm:smoke") == 8934 && Find(CAR_EFFECT, "nwm:smoke") == 8934 && Find(MATERIAL, "nwm:mud") == 249);
    CHECK(Find(ITEM, "nwm:mud") == -1 && Find(ITEM, "sten") == -1);
    const int shell = Find(SOUND, "nwm:shell");
    CHECK(shell >= 1024);

    S_Value table = read("items", items);
    CHECK(problems.empty() && At(table, "items.20705.weight") == 3 && At(table, "items.20705.ammo_item") == 17593);
    CHECK(At(table, "items.20705.shell_sound") == shell && At(table, "items.20705.weapon.shot_sound") == 28290);
    CHECK(At(table, "items.20705.weapon.effect") == 8934 && table.Find("items")->Find("17593"));
    CHECK(table.Find("items")->Find("20705")->Find("ammo_item")->kind == toml_file::INTEGER);
    CHECK(read("sounds").Find("weapon_shooting")->Find("28290") && problems.empty());
    CHECK(read("particles").Find("effects")->Find("8934") && problems.empty());
    CHECK(At(read("car_effects"), "effects.8934.like") == 8934 && problems.empty());
    table = read("materials");
    CHECK(problems.empty() && At(table, "materials.249.hit_sound") == shell && At(table, "materials.249.hit_effect") == 8934 &&
          At(table, "materials.249.car_dust_effect") == 8934);
    table = read("effects");
    CHECK(problems.empty() && At(table, "effects.flare") == 8934 && At(table, "smoke.8934.radius") == 5);
    CHECK(toml_file::Same(*table.Find("effects")->Find("explosions"), *Parsed("a = [43, 8934]").Find("a")));
    CHECK(At(read("tyres"), "types.42.surfaces.249.rolling") == 1 && problems.empty());
    table = read("loadouts");
    CHECK(problems.empty() && toml_file::Same(*table.Find("presets")->Find("70"),
                                              Parsed("hands = 20705\nhead = -1\nbelt = [[17593, 5], [60, 1]]")));
    table = read("campaigns");
    CHECK(problems.empty() && toml_file::Same(*table.Find("campaigns")->Find("0")->Find("missions")->Find("1"),
                                              Parsed("kits = [[70, 20705, -1]]\nitems = {20705 = 2, 5 = 1}")));
    table = read("maps");
    CHECK(problems.empty() && table.Find("every_map")->Find("items")->Find("20705") &&
          table.Find("deathmatch")->Find("My Map")->Find("items")->Find("20705"));
    CHECK(At(read("fpv_animations"), "items.20705.like") == 17593 && problems.empty());
    CHECK(At(read("music"), "tracks.menu") == shell && problems.empty());
    // The list for people.
    const std::string list = ReadText("Tables\\OpenHD2\\names.log");
    CHECK(Has(list, "\nitems\n 17593  nwm:45_acp\n 20705  nwm:sten\n") && Has(list, "\nmaterials\n   249  nwm:mud\n"));

    // Another mod changes one by its name or its number, and the higher one counts. Without that mod nothing is said.
    const std::string change = "[items.'nwm:sten']\nweight = 4\n[items.17593]\nweight = 5\n";
    UseTables({{"items", {Mod("Up.dta", change), Mod("Sten.dta", sten)}}, {"sounds", {Mod("Sten.dta", sounds)}}});
    table = read("items", items);
    CHECK(At(table, "items.20705.weight") == 4 && At(table, "items.20705.ammo_item") == 17593 && At(table, "items.17593.weight") == 5);
    // (No file has the effect here: the value is left out and said.)
    CHECK(problems.size() == 1 && Said(problems, "Sten.dta, line 8: items.\"nwm:sten\".weapon.effect has \"nwm:smoke\"",
                                       "is no effect of any mod that is there"));
    CHECK(At(table, "items.20705.weapon.effect") == -1 && At(table, "items.20705.weapon.shot_sound") == 28290);
    UseTables({{"items", {Mod("Up.dta", "[items.'nwm:sten']\nweight = 4")}}});
    CHECK(!read("items", items).Find("items")->Find("20705") && problems.empty());
    // One of a mod that is there, but written wrong or without its record.
    UseTables({{"items", {Mod("Up.dta", "[items.'nwm:stn']\nweight = 4\n[items.'Big:one']\nrecord = 'a'\n[items.5]\nammo_item = 'a:b:c'"),
                          Mod("Sten.dta", "[items.'nwm:sten']\nrecord = 'a'")}}});
    table = read("items", items);
    CHECK(problems.size() == 3 && Said(problems, "items.\"nwm:stn\" is no item", "has no \"record\" to be a new one"));
    CHECK(Said(problems, "items.\"Big:one\" is no name", "") && Said(problems, "items.5.ammo_item has \"a:b:c\", which is no name", ""));
    CHECK(!table.Find("items")->Find("5") || !table.Find("items")->Find("5")->Find("ammo_item"));

    // Two mods with the same new name: as with the same number, said with the name.
    UseTables({{"items", {Mod("Up.dta", "[items.'nwm:sten']\nrecord = 'b'\nweight = 7"),
                          Mod("Low.dta", "[items.'nwm:sten']\nrecord = 'a'\nx = 1")}}});
    table = read("items", items);
    CHECK(At(table, "items.20705.weight") == 7 && At(table, "items.20705.x") == -1);
    CHECK(problems.size() == 1 && Said(problems, "in Up.dta: items \"nwm:sten\": ", "in Low.dta has others of the same name"));

    // A name for a number: a new item's, one of the original's, and one that other mods call by its number.
    UseTables({{"items", {Mod("Up.dta", "[items.612]\nweight = 9\n[items.13]\nammo_item = 'nwm:sten'"),
                          Mod("Sten.dta", "[items.'nwm:sten']\nrecord = 'a'\nnumber = 612\nweight = 3\n"
                                          "[items.'nwm:colt']\nnumber = 12\nweight = 1")}}});
    CHECK(Find(ITEM, "nwm:sten") == 612 && Find(ITEM, "nwm:colt") == 12);
    table = read("items", items);
    CHECK(problems.empty() && At(table, "items.612.weight") == 9 && At(table, "items.12.weight") == 1 && At(table, "items.13.ammo_item") == 612);
    CHECK(!table.Find("items")->Find("612")->Find("number"));
    UseTables({{"materials", {Mod("A.dta", "[materials.'a:b']\nname = 'x'\nnumber = 256\n[materials.'a:c']\nname = 'x'\nnumber = 'y'")}}});
    read("materials");
    CHECK(problems.size() == 2 && Said(problems, "materials.\"a:b\".number has to be a whole number from 0 to 255", ""));

    // Two names of the same number: the later one by the alphabet goes on, whatever the order of the mods, and it is said where
    // the numbers last. A number that a file has itself is no name's.
    std::map<int, std::string> byNumber;
    std::string first, second;
    for (int i = 0; second.empty(); ++i) {
        const std::string name = "a:" + std::to_string(1000 + i);
        UseTables({{"materials", {Mod("A.dta", "[materials.'" + name + "']\nname = 'x'")}}});
        const auto other = byNumber.emplace(Find(MATERIAL, name), name);
        if (!other.second) {
            first = other.first->second;
            second = name;
        }
    }
    const auto material = [](const std::string &name) { return "[materials.'" + name + "']\nname = '" + name + "'\n"; };
    UseTables({{"materials", {Mod("A.dta", material(first))}}});
    const int number = Find(MATERIAL, first), next = number == 255 ? 128 : number + 1;
    for (const bool swapped : {false, true}) {
        UseTables({{"materials", {Mod("A.dta", material(swapped ? first : second)), Mod("B.dta", material(swapped ? second : first))}}});
        CHECK(Find(MATERIAL, first) == number && Find(MATERIAL, second) == next);
        read("materials");
        CHECK(problems.size() == 1 && Said(problems, ("the material \"" + second + "\" has the number " + std::to_string(next)).c_str(),
                                           ("is that of \"" + first + "\"").c_str()));
    }
    UseTables({{"materials", {Mod("A.dta", material(first)), Mod("B.dta", "[materials." + std::to_string(number) + "]\nname = 'old'")}}});
    CHECK(Find(MATERIAL, first) == next);
    // More than there is room for.
    std::string many;
    for (int i = 0; i < 130; ++i)
        many += material("a:" + std::to_string(i));
    UseTables({{"materials", {Mod("A.dta", many)}}});
    std::map<int, int> used;
    for (int i = 0; i < 130; ++i)
        ++used[Find(MATERIAL, "a:" + std::to_string(i))];
    CHECK(used.size() == 129 && used[-1] == 2 && used.begin()->second == 2 && used.rbegin()->first == 255);
    read("materials");
    CHECK(Said(problems, "is left out: there are no numbers left", ""));

    // What the tables' own checks say has the names again.
    UseTables({{"items", {Mod("Sten.dta", sten)}}, {"sounds", {Mod("Sten.dta", sounds)}}});
    CHECK(InWords("Tables\\OpenHD2\\items.toml in A.dta, line 5: items.20705.weight has to be a number from 0 to 1000") ==
          "Tables\\OpenHD2\\items.toml in A.dta, line 5: items.\"nwm:sten\".weight has to be a number from 0 to 1000");
    CHECK(InWords("sounds.toml: weapon_shooting.28290.near is 1.5") == "sounds.toml: weapon_shooting.\"nwm:sten_shot\".near is 1.5");
    CHECK(InWords("items.5.weight 20705 presets.20705") == "items.5.weight 20705 presets.20705" && InWords("").empty());

    // Without names nothing is left of the list.
    UseTables({});
    CHECK(Find(ITEM, "nwm:sten") == -1 && !FileExists("Tables\\OpenHD2\\names.log"));
}

void TestDescriptions()
{
    Problems problems;
    std::vector<mods::S_Mod> all = mods::Read(
        {Mod("P.dta", "id = 'pistol'\nname = 'Pistol aiming'\nversion = '2.1'\nauthor = 'x'\nneeds = ['nwm', 'gone']\nabove = ['nwm', 'other']"),
         Loose("id = 'loose'"), Mod("N.dta", "id = 'nwm'\nabove = ['pistol']"), {FILE_IN_ARCHIVE, "Others.dta", "id = 'game'"}}, problems);
    CHECK(problems.empty() && all.size() == 2);
    CHECK(all.size() == 2 && all[0].id == "pistol" && all[0].name == "Pistol aiming" && all[0].version == "2.1" && all[0].archive == "P.dta" &&
          all[0].needs.size() == 2 && all[0].above.size() == 2);
    mods::Check(all, problems);
    CHECK(problems.size() == 2 && problems[0] == "Pistol aiming (P.dta) needs the mod \"gone\", which is not in the Mods folder");
    CHECK(problems.size() == 2 && problems[1] == "N.dta has to be above Pistol aiming (P.dta): put it on an earlier line of Mods\\load_order.txt");
    problems.clear();
    all = mods::Read({Mod("A.dta", "id = 'same'"), Mod("B.dta", "id = 'same'"), Mod("C.dta", "name = 'no id'"), Mod("D.dta", "")}, problems);
    mods::Check(all, problems);
    CHECK(all.size() == 4 && problems.size() == 1 && problems[0] == "B.dta and A.dta are both the mod \"same\"");

    problems.clear();
    all = mods::Read({Mod("A.dta", "id = 'Big Letters'\nname = 5\nneeds = 'nwm'\nabove = ['a', 1]\nother = 1"), Mod("B.dta", "id = ")}, problems);
    CHECK(problems.size() == 6 && Said(problems, "mod.toml in A.dta, line 1: ", "id has to be a name of small letters, digits, _, - and ."));
    CHECK(Said(problems, "line 2: ", "name has to be a text") && Said(problems, "line 3: ", "needs has to be a list of other mods' ids"));
    CHECK(Said(problems, "line 4: ", "above has to be") && Said(problems, "line 5: ", "other is not known") &&
          Said(problems, "mod.toml in B.dta, line 1: ", ""));
    CHECK(all.size() == 2 && all[0].id.empty() && all[0].needs.empty() && all[0].above.empty());

    // The lowest version of the game: this one and older ones will do.
    const auto version = [](int more) {
        return std::to_string(GAME_VERSION_MAJOR) + "." + std::to_string(GAME_VERSION_MINOR) + "." + std::to_string(GAME_VERSION_PATCH + more);
    };
    const std::string minor = std::to_string(GAME_VERSION_MAJOR) + "." + std::to_string(GAME_VERSION_MINOR);
    problems.clear();
    all = mods::Read({Mod("A.dta", "needs_openhd2 = '" + version(0) + "'"), Mod("B.dta", "needs_openhd2 = '1.9'"),
                      Mod("C.dta", "needs_openhd2 = '" + minor + "'"), Mod("D.dta", "name = 'New'\nneeds_openhd2 = '" + version(1) + "'"),
                      Mod("E.dta", "needs_openhd2 = '" + std::to_string(GAME_VERSION_MAJOR + 1) + ".0'")}, problems);
    CHECK(problems.empty());
    mods::Check(all, problems);
    CHECK(problems.size() == 2 && problems[0] == "New (D.dta) needs OpenHD2 " + version(1) + " or newer, and this is " + version_text::OwnVersion());
    CHECK(problems.size() == 2 && Has(problems[1], "E.dta needs OpenHD2 "));
    problems.clear();
    all = mods::Read({Mod("A.dta", "needs_openhd2 = 1.14"), Mod("B.dta", "needs_openhd2 = '1'"), Mod("C.dta", "needs_openhd2 = 'v1.14'")}, problems);
    CHECK(problems.size() == 3 && Has(problems[0], "line 1: needs_openhd2 has to be a version in quotes, such as \"1.14\"") && all[1].needsOpenHD2.empty());

    // Mods that do not work together: each two once, whichever of them says so, and not one that is not there.
    problems.clear();
    all = mods::Read({Mod("A.dta", "id = 'a'\nname = 'Alpha'\nconflicts = ['b', 'gone']"), Mod("B.dta", "id = 'b'\nconflicts = ['a']"),
                      Mod("C.dta", "id = 'c'\nconflicts = ['a', 'c']"), Mod("D.dta", "name = 'no id'")}, problems);
    mods::Check(all, problems);
    CHECK(problems == Problems({"Alpha (A.dta) and B.dta do not work together: turn one of them off",
                                "Alpha (A.dta) and C.dta do not work together: turn one of them off"}));
    problems.clear();
    all = mods::Read({Mod("A.dta", "conflicts = 'b'")}, problems);
    CHECK(problems.size() == 1 && Has(problems[0], "conflicts has to be a list of other mods' ids"));
}

void TestWholeFiles()
{
    Problems problems;
    const S_FileCopy game = {FILE_IN_ARCHIVE, "Others.dta", "original"};
    mods::CheckWholeFile("Tables\\items.sav", {}, problems);
    mods::CheckWholeFile("Tables\\items.sav", {Mod("A.dta", "a"), game}, problems);
    mods::CheckWholeFile("Tables\\items.sav", {Loose("a"), game}, problems);
    mods::CheckWholeFile("Tables\\items.sav", {Mod("A.dta", "a"), Mod("B.dta", "a"), game}, problems);
    CHECK(problems.empty());
    mods::CheckWholeFile("Tables\\items.sav", {Mod("A.dta", "a"), Mod("B.dta", "b"), Mod("C.dta", "c"), game}, problems);
    CHECK(problems.size() == 1 && problems[0] == "Tables\\items.sav: the one in A.dta is used, and not that of B.dta, C.dta");
    problems.clear();
    mods::CheckWholeFile("Tables\\items.sav", {Loose("l"), Mod("B.dta", "b"), game}, problems);
    CHECK(problems.size() == 1 && problems[0] == "Tables\\items.sav: the one in the game's folder is used, and not that of B.dta");
}

const char *const ENGLISH_TEXTS = "Tables\\OpenHD2\\texts\\english.toml";
const char *const GERMAN_TEXTS = "Tables\\OpenHD2\\texts\\german.toml";

// The game's texts with those of the mods over them.
void ApplyTexts(C_GameTexts &texts, const char *language, Problems &problems, bool unicodeFont = false)
{
    texts.Clear();
    texts.AddLines("5 \"Thompson\"\r\n6 \"%s joined team %d\"\r\n7 \"Wood\"\r\n");
    problems.clear();
    text_table::Apply(texts, language, unicodeFont, problems);
}

void TestTexts()
{
    C_GameTexts texts;
    Problems problems;
    const auto text = [&texts](int id) { return std::string(texts.Get(id).c_str()); };

    // The higher mod's before the lower one's, both before the game's; the game folder's before all.
    g_files = {{ENGLISH_TEXTS, {Mod("High.dta", "[texts]\n5 = 'High'\n30000 = 'Welrod'"),
                                Mod("Low.dta", "[texts]\n5 = 'Low'\n7 = 'Oak'\n30001 = 'Sten'")}}};
    ApplyTexts(texts, "english", problems);
    CHECK(problems.empty());
    CHECK(text(5) == "High" && text(7) == "Oak" && text(30000) == "Welrod" && text(30001) == "Sten");
    CHECK(text(6) == "%s joined team %d");
    CHECK(texts.GetTexts().size() == 5);
    g_files[ENGLISH_TEXTS].insert(g_files[ENGLISH_TEXTS].begin(), Loose("texts.5 = 'Mine'\ntexts.30000 = 'My Welrod'"));
    ApplyTexts(texts, "English", problems);
    CHECK(problems.empty());
    CHECK(text(5) == "Mine" && text(30000) == "My Welrod" && text(7) == "Oak");

    // The same new number in two mods; the same text needs no word.
    g_files = {{ENGLISH_TEXTS, {Mod("High.dta", "[texts]\n5 = 'a'\n30000 = 'b'\n30001 = 'c'\n30002 = 'd'"),
                                Mod("Low.dta", "[texts]\n5 = 'e'\n30000 = 'f'\n30001 = 'g'\n30002 = 'd'")}}};
    ApplyTexts(texts, "english", problems);
    CHECK(text(30000) == "b");
    CHECK(problems == Problems{std::string(ENGLISH_TEXTS) + " in High.dta: texts 30000, 30001: " + ENGLISH_TEXTS +
                               " in Low.dta has others of the same number, which are not used"});

    // Taken back: the game's own text, and no new one.
    g_files = {{ENGLISH_TEXTS, {Mod("High.dta", "[restore.texts]\n5 = true\n30000 = true"),
                                Mod("Low.dta", "[texts]\n5 = 'e'\n7 = 'f'\n30000 = 'g'")}}};
    ApplyTexts(texts, "english", problems);
    CHECK(problems.empty() && text(5) == "Thompson" && text(7) == "f" && !texts.Has(30000));

    // Another language: its own texts, and the English ones of the numbers that have none.
    g_files = {{ENGLISH_TEXTS, {Mod("A.dta", "[texts]\n5 = 'English'\n30000 = 'Sling'\n30001 = 'Mine'")}},
               {GERMAN_TEXTS, {Mod("A.dta", "[texts]\n7 = 'H\xC3\xB6lzer'\n30001 = 'M\xC3\xAAne'")}}};
    ApplyTexts(texts, "german", problems);
    CHECK(problems.empty());
    CHECK(text(5) == "Thompson" && text(7) == "H\xF6lzer" && text(30000) == "Sling" && text(30001) == "M\xEAne");
    ApplyTexts(texts, "german", problems, true);
    CHECK(text(7) == "H\xC3\xB6lzer");                      // (the Unicode font)
    // The American edition has all of the English ones, and its own before them.
    g_files["Tables\\OpenHD2\\texts\\englishus.toml"] = {Mod("A.dta", "[texts]\n30001 = 'Trap'")};
    ApplyTexts(texts, "EnglishUS", problems);
    CHECK(problems.empty());
    CHECK(text(5) == "English" && text(30000) == "Sling" && text(30001) == "Trap");

    // Mistakes: each is said, and the rest counts.
    g_files = {{ENGLISH_TEXTS, {Mod("A.dta", "text = 1\n[texts]\n5 = 8\nabc = 'a'\n007 = 'b'\n268435456 = 'c'\n268435455 = 'd'\n"
                                             "7 = \"\"\n30000 = \"a\\nb\"\n30001 = 'good'")}}};
    ApplyTexts(texts, "english", problems);
    CHECK(problems.size() == 7);
    CHECK(text(5) == "Thompson" && text(7) == "Wood" && !texts.Has(30000) && text(30001) == "good" && text(268435455) == "d");

    // What the game puts in has to stay.
    const auto taken = [&](const char *six) {
        g_files = {{ENGLISH_TEXTS, {Mod("A.dta", std::string("texts.6 = '") + six + "'")}}};
        ApplyTexts(texts, "english", problems);
        return problems.empty() && text(6) == six;
    };
    CHECK(taken("%s is in %d now") && taken("100%% %s, %d") && taken("100% %s, %d"));
    CHECK(!taken("somebody joined") && text(6) == "%s joined team %d");
    CHECK(!taken("%d %s") && !taken("%s %d %s") && !taken("%s %.2f") && !taken("%s %%d"));
    CHECK(problems.size() == 1 && problems[0] == std::string(ENGLISH_TEXTS) + " in A.dta, line 1: texts.6 has to have %s, %d in "
                                                 "this order, as the text it is for");
    g_files = {{ENGLISH_TEXTS, {Mod("A.dta", "[texts]\n5 = 'Thompson %s'\n7 = '50 % wood'")}}};
    ApplyTexts(texts, "english", problems);
    CHECK(problems.size() == 1 && text(5) == "Thompson" && text(7) == "50 % wood");
}

// The Mods screen's list: what does not suit a mod among those that are on.
void TestModList()
{
    const auto file = [](const char *name, bool enabled, const char *description) {
        S_ModFile mod;
        mod.file = name;
        mod.enabled = enabled;
        mod.description = description;
        return mod;
    };
    g_mods = {file("Off.dta", false, "id = 'off'\nname = 'Turned off'"), file("Sounds", true, "id = 'sounds'"),
              file("P.dta", true, "id = 'p'\nname = 'Pistols'\nauthor = 'A'\ndescription = 'Two'\n"
                                  "needs = ['off', 'gone', 'sounds']\nabove = ['sounds', 'off', 'z']"),
              file("Broken.dta", true, "id = "), file("Z.dta", true, "id = 'z'")};
    std::vector<mods::S_Listed> list = mods::List();
    CHECK(list.size() == 5 && list[2].file.file == "P.dta" && list[2].about.name == "Pistols" && list[2].about.author == "A" &&
          list[2].about.description == "Two");
    CHECK(list[3].about.archive == "Broken.dta" && list[3].about.id.empty());
    mods::S_Unsuited unsuited = mods::FindUnsuited(list, 2);
    CHECK(unsuited.missing == std::vector<std::string>({"off", "gone"}));
    CHECK(unsuited.above.size() == 1 && unsuited.above[0] == &list[1].about);
    // On, it is no longer missing, but it is higher.
    list[0].file.enabled = true;
    unsuited = mods::FindUnsuited(list, 2);
    CHECK(unsuited.missing == std::vector<std::string>({"gone"}));
    CHECK(unsuited.above.size() == 2 && unsuited.above[1] == &list[0].about);
    // One that is off is looked at as if it were on.
    list[2].file.enabled = false;
    CHECK(mods::FindUnsuited(list, 2).above.size() == 2 && mods::FindUnsuited(list, 1).missing.empty());

    // Two that do not work together: both have it, while the other one is on.
    g_mods = {file("Off.dta", false, "id = 'off'"), file("A.dta", true, "id = 'a'\nconflicts = ['b', 'off']\nneeds_openhd2 = '99.0'"),
              file("B.dta", true, "id = 'b'")};
    list = mods::List();
    unsuited = mods::FindUnsuited(list, 1);
    CHECK(unsuited.conflicts.size() == 1 && unsuited.conflicts[0] == &list[2].about && unsuited.openhd2 == "99.0" && unsuited.Any());
    unsuited = mods::FindUnsuited(list, 2);
    CHECK(unsuited.conflicts.size() == 1 && unsuited.conflicts[0] == &list[1].about && unsuited.openhd2.empty() && unsuited.Any());
    CHECK(mods::FindUnsuited(list, 0).conflicts.size() == 1);   // (looked at as if it were on)
    list[1].file.enabled = false;
    CHECK(!mods::FindUnsuited(list, 2).Any());
}

// All of it at the program's start, into the log and the file.
void TestReport()
{
    g_files = {{"mod.toml", {Mod("P.dta", "id = 'p'\nname = 'Pistols'\nversion = '2'\nneeds = ['nwm']")}},
               {"Tables\\items.sav", {Mod("P.dta", "a"), Mod("Q.dta", "b")}}};
    const std::string list = "Mod archive 1: P.dta\n", mod = "Pistols (P.dta), version 2\n";
    MakeDirectory("Mods");
    WriteText("Mods\\mods.log", list);
    g_log.clear();
    mods::Report();
    CHECK(g_log == "Tables: Pistols (P.dta) needs the mod \"nwm\", which is not in the Mods folder\n"
                   "Tables: Tables\\items.sav: the one in P.dta is used, and not that of Q.dta\n");
    CHECK(FileExists("Tables\\OpenHD2\\errors.log"));
    CHECK(ReadText("Mods\\mods.log") == list + mod);
    g_log.clear();
    mods::Report();
    CHECK(g_log.empty());                                // (a problem is said once)
    CHECK(ReadText("Mods\\mods.log") == list + mod + mod);
    mods::Report(true);
    CHECK(ReadText("Mods\\mods.log") == list + mod + mod);  // (only the start's)
    // Before the tables are read again all is forgotten: it is said again, and the log begins anew.
    CHECK(data_tables::Reported().size() >= 2);
    data_tables::ForgetReported();
    CHECK(data_tables::Reported().empty());
    data_tables::Report({"only this"});
    CHECK(data_tables::Reported() == Problems{"only this"} && ReadText("Tables\\OpenHD2\\errors.log") == "only this\n");
    data_tables::ForgetReported();
    data_tables::Report({});
    CHECK(!FileExists("Tables\\OpenHD2\\errors.log"));     // (nothing is wrong any more)
    DeleteFileAt("Mods\\mods.log");
    mods::Report();
    CHECK(!FileExists("Mods\\mods.log"));                // (it is rw_data's to make)
}

}  // namespace

// --- the game's files, and the engine's log

std::vector<S_ModFile> FindModFiles() { return g_mods; }
std::string ModPath(const std::string &file) { return "Mods/" + file; }

std::vector<S_FileCopy> ReadFileCopies(const char *path, int)
{
    const auto files = g_files.find(path);
    return files == g_files.end() ? std::vector<S_FileCopy>() : files->second;
}

int ShowMessage(const char *, const char *, unsigned int) { return 0; }
extern "C" {
int RW_DATA_CALL dtaOpen(const char *, bool) { return -1; }
int RW_DATA_CALL dtaRead(int, void *, int) { return -1; }
int RW_DATA_CALL dtaSeek(int, int, int) { return -1; }
bool RW_DATA_CALL dtaClose(int) { return false; }
void dbgPrintf(const char *format, ...)
{
    char text[1024];
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(text, sizeof text, format, arguments);
    va_end(arguments);
    g_log += std::string(text) + "\n";
}
}

int main()
{
    TestValues();
    TestLayers();
    TestRestore();
    TestNewEntries();
    TestNames();
    TestDescriptions();
    TestWholeFiles();
    TestTexts();
    TestModList();
    TestReport();
    if (g_failed)
        std::printf("%d failed\n", g_failed);
    else
        std::printf("ok\n");
    return g_failed ? 1 : 0;
}
