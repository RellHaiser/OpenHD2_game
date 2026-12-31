// The port's own tables (see data_tables.h).
#include "game/data_tables.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <utility>

#include "common/archive_files.h"
#include "common/ci_path.h"
#include "common/crt.h"
#include "common/os_files.h"
#include "game/compat_112.h"
#include "game/entry_names.h"
#include "game/table_check.h"
#include "ls3d/igraph.h"                                // dbgPrintf
#include "ls3d/rw_data.h"

namespace data_tables {

S_Listener *g_listener;

namespace {

const char *const FOLDER = "Tables\\OpenHD2";
const char *const RESTORE = "restore";
const char *const ERRORS_LOG = "Tables\\OpenHD2\\errors.log";
constexpr int SEEK_FROM_START = 0;
constexpr int SEEK_FROM_END = 2;
// More than any table has.
constexpr int MAX_FILE_SIZE = 16 * 1024 * 1024;

std::vector<std::string> g_said, g_saidInWords;         // Report's, with the numbers and with the names
bool g_logStarted;

// Leaves only what can be a mark: true, and tables of such.
bool CheckMarks(toml_file::S_Value &marks, const std::string &name, std::vector<std::string> &problems)
{
    if (marks.kind != toml_file::TABLE)
        return table_check::IsRight(marks.kind == toml_file::FLAG && marks.flag, marks, name,
                                    "true, or a table of what is to be as it is without the lower files", problems);
    table_check::Keep(marks, [&](const std::string &key, toml_file::S_Value &mark) { return CheckMarks(mark, name + "." + key, problems); });
    return true;
}

// Takes the file's marks out of it.
toml_file::S_Value TakeMarks(const char *table, toml_file::S_Value &layer, std::vector<std::string> &problems)
{
    toml_file::S_Value marks;
    table_check::Keep(layer, [&](const std::string &key, toml_file::S_Value &value) {
        if (key != RESTORE)
            return true;
        if (CheckMarks(value, RESTORE, problems)) {
            entry_names::ToNumbers(table, value, problems);
            marks = std::move(value);
        }
        return false;
    });
    return marks;
}

// A file's values, checked; none when it is no TOML file. `table`: whose names in it get their numbers, null for the built-in
// file, which has none. `marks`: what it has in `restore`.
toml_file::S_Value ReadLayer(const std::string &text, const std::string &file, const char *table, CheckFunction check,
                             std::vector<std::string> &problems, toml_file::S_Value &marks)
{
    toml_file::S_Value layer;
    std::string error;
    if (toml_file::Parse(text, file, layer, error)) {
        if (table) {
            marks = TakeMarks(table, layer, problems);
            entry_names::ToNumbers(table, layer, problems);
        }
        check(layer, problems);
    } else {
        problems.push_back(error + " (nothing of the file is used)");
    }
    return layer;
}

// The entry of `key`, or of the same in other letters: the names of files are the same in any (the holsters' models).
std::vector<toml_file::S_Entry>::iterator FindEntry(toml_file::S_Value &table, const std::string &key)
{
    const auto lower = [](std::string text) {
        for (char &c : text)
            c = c >= 'A' && c <= 'Z' ? static_cast<char>(c + 'a' - 'A') : c;
        return text;
    };
    const auto end = table.entries.end();
    const auto same = std::find_if(table.entries.begin(), end, [&key](const toml_file::S_Entry &entry) { return entry.key == key; });
    return same != end ? same : std::find_if(table.entries.begin(), end, [&](const toml_file::S_Entry &entry) { return lower(entry.key) == lower(key); });
}

// Takes what is marked out of the lower layers (`below`), and the tables that are empty then: an entry without a value would
// count as a new one. Left in `marks` are those that found something, the others are said in `idle`.
void Restore(toml_file::S_Value &below, toml_file::S_Value &marks, const std::string &name, std::vector<std::string> &idle)
{
    if (marks.kind == toml_file::FLAG) {                // (all of the file)
        below.entries.clear();
        return;
    }
    std::vector<toml_file::S_Entry> found;
    for (toml_file::S_Entry &mark : marks.entries) {
        const std::string full = name + "." + mark.key;
        const auto entry = FindEntry(below, mark.key);
        const bool whole = mark.value.kind == toml_file::FLAG;
        if (entry == below.entries.end() || (!whole && entry->value.kind != toml_file::TABLE)) {
            idle.push_back(entry_names::InWords(mark.value.Place() + ": " + full + ": no lower file changes this"));
            continue;
        }
        mark.key = entry->key;
        if (!whole)
            Restore(entry->value, mark.value, full, idle);
        if (whole || entry->value.entries.empty())
            below.entries.erase(entry);
        if (whole || !mark.value.entries.empty())
            found.push_back(std::move(mark));
    }
    marks.entries.swap(found);
}

bool IsNumber(const std::string &key) { return key.find_first_not_of("0123456789") == std::string::npos; }

// "296 to 330, 340" of the numbers' texts; "\"Harbour\", \"Old Town\"" of names.
std::string KeysText(const std::vector<std::string> &keys)
{
    if (!std::all_of(keys.begin(), keys.end(), IsNumber)) {
        std::string names;
        for (const std::string &key : keys)
            names += (names.empty() ? "\"" : ", \"") + key + "\"";
        return names;
    }
    std::vector<long> numbers;
    for (const std::string &key : keys)
        numbers.push_back(std::strtol(key.c_str(), nullptr, 10));
    std::sort(numbers.begin(), numbers.end());
    std::string text;
    for (size_t i = 0; i < numbers.size(); ++i) {
        const size_t first = i;
        while (i + 1 < numbers.size() && numbers[i + 1] == numbers[i] + 1)
            ++i;
        text += (text.empty() ? "" : ", ") + std::to_string(numbers[first]);
        if (i > first)
            text += (i == first + 1 ? ", " : " to ") + std::to_string(numbers[i]);
    }
    return text;
}

// Says which files' entries, by their keys, are not used for those of `file` in the section.
using ReplacedEntries = std::vector<std::pair<std::string, std::vector<std::string>>>;

void AddReplaced(ReplacedEntries &replaced, const toml_file::S_Value &from, const std::string &key)
{
    const std::string file = from.file ? *from.file : std::string();
    auto known = std::find_if(replaced.begin(), replaced.end(), [&file](const auto &r) { return r.first == file; });
    if (known == replaced.end())
        known = replaced.insert(replaced.end(), {file, {}});
    known->second.push_back(key);
}

void SayReplaced(const ReplacedEntries &replaced, const std::string &file, const char *section, std::vector<std::string> &problems)
{
    for (const auto &entries : replaced) {
        const bool numbers = std::all_of(entries.second.begin(), entries.second.end(), IsNumber);
        problems.push_back(file + ": " + section + " " + KeysText(entries.second) + ": " + entries.first +
                           " has others of the same " + (numbers ? "number" : "name") + ", which are not used");
    }
}

// Says which new single values of the lower layers `layer` has others for.
void CheckNewValues(const toml_file::S_Value &below, const toml_file::S_Value &layer, const std::string &file, const char *section,
                    const S_NewEntries &newEntries, std::vector<std::string> &problems)
{
    const toml_file::S_Value *lower = below.Find(section), *upper = layer.Find(section);
    if (!lower || !upper)
        return;
    ReplacedEntries replaced;
    for (const toml_file::S_Entry &entry : lower->entries) {
        const toml_file::S_Value *other = upper->Find(entry.key);
        if (other && !toml_file::Same(entry.value, *other) && newEntries.isNew(entry.key))
            AddReplaced(replaced, entry.value, entry.key);
    }
    SayReplaced(replaced, file, section, problems);
}

// Takes the new entries of the lower layers (`below`) out of a section that `layer` has as new ones too.
void ReplaceNewEntries(toml_file::S_Value &below, const toml_file::S_Value &layer, const char *table, const std::string &file,
                       const char *section, const char *key, std::vector<std::string> &problems)
{
    toml_file::S_Value *lower = below.Find(section);
    const toml_file::S_Value *upper = layer.Find(section);
    if (!lower || !upper)
        return;
    ReplacedEntries replaced;
    std::vector<toml_file::S_Entry> left;
    for (toml_file::S_Entry &entry : lower->entries) {
        const toml_file::S_Value *other = upper->Find(entry.key);
        const toml_file::S_Value *made = entry.value.Find(key), *present = entry.value.Find("present");
        const bool gone = present && !present->flag;
        if (!other || !other->Find(key) || (!made && !gone)) {
            left.push_back(std::move(entry));
            continue;
        }
        // (The same in both, as when one mod is made from the other, needs no word. Neither does one that the lower mod
        // had taken out.)
        if (gone || toml_file::Same(entry.value, *other))
            continue;
        AddReplaced(replaced, *made, entry_names::KeyText(table, entry.key));
    }
    lower->entries.swap(left);
    SayReplaced(replaced, file, section, problems);
}

}  // namespace

std::string FileText(const std::string &path, const S_FileCopy &copy)
{
    return copy.archive.empty() ? path : path + " in " + copy.archive;
}

bool ReadGameFile(const std::string &path, std::string &content)
{
    content.clear();
    const int file = dtaOpen(path.c_str(), 0);
    if (file < 0)
        return false;
    const int size = dtaSeek(file, 0, SEEK_FROM_END);
    dtaSeek(file, 0, SEEK_FROM_START);
    bool read = size >= 0 && size <= MAX_FILE_SIZE;
    if (read) {
        content.resize(static_cast<size_t>(size));
        read = size == 0 || dtaRead(file, &content[0], size) == size;
    }
    dtaClose(file);
    if (!read)
        content.clear();
    return read;
}

toml_file::S_Value Read(const char *name, CheckFunction check, std::vector<std::string> &problems, const S_NewEntries &newEntries)
{
    toml_file::S_Value none;
    toml_file::S_Value table = ReadLayer(BuiltIn(name), std::string("the built-in ") + name + ".toml", nullptr, check, problems, none);
    if (HD2_COMPAT_112)
        return table;
    const std::string path = std::string(FOLDER) + "\\" + name + ".toml";
    const std::vector<S_FileCopy> copies = ReadFileCopies(path.c_str(), MAX_FILE_SIZE);
    toml_file::S_Value changes;
    for (auto copy = copies.rbegin(); copy != copies.rend(); ++copy) {
        const std::string file = FileText(path, *copy);
        toml_file::S_Value marks;
        toml_file::S_Value layer = ReadLayer(copy->content, file, name, check, problems, marks);
        toml_file::RemoveSame(layer, table);
        std::vector<std::string> idle;
        Restore(changes, marks, RESTORE, idle);
        if (g_listener) {
            g_listener->OnFile(name, layer, marks);
            g_listener->OnIdleMarks(idle);
        }
        for (const char *section : newEntries.sections) {
            if (newEntries.key)
                ReplaceNewEntries(changes, layer, name, file, section, newEntries.key, problems);
            else if (copy->source != FILE_ON_DISK)
                CheckNewValues(changes, layer, file, section, newEntries, problems);
        }
        toml_file::Merge(changes, std::move(layer));
    }
    entry_names::AddProblems(name, problems);
    if (g_listener)
        g_listener->OnTable(name, changes);
    toml_file::Merge(table, std::move(changes));
    return table;
}

void Report(const std::vector<std::string> &found)
{
    // (Each once: the materials are read again for every mission.)
    std::vector<std::string> problems;
    for (const std::string &problem : found) {
        if (std::find(g_said.begin(), g_said.end(), problem) == g_said.end()) {
            g_said.push_back(problem);
            problems.push_back(entry_names::InWords(problem));
            g_saidInWords.push_back(problems.back());
        }
    }
    if (g_listener) {
        g_listener->OnProblems(problems);
        return;
    }
    if (problems.empty()) {
        if (!g_logStarted && FileExists(ERRORS_LOG))
            DeleteFileAt(ERRORS_LOG);                   // (of an earlier start)
        return;
    }
    MakeDirectory("Tables");                            // (not there when all is in archives)
    MakeDirectory(FOLDER);
    FILE *file = std::fopen(ci_path::Resolve(ERRORS_LOG).c_str(), g_logStarted ? "a" : "w");
    g_logStarted = true;
    for (const std::string &problem : problems) {
        dbgPrintf("Tables: %s", problem.c_str());
        if (file)
            std::fprintf(file, "%s\n", problem.c_str());
    }
    if (file)
        std::fclose(file);
}

const std::vector<std::string> &Reported() { return g_saidInWords; }

void ForgetReported()
{
    g_said.clear();
    g_saidInWords.clear();
    g_logStarted = false;
}

}  // namespace data_tables
