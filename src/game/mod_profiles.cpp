// Mod profiles (see mod_profiles.h). rw_data/src/dta_mods.cpp reads the same files.
#include "game/mod_profiles.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "common/archive_files.h"
#include "common/crt.h"
#include "common/os_files.h"
#include "common/win_shim.h"
#include "game/data_tables.h"

namespace mod_profiles {

const char *const DEFAULT = "default", *const VANILLA = "vanilla";

namespace {

const char *const VARIABLE = "RW_DATA_MOD_PROFILE";     // rw_data's, which counts before profile.txt
const char *const CURRENT_FILE = "profile.txt", *const FOLDER = "profiles";

bool SameName(const std::string &a, const std::string &b) { return _stricmp(a.c_str(), b.c_str()) == 0; }

bool IsBuiltIn(const std::string &name) { return SameName(name, DEFAULT) || SameName(name, VANILLA); }

std::string FileOf(const std::string &name) { return ModPath(std::string(FOLDER) + "/" + name + ".txt"); }

bool ReadText(const std::string &path, std::string &text)
{
    text.clear();
    FILE *const file = std::fopen(path.c_str(), "rb");
    if (!file)
        return false;
    char buffer[4096];
    for (size_t got; (got = std::fread(buffer, 1, sizeof(buffer), file)) > 0;)
        text.append(buffer, got);
    std::fclose(file);
    return true;
}

bool WriteText(const std::string &path, const std::string &text)
{
    FILE *const file = std::fopen(path.c_str(), "wb");
    if (!file)
        return false;
    const bool written = std::fwrite(text.data(), 1, text.size(), file) == text.size();
    return std::fclose(file) == 0 && written;
}

std::string Trim(const std::string &text)
{
    const char *const space = " \t\r\n\v\f";
    const size_t first = text.find_first_not_of(space);
    return first == std::string::npos ? std::string() : text.substr(first, text.find_last_not_of(space) - first + 1);
}

// Its spelling as in the list; empty when it is not there.
std::string Find(const std::string &name)
{
    for (const std::string &known : List()) {
        if (SameName(known, name))
            return known;
    }
    return std::string();
}

// The one asked for, there or not; empty: none.
std::string Wanted()
{
    if (IsForced())
        return std::getenv(VARIABLE);
    std::string text;
    ReadText(ModPath(CURRENT_FILE), text);
    for (size_t start = 0; start < text.size();) {
        const size_t end = std::min(text.find('\n', start), text.size());
        const std::string line = text.substr(start, end - start), name = Trim(line.substr(0, line.find('#')));
        if (!name.empty())
            return name;
        start = end + 1;
    }
    return std::string();
}

}  // namespace

std::string FromCommandLine(const std::string &commandLine)
{
    const std::string SWITCH = " -modprofile ";
    const size_t at = commandLine.find(SWITCH);
    if (at == std::string::npos)
        return std::string();
    const std::string rest = Trim(commandLine.substr(at + SWITCH.size()));
    return rest[0] == '"' ? Trim(rest.substr(1, rest.find('"', 1) - 1)) : rest.substr(0, rest.find_first_of(" \t"));
}

void UseCommandLine(const std::string &commandLine)
{
    const std::string name = FromCommandLine(commandLine);
    if (name.empty())
        return;
#ifdef _WIN32
    _putenv_s(VARIABLE, name.c_str());                  // (the process's too, which rw_data.dll asks)
#else
    setenv(VARIABLE, name.c_str(), 1);
#endif
}

std::vector<std::string> List()
{
    std::vector<std::string> names;
    _finddata_t data;
    const intptr_t handle = FileFindFirst(FileOf("*").c_str(), &data);
    if (handle != -1) {
        do {
            const std::string file = data.name;
            if ((data.attrib & _A_SUBDIR) || file.size() <= 4 || !SameName(file.substr(file.size() - 4), ".txt"))
                continue;
            const std::string name = file.substr(0, file.size() - 4);
            if (IsNameAllowed(name))
                names.push_back(name);
        } while (FileFindNext(handle, &data) != -1);
        FileFindClose(handle);
    }
    std::sort(names.begin(), names.end(),
              [](const std::string &a, const std::string &b) { return _stricmp(a.c_str(), b.c_str()) < 0; });
    names.insert(names.begin(), {DEFAULT, VANILLA});
    return names;
}

std::string Current()
{
    const std::string known = Find(Wanted());
    return known.empty() ? DEFAULT : known;
}

bool IsForced()
{
    const char *const name = std::getenv(VARIABLE);
    return name && *name;
}

bool IsNameAllowed(const std::string &name)
{
    return !name.empty() && name == Trim(name) && name[0] != '.' && name.back() != '.' &&
           name.find_first_of("/\\:*?\"<>|#") == std::string::npos && !IsBuiltIn(name) &&
           std::none_of(name.begin(), name.end(), [](char c) { return static_cast<unsigned char>(c) < ' '; });
}

bool Select(const std::string &name)
{
    const std::string known = Find(name);
    if (known.empty() || IsForced())
        return false;
    MakeModsFolder();
    return WriteText(ModPath(CURRENT_FILE), known + "\r\n");
}

E_Result Create(const std::string &name)
{
    if (!IsNameAllowed(name) || IsForced())
        return FAILED;
    if (!Find(name).empty())
        return EXISTS;
    // The current one's file, for its comments and settings; then the mods as they are now: load_order.txt does not name
    // all that are on.
    const std::string before = Current();
    const std::vector<S_ModFile> mods = FindModFiles();
    std::string text;
    if (!SameName(before, VANILLA))
        ReadText(SameName(before, DEFAULT) ? ModPath("load_order.txt") : FileOf(before), text);
    MakeModsFolder();
    MakeDirectory(ModPath(FOLDER).c_str());
    if (!WriteText(FileOf(name), text))
        return FAILED;
    if (Select(name) && (mods.empty() || SaveModOrder(mods)))
        return DONE;
    Select(before);
    DeleteFileAt(FileOf(name).c_str());
    return FAILED;
}

E_Result Rename(const std::string &from, const std::string &to)
{
    const std::string known = Find(from), other = Find(to), current = Current();
    if (known.empty() || IsBuiltIn(known) || !IsNameAllowed(to) || IsForced())
        return FAILED;
    if (!other.empty() && other != known)
        return EXISTS;
    if (known == to)
        return DONE;
    if (!RenameFile(FileOf(known).c_str(), FileOf(to).c_str()))
        return FAILED;
    if (current == known)
        Select(to);
    return DONE;
}

bool Delete(const std::string &name)
{
    const std::string known = Find(name);
    if (known.empty() || IsBuiltIn(known) || IsForced())
        return false;
    const bool current = Current() == known;
    if (!DeleteFileAt(FileOf(known).c_str()))
        return false;
    return !current || Select(DEFAULT);
}

bool MakeChangeable()
{
    const char *const SERVER = "server";
    if (!SameName(Current(), VANILLA))
        return true;
    return Find(SERVER).empty() ? Create(SERVER) == DONE : Select(SERVER);
}

void Report()
{
    const std::string name = CanListMods() ? Wanted() : std::string();
    if (!name.empty() && Find(name).empty())
        data_tables::Report({"There is no mod profile \"" + name + "\" (Mods\\profiles\\" + name + ".txt): Mods\\load_order.txt is used"});
}

}  // namespace mod_profiles
