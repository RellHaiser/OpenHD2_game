// hd2mod check and values: what the game would say of the mods, and what each of them changes.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>

#include "commands.h"
#include "common/archive_files.h"
#include "game/compat_112.h"
#include "game/entry_names.h"
#include "game/mods.h"
#include "game_folder.h"
#include "table_reading.h"

namespace {

using toml_file::S_Value;

const std::string TABLES = "Tables\\OpenHD2\\";

std::string Join(const std::vector<std::string> &texts)
{
    std::string joined;
    for (const std::string &text : texts)
        joined += (joined.empty() ? "" : ", ") + text;
    return joined;
}

// The text is about this mod: its file's name is in it, and not as a part of another one's.
bool Mentions(const std::string &text, const std::string &file)
{
    const auto isName = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-'; };
    const std::string in = LowerName(text), name = LowerName(file);
    for (size_t at = 0; (at = in.find(name, at)) != std::string::npos; ++at) {
        const size_t end = at + name.size();
        if ((at == 0 || !isName(in[at - 1])) && (end == in.size() || !isName(in[end])) && in.compare(end, 4, ".dta") != 0)
            return true;
    }
    return false;
}

// The mod that the command line names: by its file, with or without .dta, its id or its name.
const mods::S_Listed &FindListed(const std::vector<mods::S_Listed> &listed, const std::string &word)
{
    const std::string name = Absolute(word).filename().empty() ? Absolute(word).parent_path().filename().string() : Absolute(word).filename().string();
    for (const mods::S_Listed &mod : listed) {
        if (SameName(mod.file.file, name) || SameName(mod.file.file, name + ".dta") || (!mod.about.id.empty() && mod.about.id == word) ||
            (!mod.about.name.empty() && SameName(mod.about.name, word)))
            return mod;
    }
    throw S_Stop{"there is no mod " + word + " in " + ModsFolder().string() + ": put it there to check it with the others"};
}

// What rw_data wrote of the mods as it mounted them.
void ReadModsLog(S_TablesRead &read)
{
    std::error_code error;
    const fs::path path = ModsFolder() / "mods.log";
    const std::string log = fs::exists(path, error) ? ReadDiskFile(path) : std::string();
    for (size_t at = 0; at < log.size();) {
        const size_t end = std::min(log.find('\n', at), log.size());
        std::string line = log.substr(at, end - at);
        at = end + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.compare(0, 7, "ERROR: ") == 0)
            read.problems.insert(read.problems.begin(), line.substr(7));
        else if (line.compare(0, 6, "Not a ") == 0 || line.compare(0, 21, "Mod archive not used:") == 0)
            read.notes.push_back(line);
    }
}

// A table's file that nothing reads, because of its name or its folder.
void CheckPlace(const std::string &name, const std::string &where, Problems &problems)
{
    const std::string lower = LowerName(name), tables = LowerName(TABLES);
    const size_t inside = lower.find("\\" + tables);
    if (inside != std::string::npos || (lower.size() > 9 && lower.compare(lower.size() - 9, 9, "\\mod.toml") == 0)) {
        const std::string right = inside != std::string::npos ? name.substr(inside + 1) : "mod.toml";
        problems.push_back(name + where + ": nothing reads it there. It has to be " + right + ", right in the mod");
    } else if (lower.compare(0, tables.size(), tables) == 0 && lower.compare(tables.size(), 6, "texts\\") != 0) {
        const std::string table = lower.substr(tables.size(), lower.size() - tables.size() - 5);
        if (data_tables::BuiltIn(table).empty())
            problems.push_back(name + where + ": the game has no table of this name, so nothing reads it (docs/Data_Tables.md has the list)");
    }
}

void CheckPlaces(const std::vector<mods::S_Listed> &listed, S_TablesRead &read)
{
    for (const S_ArchiveFile &file : FindArchiveFiles("", ".toml")) {
        if (std::any_of(listed.begin(), listed.end(), [&file](const mods::S_Listed &mod) { return mod.file.mounted && mod.file.file == file.archive; }))
            CheckPlace(file.name, " in " + file.archive, read.problems);
    }
    const fs::path folder = FindInside(GameFolder(), "Tables\\OpenHD2");
    if (folder.empty())
        return;
    for (const fs::directory_entry &entry : ListFolder(folder)) {
        if (SameName(entry.path().extension().string(), ".toml"))
            CheckPlace(TABLES + entry.path().filename().string(), "", read.problems);
    }
}

// The original's tables that mods or the game's folder have whole: the first is used.
struct S_WholeTable {
    std::string place;
    std::vector<std::string> owners;                    // "" for the game's folder
};
std::vector<S_WholeTable> FindWholeTables()
{
    std::vector<S_WholeTable> tables;
    for (const S_Converter &converter : Converters()) {
        for (const std::string &place : PlacesOf(converter)) {
            S_WholeTable table{place, {}};
            for (const S_FileCopy &copy : ReadFileCopies(place.c_str(), 64 * 1024 * 1024)) {
                if (copy.source != FILE_IN_ARCHIVE)
                    table.owners.push_back(copy.archive);
            }
            if (std::any_of(table.owners.begin(), table.owners.end(), [](const std::string &owner) { return !owner.empty(); }))
                tables.push_back(std::move(table));
        }
    }
    return tables;
}

std::string OwnerText(const std::string &owner) { return owner.empty() ? "the game's folder" : owner; }

void Mount(const S_Options &options)
{
    if (!FindGame(options.game))
        throw S_Stop{"the game was not found: start hd2mod in its folder, or say where it is with --game FOLDER"};
    if (HD2_COMPAT_112)
        throw S_Stop{"this version of OpenHD2 does not read the mods' tables"};
    MountGame(true, options.profile);
}

// --- values ---------------------------------------------------------------------------------------------------------------

std::string ValueText(const S_Value &value)
{
    std::vector<std::string> parts;
    switch (value.kind) {
    case toml_file::TEXT: return Quoted(value.text);
    case toml_file::INTEGER: return std::to_string(value.integer);
    case toml_file::NUMBER: return DoubleText(value.number);
    case toml_file::FLAG: return FlagText(value.flag);
    case toml_file::ARRAY:
        for (const S_Value &element : value.elements)
            parts.push_back(ValueText(element));
        return "[" + Join(parts) + "]";
    case toml_file::TABLE:
        for (const toml_file::S_Entry &entry : value.entries)
            parts.push_back(TomlKey(entry.key) + " = " + ValueText(entry.value));
        return "{" + Join(parts) + "}";
    default: return "?";
    }
}

struct S_ValueList {
    const S_TableRead &table;
    S_Value builtIn;
    std::string filter;                                 // what the values' names begin with, in small letters
    std::string mod;                                    // only what this one has a value for

    size_t shown = 0;

    // "MyMod.dta, line 9"
    std::string Place(const S_Value &value) const
    {
        const std::string place = value.Place(), file = TABLES + table.table + ".toml", inside = file + " in ";
        return place.compare(0, inside.size(), inside) == 0 ? place.substr(inside.size())
               : place.compare(0, file.size(), file) == 0 ? "the game's folder" + place.substr(file.size()) : place;
    }

    static const S_Value *Find(const S_Value &tree, const std::vector<std::string> &path)
    {
        const S_Value *value = &tree;
        for (const std::string &key : path)
            value = value && value->kind == toml_file::TABLE ? value->Find(key) : nullptr;
        return value;
    }

    // 2 comes before 10; a word is no number.
    static long Number(const std::string &key)
    {
        return key.find_first_not_of("0123456789") == std::string::npos && key.size() < 10 ? std::strtol(key.c_str(), nullptr, 10) : -1;
    }

    // The mark by which a file takes back what the lower ones have there; null for none.
    static const S_Value *FindMark(const S_Value &restored, const std::vector<std::string> &path)
    {
        const S_Value *mark = &restored;
        for (auto key = path.begin(); key != path.end() && mark && mark->kind == toml_file::TABLE; ++key)
            mark = mark->Find(*key);
        return mark && mark->kind == toml_file::FLAG ? mark : nullptr;
    }

    // What the files change, also what is taken back.
    void ShowAll()
    {
        S_Value all;
        for (const S_FileRead &file : table.files)
            toml_file::Merge(all, S_Value(file.changes));
        std::vector<std::string> path;
        Show(all, path, "");
    }

    void Show(const S_Value &value, std::vector<std::string> &path, const std::string &name)
    {
        if (value.kind == toml_file::TABLE) {
            std::vector<const toml_file::S_Entry *> entries;
            for (const toml_file::S_Entry &entry : value.entries)
                entries.push_back(&entry);
            std::stable_sort(entries.begin(), entries.end(), [](const toml_file::S_Entry *a, const toml_file::S_Entry *b) {
                return Number(a->key) < Number(b->key);
            });
            for (const toml_file::S_Entry *entry : entries) {
                // (The entries of a section are what can have a name.)
                const std::string key = TomlKey(path.size() == 1 ? entry_names::KeyText(table.table, entry->key) : entry->key);
                path.push_back(entry->key);
                Show(entry->value, path, name.empty() ? key : name + "." + key);
                path.pop_back();
            }
            return;
        }
        const std::string lower = LowerName(name);
        const bool wanted = filter.empty() || lower == filter || lower.compare(0, filter.size() + 1, filter + ".") == 0;
        const S_Value *used = Find(table.changes, path), *mark = nullptr;
        for (auto file = table.files.rbegin(); !used && !mark && file != table.files.rend(); ++file)
            mark = FindMark(file->restored, path);
        if (!used && !mark)
            return;                                     // (of an entry that a higher mod has another of)
        std::vector<std::string> lines = {Place(used ? *used : *mark)};
        std::string text = "  " + name + (used ? " = " + ValueText(*used) : " is restored") + "    (" + lines[0] + ")\n";
        for (auto file = table.files.rbegin(); file != table.files.rend(); ++file) {
            const S_Value *other = Find(file->changes, path);
            if (!other || (used && other->file == used->file && other->line == used->line))
                continue;
            lines.push_back(Place(*other));
            text += "      not " + ValueText(*other) + "    (" + lines.back() + ")\n";
        }
        if (const S_Value *start = Find(builtIn, path))
            text += "      built in: " + ValueText(*start) + "\n";
        if (!wanted || (!mod.empty() && std::none_of(lines.begin(), lines.end(), [this](const std::string &line) { return Mentions(line, mod); })))
            return;
        if (shown++ == 0)
            Say("\n%s.toml\n", table.table.c_str());
        Say("%s", text.c_str());
    }
};

}  // namespace

int Check(const S_Options &options)
{
    if (options.words.size() > 1)
        throw S_Stop{"check which mod? One, or none for all of them: hd2mod check MyMod"};
    Mount(options);
    const std::vector<mods::S_Listed> listed = mods::List();
    const mods::S_Listed *mod = options.words.empty() ? nullptr : &FindListed(listed, options.words[0]);

    Say("The game: %s\n", GameFolder().string().c_str());
    std::string off;
    int number = 0;
    for (const mods::S_Listed &one : listed) {
        if (!one.file.mounted) {
            if (!one.file.failed)
                off += (off.empty() ? "" : ", ") + one.file.file;
            continue;
        }
        const std::string id = one.about.id.empty() ? "" : ", " + one.about.id + (one.about.version.empty() ? "" : " " + one.about.version);
        Say("%3d. %s%s\n", ++number, one.file.file.c_str(), id.c_str());
    }
    if (listed.empty())
        Say("There are no mods in %s.\n", ModsFolder().string().c_str());
    if (!off.empty())
        Say("Turned off, and not checked: %s\n", off.c_str());
    if (mod && !mod->file.mounted && !mod->file.failed)
        throw S_Stop{mod->file.file + " is turned off: turn it on in the game's Mods screen or in its list of mods to check it"};

    S_TablesRead read = ReadAllTables();
    ReadModsLog(read);
    CheckPlaces(listed, read);
    std::map<std::string, std::string> whole;           // of each mod
    for (const S_WholeTable &table : FindWholeTables()) {
        // (One of the game's folder goes before those of all mods, which has been said.)
        for (size_t i = 0; i < table.owners.size() && !table.owners[0].empty(); ++i) {
            std::string &tables = whole[table.owners[i]];
            tables += (tables.empty() ? "" : ", ") + table.place;
        }
    }
    for (const auto &one : whole)
        read.notes.push_back(one.first + " has whole tables, and each takes the place of every lower mod's: " + one.second +
                             ". hd2mod convert makes small files of them");
    if (mod) {
        for (Problems *texts : {&read.problems, &read.notes})
            texts->erase(std::remove_if(texts->begin(), texts->end(), [mod](const std::string &text) { return !Mentions(text, mod->file.file); }), texts->end());
    }
    const std::string of = mod ? " with " + mod->file.file : "";
    if (read.problems.empty())
        Say("\nNo problems%s.\n", of.c_str());
    else
        Say("\n%zu %s%s:\n", read.problems.size(), read.problems.size() == 1 ? "problem" : "problems", of.c_str());
    for (const std::string &problem : read.problems)
        Say("  %s\n", problem.c_str());
    if (!read.notes.empty())
        Say("\nFor your information:\n");
    for (const std::string &note : read.notes)
        Say("  %s\n", note.c_str());
    return read.problems.empty() ? 0 : 1;
}

int ShowValues(const S_Options &options)
{
    if (options.words.size() > 1)
        throw S_Stop{"values of what? A table, or a part of it: hd2mod values items.27"};
    Mount(options);
    const std::string mod = options.name.empty() ? "" : FindListed(mods::List(), options.name).file.file;
    // "items.27": the table's name, and what the values' names begin with, which can be the section's name or not.
    const std::string word = options.words.empty() ? "" : LowerName(options.words[0]);
    const size_t dot = word.find('.');
    const std::string wanted = word.substr(0, dot), filter = dot == std::string::npos ? "" : word.substr(dot + 1);

    const S_TablesRead read = ReadAllTables();
    if (word.empty() && mod.empty()) {
        for (const S_WholeTable &table : FindWholeTables()) {
            Say("%s: the whole table is that of %s\n", table.place.c_str(), OwnerText(table.owners[0]).c_str());
            for (size_t i = 1; i < table.owners.size(); ++i)
                Say("      not that of %s\n", OwnerText(table.owners[i]).c_str());
        }
    }
    size_t shown = 0;
    bool known = word.empty() || !data_tables::BuiltIn(wanted).empty();
    for (const S_TableRead &table : read.tables) {
        const std::string name = table.table.substr(table.table.rfind('\\') + 1);       // ("texts\english": also "english")
        if (!word.empty() && !SameName(table.table, wanted) && !SameName(name, wanted) && !(wanted == "texts" && name != table.table))
            continue;
        known = true;
        S_ValueList list{table, {}, filter, mod};
        std::string error;
        toml_file::Parse(data_tables::BuiltIn(table.table), table.table, list.builtIn, error);
        list.ShowAll();
        if (list.shown == 0 && !filter.empty()) {
            list.filter = wanted + "." + filter;
            list.ShowAll();
        }
        shown += list.shown;
    }
    if (!known)
        throw S_Stop{"the game has no table " + wanted + ", or no mod changes it"};
    if (shown)
        Say("\n%zu %s\n", shown, shown == 1 ? "value" : "values");
    else
        Say("No mod changes %s.\n", word.empty() ? "a value" : word.c_str());
    if (!read.problems.empty())
        Say("The mods have %zu %s: hd2mod check lists them.\n", read.problems.size(), read.problems.size() == 1 ? "problem" : "problems");
    return 0;
}
