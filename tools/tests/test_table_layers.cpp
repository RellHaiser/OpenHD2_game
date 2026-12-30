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
#include "game/game_texts.h"
#include "game/mods.h"
#include "game/table_check.h"
#include "game/text_table.h"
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

// All of it at the program's start, into the log and the file.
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
}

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
    DeleteFileAt("Mods\\mods.log");
    mods::Report();
    CHECK(!FileExists("Mods\\mods.log"));                // (it is rw_data's to make)
}

}  // namespace

// --- the game's files, and the engine's log

std::vector<S_ModFile> FindModFiles() { return g_mods; }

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
    TestNewEntries();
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
