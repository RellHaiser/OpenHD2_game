// The game's folder and the disk (see game_folder.h).
#include "game_folder.h"

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>

#ifdef _WIN32
#include <windows.h>
#endif

#include "common/archive_files.h"
#include "game/data_archives.h"
#include "ls3d/rw_data.h"

namespace {

const fs::path g_started = fs::current_path();
fs::path g_game;

constexpr int LARGEST_TABLE = 64 * 1024 * 1024;
constexpr size_t DOG_TABLE = 23 * 0x18;                 // the size of dog_anim.sav: a table of the animations by any other name
constexpr int CAMPAIGN_FILES = 10;                      // more than any mod has

void SetVariable(const char *name, const std::string &value)
{
#ifdef _WIN32
    _putenv_s(name, value.c_str());
#else
    setenv(name, value.c_str(), 1);
#endif
}

bool IsGame(const fs::path &folder)
{
    return std::any_of(std::begin(DATA_ARCHIVES), std::end(DATA_ARCHIVES), [&folder](const S_DataArchive &archive) {
               return *archive.name && !FindInside(folder, archive.name).empty();
           }) || !FindInside(folder, "Tables\\items.sav").empty();
}

fs::path ProgramFolder()
{
#ifdef _WIN32
    char *path = nullptr;
    return _get_pgmptr(&path) == 0 && path ? fs::path(path).parent_path() : fs::path();
#elif defined(__linux__)
    std::error_code error;
    return fs::read_symlink("/proc/self/exe", error).parent_path();
#else
    return {};                                          // (started in the game's folder, as its programs are)
#endif
}

struct S_Release {
    void operator()(C_DtaArchive *archive) const { archive->Release(); }
};
using Archive = std::unique_ptr<C_DtaArchive, S_Release>;

// The key that fits the header: none, as mods have it, or one of the game's archives'.
bool FindKey(const std::string &data, uint32_t &low, uint32_t &high)
{
    constexpr size_t FIELDS = 4, ENTRY = 0x1C;
    if (data.size() < 0x18 || (data.compare(0, 4, "ISD0") != 0 && data.compare(0, 4, "ISD1") != 0))
        return false;
    std::vector<std::pair<uint32_t, uint32_t>> keys = {{0, 0}};
    for (const S_DataArchive &archive : DATA_ARCHIVES)
        keys.push_back({archive.low, archive.high});
    for (const auto &key : keys) {
        // (Byte i of the fields goes with byte i of the key, and again from the eighth on.)
        const uint64_t count = Get<uint32_t>(data, FIELDS) ^ key.first, at = Get<uint32_t>(data, FIELDS + 4) ^ key.second,
                       size = Get<uint32_t>(data, FIELDS + 8) ^ key.first;
        if (size == count * ENTRY && at >= 0x14 && at + size <= data.size()) {
            low = key.first;
            high = key.second;
            return true;
        }
    }
    return false;
}

Tables ReadArchive(const fs::path &path)
{
    // (rw_data's first archive brings the mods: none are wanted here.)
    SetVariable("RW_DATA_MOD_PROFILE", "vanilla");
    uint32_t low = 0, high = 0;
    if (!FindKey(ReadDiskFile(path), low, high))
        throw S_Stop{path.string() + " is no archive that hd2mod can read: it has another key than mods and the game's archives have"};
    const Archive archive(dtaCreate(path.string().c_str()));
    if (!archive || !archive->SetKey(low, high))
        throw S_Stop{path.string() + " could not be read"};
    Tables tables;
    for (const S_Converter &converter : Converters()) {
        for (const std::string &place : PlacesOf(converter)) {
            const std::string name = LowerName(place.substr(place.rfind('\\') + 1));
            for (S_FileCopy &copy : ReadFileCopies(place.c_str(), LARGEST_TABLE)) {
                if (copy.source == FILE_IN_ARCHIVE)
                    tables[converter.table].insert({name, std::move(copy.content)});
            }
        }
    }
    return tables;
}

}  // namespace

// --- the disk --------------------------------------------------------------------------------------------------------

std::string LowerName(std::string name)
{
    for (char &c : name)
        c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
    return name;
}

std::string Utf8(const std::string &text)
{
#ifdef _WIN32
    // (What already is UTF-8 stays: the tables' own texts.)
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0) > 0 || text.empty())
        return text;
    std::wstring wide(text.size(), L'\0');
    wide.resize(static_cast<size_t>(MultiByteToWideChar(CP_ACP, 0, text.data(), static_cast<int>(text.size()), &wide[0], static_cast<int>(wide.size()))));
    std::string utf8(wide.size() * 3, '\0');
    utf8.resize(static_cast<size_t>(WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), &utf8[0], static_cast<int>(utf8.size()),
                                                        nullptr, nullptr)));
    return utf8;
#else
    return text;
#endif
}

void Say(const char *format, ...)
{
    va_list arguments, again;
    va_start(arguments, format);
    va_copy(again, arguments);
    std::string text(static_cast<size_t>(std::vsnprintf(nullptr, 0, format, arguments)) + 1, '\0');
    std::vsnprintf(&text[0], text.size(), format, again);
    va_end(again);
    va_end(arguments);
    text.pop_back();
    for (size_t at = 0; at < text.size();) {
        const size_t end = std::min(text.find('\n', at), text.size() - 1) + 1;
        std::fputs(Utf8(text.substr(at, end - at)).c_str(), stdout);
        at = end;
    }
}

bool SameName(const std::string &name, const std::string &other) { return LowerName(name) == LowerName(other); }

fs::path Absolute(const std::string &path) { return (g_started / path).lexically_normal(); }

fs::path FindInside(const fs::path &folder, const std::string &inside)
{
    fs::path found = folder;
    for (size_t at = 0; at != std::string::npos;) {
        const size_t end = inside.find('\\', at);
        const std::string name = inside.substr(at, end == std::string::npos ? end : end - at);
        at = end == std::string::npos ? end : end + 1;
        std::error_code error;
        if (fs::exists(found / name, error)) {
            found /= name;
            continue;
        }
#ifdef _WIN32
        return {};
#else
        const auto entries = ListFolder(found);
        const auto entry = std::find_if(entries.begin(), entries.end(), [&name](const fs::directory_entry &one) {
            return SameName(one.path().filename().string(), name);
        });
        if (entry == entries.end())
            return {};
        found = entry->path();
#endif
    }
    return found;
}

std::string ReadDiskFile(const fs::path &path)
{
    std::ifstream file(path, std::ios::binary);
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (!file.is_open() || file.bad())
        throw S_Stop{path.string() + " cannot be read"};
    return content;
}

void WriteDiskFile(const fs::path &path, const std::string &content)
{
    std::error_code error;
    if (path.has_parent_path())
        fs::create_directories(path.parent_path(), error);
    std::ofstream file(path, std::ios::binary);
    file.write(content.data(), static_cast<std::streamsize>(content.size()));
    file.close();
    if (!file)
        throw S_Stop{path.string() + " cannot be written"};
}

std::vector<fs::directory_entry> ListFolder(const fs::path &folder)
{
    std::vector<fs::directory_entry> entries;
    std::error_code error;
    for (const fs::directory_entry &entry : fs::directory_iterator(folder, error)) {
        if (entry.path().filename().string()[0] != '.')
            entries.push_back(entry);
    }
    std::sort(entries.begin(), entries.end(), [](const fs::directory_entry &a, const fs::directory_entry &b) {
        return LowerName(a.path().filename().string()) < LowerName(b.path().filename().string());
    });
    return entries;
}

// --- the game --------------------------------------------------------------------------------------------------------

bool FindGame(const std::string &wanted)
{
    if (!wanted.empty()) {
        g_game = Absolute(wanted);
        if (!IsGame(g_game))
            throw S_Stop{g_game.string() + " is not the game's folder: it has none of the game's archives"};
    } else {
        for (const fs::path &folder : {ProgramFolder(), g_started}) {
            if (g_game.empty() && !folder.empty() && IsGame(folder))
                g_game = folder;
        }
    }
    if (g_game.empty())
        return false;
    // (rw_data looks beside the program otherwise.)
    if (!std::getenv("RW_DATA_MODS_DIR"))
        SetVariable("RW_DATA_MODS_DIR", ModsFolder().string());
    return true;
}

const fs::path &GameFolder() { return g_game; }

fs::path ModsFolder()
{
    const char *const folder = std::getenv("RW_DATA_MODS_DIR");
    if (folder && *folder)
        return Absolute(folder);
    if (g_game.empty())
        return {};
    const fs::path found = FindInside(g_game, "Mods");
    return found.empty() ? g_game / "Mods" : found;
}

void MountGame(bool withMods, const std::string &profile)
{
    if (!withMods || !profile.empty())
        SetVariable("RW_DATA_MOD_PROFILE", withMods ? profile : "vanilla");
    fs::current_path(g_game);
    bool language = false;
    const auto mount = [](const char *name, const S_DataArchive &key) {
        C_DtaArchive *const archive = dtaCreate(name);
        return archive && archive->SetKey(key.low, key.high);
    };
    for (int i = 0; i < DATA_ARCHIVE_COUNT; ++i) {
        const S_DataArchive &archive = DATA_ARCHIVES[i];
        if (i == DATA_ARCHIVE_LANGUAGE) {
            // (The game takes that of its language. Here it is the English one, which mods are made with, or else the first: each
            // has a sound table of its own, with the lengths of its spoken lines.)
            const bool english = !FindInside(g_game, DATA_ARCHIVES[i + 1].name).empty();
            for (const fs::directory_entry &entry : ListFolder(g_game)) {
                const std::string file = entry.path().filename().string(), name = LowerName(file);
                if (!english && !language && name.compare(0, 4, "lang") == 0 && SameName(entry.path().extension().string(), ".dta"))
                    language = mount(file.c_str(), archive);
            }
        } else if (i != DATA_ARCHIVE_LEFT_OUT && !(language && i == DATA_ARCHIVE_LANGUAGE + 1)) {
            mount(archive.name, archive);
        }
    }
}

fs::path FindMod(const std::string &name)
{
    std::error_code error;
    const fs::path here = Absolute(name);
    if (fs::exists(here, error))
        return here.has_filename() ? here : here.parent_path();
    const fs::path mods = ModsFolder();
    if (!mods.empty()) {
        for (const std::string &file : {name, name + ".dta"}) {
            const fs::path found = FindInside(mods, file);
            if (!found.empty())
                return found;
        }
    }
    throw S_Stop{"there is no " + here.string() + (mods.empty() ? "" : ", and no " + name + " in " + mods.string())};
}

// --- the original's tables ------------------------------------------------------------------------------------------

const std::vector<std::string> &PlacesOf(const S_Converter &converter)
{
    static const std::map<std::string, std::vector<std::string>> places = [] {
        std::map<std::string, std::vector<std::string>> made;
        for (const S_Converter &one : Converters()) {
            made[one.table].assign(one.files.begin(), one.files.end());
            for (int i = 0; std::string(one.table) == "campaigns" && i < CAMPAIGN_FILES; ++i)
                made[one.table].push_back("GameData\\Gamedata0" + std::to_string(i) + ".gdt");
        }
        return made;
    }();
    return places.at(converter.table);
}

S_Source ReadSource(const fs::path &path, const std::string &table)
{
    S_Source source;
    std::error_code error;
    const bool folder = fs::is_directory(path, error);
    if (!folder && SameName(path.extension().string(), ".dta")) {
        source.tables = ReadArchive(path);
        for (auto one = source.tables.begin(); one != source.tables.end();)
            one = table.empty() || table == one->first ? std::next(one) : source.tables.erase(one);
        return source;
    }
    std::string known;
    for (const S_Converter &converter : Converters()) {
        if (!table.empty() && table != converter.table)
            continue;
        for (const std::string &place : PlacesOf(converter)) {
            const std::string file = place.substr(place.rfind('\\') + 1), name = LowerName(file);
            if (folder) {
                fs::path found = FindInside(path, place);
                source.isMod = source.isMod || !found.empty();
                if (found.empty())
                    found = FindInside(path, file);
                if (!found.empty())
                    source.tables[converter.table].insert({name, ReadDiskFile(found)});
                continue;
            }
            // (A file by its name, or as the table that it is said to be.)
            known += (known.empty() ? "" : ", ") + file;
            if (SameName(path.filename().string(), file) || (!table.empty() && source.tables.empty()))
                source.tables[converter.table][name] = ReadDiskFile(path);
        }
    }
    if (!folder && source.tables.empty())
        throw S_Stop{path.filename().string() + " is not the name of a table (" + known + "): say which one it is, as with --table items"};
    const auto animations = source.tables.find("animations");
    if (!folder && animations != source.tables.end()) {
        const std::string content = animations->second.begin()->second;
        animations->second = {{content.size() == DOG_TABLE ? "dog_anim.sav" : "anim.sav", content}};
    }
    return source;
}

Files ReadGameTable(const S_Converter &converter, std::string &from)
{
    Files files;
    for (const std::string &place : PlacesOf(converter)) {
        const std::vector<S_FileCopy> copies = ReadFileCopies(place.c_str(), LARGEST_TABLE);
        // (A loose file can be a mod's from before there was a Mods folder: the archives' counts.)
        auto copy = std::find_if(copies.begin(), copies.end(), [](const S_FileCopy &one) { return one.source == FILE_IN_ARCHIVE; });
        if (copy == copies.end())
            copy = copies.begin();
        if (copy == copies.end() || !files.insert({LowerName(place.substr(place.rfind('\\') + 1)), copy->content}).second)
            continue;
        const std::string where = copy->archive.empty() ? "the game's folder" : copy->archive;
        if (from.find(where) == std::string::npos)
            from += (from.empty() ? "" : ", ") + where;
    }
    return files;
}
