// Names in the place of numbers (see entry_names.h).
#include "game/entry_names.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>
#include <utility>

#include "common/archive_files.h"
#include "common/ci_path.h"
#include "common/fnv.h"
#include "common/os_files.h"
#include "game/compat_112.h"
#include "game/data_tables.h"
#include "game/materials.h"
#include "game/table_check.h"

namespace entry_names {

namespace {

using table_check::Problems;
using table_check::Say;
using toml_file::S_Value;

const char *const NAMES_LOG = "Tables\\OpenHD2\\names.log";
constexpr int MAX_FILE_SIZE = 16 * 1024 * 1024;

// The kinds, by E_Kind. The numbers of names lie above those that the original's tables and mods without names have.
struct S_Kind {
    const char *what;                                   // what a message calls one
    const char *table;                                  // that defines them,
    const char *section;                                // in this one of its tables, null for every one,
    const char *key;                                    // by having this
    int first, limit;                                   // the numbers of names
    bool lasting;                                       // saved games, network games or models have the numbers
};
const S_Kind KINDS[KIND_COUNT] = {
    {"item", "items", "items", "record", 4096, MAX_ITEM_TYPES, true},
    {"sound", "sounds", nullptr, "name", 1024, 0x8000, false},
    {"effect", "particles", "effects", "name", 1000, 10000, false},
    {"vehicle effect", "car_effects", "effects", "name", 1000, 10000, false},
    {"material", "materials", "materials", "name", 128, MAX_MATERIALS, true},
};

const S_Kind *DefinedBy(const std::string &table, E_Kind &kind)
{
    for (int i = 0; i < KIND_COUNT; ++i) {
        if (table == KINDS[i].table) {
            kind = static_cast<E_Kind>(i);
            return &KINDS[i];
        }
    }
    return nullptr;
}

// Where the files have such numbers. In a path, * is any key, <> any key that is a number itself, [] any element of a list and
// [1] its second one. (A list at the end: all of its elements.)
struct S_Place {
    const char *table, *path;
    E_Kind kind;
};
const S_Place PLACES[] = {
    {"items", "items.*.ammo_item", ITEM},
    {"items", "items.*.headgear_item", ITEM},
    {"items", "items.*.shell_sound", SOUND},
    {"items", "items.*.armed_sound", SOUND},
    {"items", "items.*.*.shot_sound", SOUND},
    {"items", "items.*.*.last_shot_sound", SOUND},
    {"items", "items.*.*.reload_sound", SOUND},
    {"items", "items.*.*.bolt_sound", SOUND},
    {"items", "items.*.*.explosion_sound", SOUND},
    {"items", "items.*.*.effect", EFFECT},
    {"items", "items.*.*.explosion_effect", EFFECT},
    {"items", "items.<>", ITEM},
    {"sounds", "*.<>", SOUND},
    {"particles", "effects.*.like", EFFECT},
    {"particles", "effects.<>", EFFECT},
    {"car_effects", "effects.*.like", CAR_EFFECT},
    {"car_effects", "effects.<>", CAR_EFFECT},
    {"materials", "materials.*.footstep_sound", SOUND},
    {"materials", "materials.*.dog_footstep_sound", SOUND},
    {"materials", "materials.*.hit_sound", SOUND},
    {"materials", "materials.*.alternate_hit_sound", SOUND},
    {"materials", "materials.*.hit_effect", EFFECT},
    {"materials", "materials.*.explosion_effect", EFFECT},
    {"materials", "materials.*.car_dust_effect", CAR_EFFECT},
    {"materials", "materials.*.car_skid_effect", CAR_EFFECT},
    {"materials", "materials.*.car_contact_effect", CAR_EFFECT},
    {"materials", "materials.<>", MATERIAL},
    {"effects", "effects.*", EFFECT},
    {"effects", "smoke.<>", EFFECT},
    {"tyres", "types.*.surfaces.<>", MATERIAL},
    {"vehicle_types", "types.*.exhaust.effect", CAR_EFFECT},
    {"vehicle_types", "defaults.types.exhaust.effect", CAR_EFFECT},
    {"vehicle_types", "damage.*.engine.smoke_effect", CAR_EFFECT},
    {"vehicle_types", "damage.*.engine.heavy_smoke_effect", CAR_EFFECT},
    {"vehicle_types", "defaults.damage.engine.smoke_effect", CAR_EFFECT},
    {"vehicle_types", "defaults.damage.engine.heavy_smoke_effect", CAR_EFFECT},
    {"campaigns", "campaigns.*.missions.*.kits.[].[1]", ITEM},
    {"campaigns", "campaigns.*.missions.*.kits.[].[2]", ITEM},
    {"campaigns", "campaigns.*.missions.*.items.<>", ITEM},
    {"campaigns", "campaigns.*.missions.*.required.<>", ITEM},
    {"loadouts", "presets.*.head", ITEM},
    {"loadouts", "presets.*.uniform", ITEM},
    {"loadouts", "presets.*.hands", ITEM},
    {"loadouts", "presets.*.long_gun", ITEM},
    {"loadouts", "presets.*.backpack", ITEM},
    {"loadouts", "presets.*.belt.[].[0]", ITEM},
    {"loadouts", "presets.*.pack.[].[0]", ITEM},
    {"fpv_animations", "items.*.like", ITEM},
    {"fpv_animations", "items.<>", ITEM},
    {"maps", "*.*.objectives.[].vip_uniform", ITEM},
    {"maps", "*.*.items.<>", ITEM},
    {"maps", "every_map.items.<>", ITEM},
    {"supplies", "sounds.*", SOUND},
    {"fire_support", "planes.*.sound", SOUND},
    {"music", "tracks.*", SOUND},
};

bool LooksLikeName(const std::string &text) { return text.find(':') != std::string::npos; }

// "my_mod:rifle", both parts as a mod's id (mods.h).
bool IsName(const std::string &text)
{
    const size_t colon = text.find(':');
    return colon != std::string::npos && colon > 0 && colon + 1 < text.size() && text.size() <= 100 &&
           std::all_of(text.begin(), text.end(), [&](const char &c) {
               return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.' ||
                      static_cast<size_t>(&c - text.data()) == colon;
           });
}

std::string ModOf(const std::string &name) { return name.substr(0, name.find(':')); }

bool IsNumberOf(const S_Kind &kind, const S_Value &value)
{
    return value.kind == toml_file::INTEGER && value.integer >= 0 && value.integer < kind.limit;
}

// The `number` of an entry; -1: none that it can have.
int OwnNumber(const S_Kind &kind, const S_Value &entry)
{
    const S_Value *number = entry.Find("number");
    return number && IsNumberOf(kind, *number) ? static_cast<int>(number->integer) : -1;
}

// --- the names that the files define ----------------------------------------------------------------

struct S_Names {
    std::map<std::string, int> numbers[KIND_COUNT];
    std::map<int, std::string> names[KIND_COUNT];
    std::set<std::string> mods;                         // whose names there are
    Problems problems[KIND_COUNT];
};

struct S_Defined {
    int number = -1;                                    // its own
    std::string place;                                  // the file and line
};

void AddDefinitions(const S_Kind &kind, const S_Value &layer, std::map<std::string, S_Defined> &defined, std::set<int> &taken)
{
    for (const toml_file::S_Entry &section : layer.entries) {
        if (kind.section && section.key != kind.section)
            continue;
        for (const toml_file::S_Entry &entry : section.value.entries) {
            if (!LooksLikeName(entry.key)) {
                // (Without the key it changes one that is there, maybe that of a name.)
                const int number = table_check::EntryNumber(entry.key, kind.limit);
                if (number >= 0 && entry.value.Find(kind.key))
                    taken.insert(number);
                continue;
            }
            const int number = OwnNumber(kind, entry.value);
            if (!IsName(entry.key) || (!entry.value.Find(kind.key) && number < 0))
                continue;
            S_Defined &one = defined[entry.key];
            one.place = entry.value.Place();
            if (number >= 0)                            // (the higher file's)
                one.number = number;
        }
    }
}

void Number(const S_Kind &kind, const std::map<std::string, S_Defined> &defined, std::set<int> taken,
            std::map<std::string, int> &numbers, std::map<int, std::string> &names, Problems &problems)
{
    for (const auto &one : defined) {
        if (one.second.number >= 0) {
            numbers[one.first] = one.second.number;
            names.emplace(one.second.number, one.first);
            taken.insert(one.second.number);
        }
    }
    const int count = kind.limit - kind.first;
    for (const auto &one : defined) {
        if (one.second.number >= 0)
            continue;
        C_Fnv sum;
        sum.Add(one.first.data(), one.first.size());
        const int wanted = static_cast<int>(sum.Get() % static_cast<uint32_t>(count));
        int step = 0;
        while (step < count && taken.count(kind.first + (wanted + step) % count))
            ++step;
        const std::string name = std::string(kind.what) + " \"" + one.first + "\"";
        if (step == count) {
            problems.push_back(one.second.place + ": the " + name + " is left out: there are no numbers left");
            continue;
        }
        const int number = kind.first + (wanted + step) % count;
        if (step && kind.lasting) {
            const auto other = names.find(kind.first + wanted);
            problems.push_back(one.second.place + ": the " + name + " has the number " + std::to_string(number) + ", because " +
                               std::to_string(kind.first + wanted) + " is " +
                               (other != names.end() ? "that of \"" + other->second + "\"" : std::string("taken")) +
                               ". It changes when that one is gone: give one of them a \"number\", or another name");
        }
        numbers[one.first] = number;
        names.emplace(number, one.first);
        taken.insert(number);
    }
}

// The list for those who need the numbers: a mission's script, a model's material, a console.
void WriteList(const S_Names &names)
{
    if (names.mods.empty()) {
        if (FileExists(NAMES_LOG))
            DeleteFileAt(NAMES_LOG);                    // (of an earlier start)
        return;
    }
    MakeDirectory("Tables");
    MakeDirectory("Tables\\OpenHD2");
    FILE *file = std::fopen(ci_path::Resolve(NAMES_LOG).c_str(), "w");
    if (!file)
        return;
    std::fprintf(file, "The numbers of the names in the mods' tables (docs/Data_Tables.md)\n");
    for (int kind = 0; kind < KIND_COUNT; ++kind) {
        if (!names.numbers[kind].empty())
            std::fprintf(file, "\n%ss\n", KINDS[kind].what);
        for (const auto &one : names.numbers[kind])
            std::fprintf(file, "%6d  %s\n", one.second, one.first.c_str());
    }
    std::fclose(file);
}

std::unique_ptr<const S_Names> &Place()
{
    static std::unique_ptr<const S_Names> names;
    return names;
}

const S_Names &Names()
{
    if (Place())
        return *Place();
    auto names = std::make_unique<S_Names>();
    for (int i = 0; !HD2_COMPAT_112 && i < KIND_COUNT; ++i) {
        const S_Kind &kind = KINDS[i];
        std::map<std::string, S_Defined> defined;
        std::set<int> taken;
        // (A file that is no TOML is said when its table is read.)
        const auto add = [&](const std::string &text, const std::string &file) {
            S_Value layer;
            std::string error;
            if (toml_file::Parse(text, file, layer, error))
                AddDefinitions(kind, layer, defined, taken);
        };
        add(data_tables::BuiltIn(kind.table), kind.table);
        const std::string path = std::string("Tables\\OpenHD2\\") + kind.table + ".toml";
        const std::vector<S_FileCopy> copies = ReadFileCopies(path.c_str(), MAX_FILE_SIZE);
        for (auto copy = copies.rbegin(); copy != copies.rend(); ++copy)
            add(copy->content, data_tables::FileText(path, *copy));
        Number(kind, defined, std::move(taken), names->numbers[i], names->names[i], names->problems[i]);
        for (const auto &one : defined)
            names->mods.insert(ModOf(one.first));
    }
    WriteList(*names);
    Place() = std::move(names);
    return *Place();
}

// --- the places in a file ---------------------------------------------------------------------------

std::vector<std::string> Parts(const std::string &path)
{
    std::vector<std::string> parts;
    for (size_t at = 0; at <= path.size();) {
        const size_t dot = std::min(path.find('.', at), path.size());
        parts.push_back(path.substr(at, dot - at));
        at = dot + 1;
    }
    return parts;
}

const char *const NAME_RULE = "is no name: that is the mod's id and one of its own, as \"my_mod:rifle\", in small letters, digits, _, - and .";

// Puts the numbers into one kind of places.
class C_Placer {
public:
    C_Placer(const S_Place &place, Problems &problems) : m_place(place), m_parts(Parts(place.path)), m_problems(problems) {}

    // `value`, called `name`, is what the parts before `at` lead to. False: it is to be left out.
    bool Go(S_Value &value, const std::string &name, size_t at)
    {
        if (at == m_parts.size())
            return Put(value, name);
        const std::string &part = m_parts[at];
        if (part == "<>") {
            ChangeKeys(value, name);
        } else if (part[0] == '[') {
            for (size_t i = 0; value.kind == toml_file::ARRAY && i < value.elements.size(); ++i) {
                if (part == "[]" || part == "[" + std::to_string(i) + "]")
                    Go(value.elements[i], name + "[" + std::to_string(i) + "]", at + 1);
            }
        } else if (value.kind == toml_file::TABLE) {
            table_check::Keep(value, [&](const std::string &key, S_Value &entry) {
                return (part != "*" && part != key) || Go(entry, Join(name, key), at + 1);
            });
        }
        return true;
    }

private:
    static std::string Join(const std::string &name, const std::string &key)
    {
        const std::string part = LooksLikeName(key) ? "\"" + key + "\"" : key;
        return name.empty() ? part : name + "." + part;
    }

    bool Put(S_Value &value, const std::string &name)
    {
        // (One in a list stays, and the table's own check says that it is no number.)
        for (S_Value &element : value.elements)
            Put(element, name);
        if (value.kind != toml_file::TEXT || !LooksLikeName(value.text))
            return true;
        const int number = Find(m_place.kind, value.text);
        if (number < 0) {
            const char *const what = KINDS[m_place.kind].what;
            Say(m_problems, value, name, "has \"" + value.text + "\", which " +
                (IsName(value.text) ? std::string("is no ") + what + " of any mod that is there" : std::string(NAME_RULE)));
            return false;
        }
        value.kind = toml_file::INTEGER;
        value.integer = number;
        value.number = number;
        value.text.clear();
        return true;
    }

    void ChangeKeys(S_Value &table, const std::string &name)
    {
        const S_Kind &kind = KINDS[m_place.kind];
        const bool defines = std::string(kind.table) == m_place.table;
        std::vector<toml_file::S_Entry> entries;
        entries.swap(table.entries);
        for (toml_file::S_Entry &entry : entries) {
            if (LooksLikeName(entry.key)) {
                const std::string full = Join(name, entry.key);
                const int number = Find(m_place.kind, entry.key);
                if (number < 0) {
                    if (!IsName(entry.key))
                        Say(m_problems, entry.value, full, NAME_RULE);
                    else if (Names().mods.count(ModOf(entry.key)))
                        Say(m_problems, entry.value, full, std::string("is no ") + kind.what + " of any mod that is there" +
                            (defines ? std::string(", and has no \"") + kind.key + "\" to be a new one" : std::string()));
                    // (Else it is for a mod that is not there.)
                    continue;
                }
                if (defines) {
                    table_check::Keep(entry.value, [&](const std::string &key, S_Value &value) {
                        if (key == "number")
                            table_check::IsRight(IsNumberOf(kind, value), value, full + ".number",
                                                 "a whole number from 0 to " + std::to_string(kind.limit - 1), m_problems);
                        return key != "number";
                    });
                }
                entry.key = std::to_string(number);
            }
            // (By its name and by its number in one file: one entry.)
            S_Value *const same = table.Find(entry.key);
            if (same && same->kind == toml_file::TABLE && entry.value.kind == toml_file::TABLE)
                toml_file::Merge(*same, std::move(entry.value));
            else if (same)
                *same = std::move(entry.value);
            else
                table.entries.push_back(std::move(entry));
        }
    }

    const S_Place &m_place;
    const std::vector<std::string> m_parts;
    Problems &m_problems;
};

}  // namespace

void ToNumbers(const std::string &table, S_Value &layer, std::vector<std::string> &problems)
{
    for (const S_Place &place : PLACES) {
        if (table == place.table)
            C_Placer(place, problems).Go(layer, "", 0);
    }
}

S_KindText Describe(E_Kind kind)
{
    static const char *const NAMES[] = {"item", "sound", "effect", "car_effect", "material"};
    static_assert(sizeof NAMES / sizeof *NAMES == KIND_COUNT);
    const S_Kind &about = KINDS[kind];
    return {NAMES[kind], about.table, about.section, about.key, about.first, about.limit};
}

E_Kind KindAt(const std::string &table, const std::string &path, bool keys)
{
    const std::vector<std::string> wanted = Parts(path);
    for (const S_Place &place : PLACES) {
        const std::vector<std::string> parts = Parts(place.path);
        if (table != place.table || parts.size() != wanted.size() || keys != (parts.back() == "<>"))
            continue;
        if (std::equal(parts.begin(), parts.end(), wanted.begin(),
                       [](const std::string &part, const std::string &one) { return part == "*" || part == "<>" || part == one; }))
            return place.kind;
    }
    return KIND_COUNT;
}

void AddProblems(const std::string &table, std::vector<std::string> &problems)
{
    E_Kind kind;
    if (DefinedBy(table, kind)) {
        const Problems &found = Names().problems[kind];
        problems.insert(problems.end(), found.begin(), found.end());
    }
}

int Find(E_Kind kind, const std::string &name)
{
    const std::map<std::string, int> &numbers = Names().numbers[kind];
    const auto found = numbers.find(name);
    return found == numbers.end() ? -1 : found->second;
}

std::string KeyText(const std::string &table, const std::string &key)
{
    E_Kind kind;
    if (!DefinedBy(table, kind))
        return key;
    const auto name = Names().names[kind].find(table_check::EntryNumber(key, KINDS[kind].limit));
    return name == Names().names[kind].end() ? key : name->second;
}

std::string InWords(const std::string &problem)
{
    // The words before a number that say what it is one of.
    const bool cars = problem.find("car_effects.toml") != std::string::npos, sounds = problem.find("sounds.toml") != std::string::npos;
    const auto kindOf = [&](const std::string &word) {
        return word == "items" || word == "required" ? ITEM : word == "materials" || word == "surfaces" ? MATERIAL :
               word == "effects" ? (cars ? CAR_EFFECT : EFFECT) : word == "smoke" ? EFFECT : sounds ? SOUND : KIND_COUNT;
    };
    const auto isDigit = [&](size_t at) { return at < problem.size() && problem[at] >= '0' && problem[at] <= '9'; };
    const auto isWord = [&](size_t at) { return (problem[at] >= 'a' && problem[at] <= 'z') || problem[at] == '_'; };
    std::string text;
    for (size_t at = 0; at < problem.size();) {
        size_t end = at;
        if (at > 0 && problem[at - 1] == '.' && isDigit(at)) {
            while (isDigit(end))
                ++end;
            size_t word = at - 1;
            while (word > 0 && isWord(word - 1))
                --word;
            const E_Kind kind = kindOf(problem.substr(word, at - 1 - word));
            const int number = table_check::EntryNumber(problem.substr(at, end - at), 0x8000);
            const std::map<int, std::string> *names = kind == KIND_COUNT ? nullptr : &Names().names[kind];
            if (names && names->count(number)) {
                text += "\"" + names->at(number) + "\"";
                at = end;
                continue;
            }
        }
        end = std::max(end, at + 1);
        text.append(problem, at, end - at);
        at = end;
    }
    return text;
}

void Forget() { Place().reset(); }

}  // namespace entry_names
