// The mods in a saved game (game/saved_mods.h): written and read back in both kinds of saved game, in older and in damaged
// files, and compared with the mods in use.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "common/chunk.h"
#include "game/saved_mods.h"
#include "ls3d/rw_data.h"

namespace {

int g_checks, g_failures;

void Check(bool ok, const char *what, int line)
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::printf("FAIL line %d: %s\n", line, what);
    }
}
#define CHECK(condition) Check(condition, #condition, __LINE__)

std::map<std::string, std::string> g_files;
struct S_Open {
    std::string name;
    size_t at = 0;
    bool open = false;
};
S_Open g_open;                                          // (one at a time is enough)

}  // namespace

// The part of rw_data that C_chunk uses, in the memory.
int RW_DATA_CALL dtaOpen(const char *name, bool)
{
    if (g_open.open || g_files.find(name) == g_files.end())
        return DTA_INVALID_HANDLE;
    g_open = {name, 0, true};
    return 1;
}
int RW_DATA_CALL dtaOpenWrite(const char *name, int)
{
    g_files[name].clear();
    g_open = {name, 0, true};
    return 1;
}
int RW_DATA_CALL dtaRead(int, void *buffer, int size)
{
    const std::string &file = g_files[g_open.name];
    const size_t left = g_open.at < file.size() ? file.size() - g_open.at : 0;
    const size_t got = left < static_cast<size_t>(size) ? left : static_cast<size_t>(size);
    if (got > 0)
        std::memcpy(buffer, file.data() + g_open.at, got);
    g_open.at += got;
    return static_cast<int>(got);
}
int RW_DATA_CALL dtaWrite(int, const void *data, int size)
{
    std::string &file = g_files[g_open.name];
    if (file.size() < g_open.at + static_cast<size_t>(size))
        file.resize(g_open.at + static_cast<size_t>(size));
    std::memcpy(&file[g_open.at], data, static_cast<size_t>(size));
    g_open.at += static_cast<size_t>(size);
    return size;
}
int RW_DATA_CALL dtaSeek(int, int offset, int from)
{
    const long long base = from == 0 ? 0 : from == 1 ? static_cast<long long>(g_open.at) : static_cast<long long>(g_files[g_open.name].size());
    if (base + offset < 0)
        return -1;
    g_open.at = static_cast<size_t>(base + offset);
    return static_cast<int>(g_open.at);
}
bool RW_DATA_CALL dtaClose(int)
{
    g_open.open = false;
    return true;
}

namespace {

mods::S_Listed Listed(const char *file, bool mounted, const char *id = "", const char *version = "", const char *name = "")
{
    mods::S_Listed mod;
    mod.file.file = file;
    mod.file.enabled = mod.file.mounted = mounted;
    mod.about.id = id;
    mod.about.version = version;
    mod.about.name = name;
    return mod;
}

// A saved game as game_app.cpp writes it: a mission's (quick), or one between two missions.
void Save(const char *name, bool quick, const std::vector<saved_mods::S_Mod> &mods)
{
    C_chunk chunk;
    chunk.Open(name, true);
    if (quick) {
        chunk.Begin(0x4E8C);
        chunk.WriteChunk(0x0BB7, 12);
    }
    chunk.Begin(1000);
    chunk.WriteChunk(0x3E9, 5);
    chunk.Ascend();
    if (quick) {
        chunk.Begin(0x29A);
        chunk.WriteStringChunk(2000, "Africa1");
        chunk.Ascend();
    }
    saved_mods::Write(chunk, mods);
    if (quick)
        chunk.Ascend();
    chunk.Close();
}

void TestFile()
{
    const std::vector<mods::S_Listed> list = {Listed("Weapons.dta", true, "weapons", "3.0", "New W\xC3\xA4pons"), Listed("Off.dta", false, "off"),
                                              Listed("Folder", true)};
    const std::vector<saved_mods::S_Mod> used = saved_mods::InUse(list);
    CHECK(used.size() == 2 && used[0].file == "Weapons.dta" && used[1].file == "Folder");
    for (const bool quick : {true, false}) {
        Save("game.sav", quick, used);
        const std::vector<saved_mods::S_Mod> read = saved_mods::Read("game.sav");
        CHECK(!g_open.open);
        CHECK(read.size() == 2);
        if (read.size() == 2) {
            CHECK(read[0].file == "Weapons.dta" && read[0].id == "weapons" && read[0].version == "3.0" && read[0].name == "New W\xC3\xA4pons");
            CHECK(read[1].file == "Folder" && read[1].id.empty() && read[1].version.empty() && read[1].name.empty());
        }
        const std::string with = g_files["game.sav"];
        // Without mods the file is as it always was; with them, what was there before is still the same, but for the outer size.
        Save("plain.sav", quick, {});
        const std::string plain = g_files["plain.sav"];
        CHECK(saved_mods::Read("plain.sav").empty());
        CHECK(with.size() > plain.size() && with.compare(6, plain.size() - 6, plain, 6, std::string::npos) == 0);
        // Cut off anywhere, or with any byte of it changed: it ends, and gives no more than there was.
        for (size_t size = 0; size < with.size(); ++size) {
            g_files["cut.sav"] = with.substr(0, size);
            CHECK(saved_mods::Read("cut.sav").size() <= 2);
        }
        for (size_t at = 0; at < with.size(); ++at) {
            for (const char value : {'\0', '\1', '\x7F', '\xFF'}) {
                g_files["bad.sav"] = with;
                g_files["bad.sav"][at] = value;
                CHECK(saved_mods::Read("bad.sav").size() <= 256);
            }
        }
    }
    CHECK(saved_mods::Read("none.sav").empty());
}

void TestChanged()
{
    using namespace mod_comparison;
    const std::vector<saved_mods::S_Mod> saved = {{"A.dta", "a", "", "1"}, {"B.dta", "", "", ""}, {"C.dta", "c", "", "1"}};
    // As then; in another order, as a folder, under another file name with the same id, and with a new one besides.
    CHECK(saved_mods::FindChanged(saved, {Listed("A.dta", true, "a", "1"), Listed("B.dta", true), Listed("C.dta", true, "c", "1")}).empty());
    CHECK(saved_mods::FindChanged(saved, {Listed("New.dta", true), Listed("C-2.dta", true, "c", "1"), Listed("b", true), Listed("A.dta", true, "a", "1")})
              .empty());
    // Off, another version, gone.
    const std::vector<saved_mods::S_Changed> changed =
        saved_mods::FindChanged(saved, {Listed("A.dta", false, "a", "1"), Listed("C.dta", true, "c", "2")});
    CHECK(changed.size() == 3);
    if (changed.size() == 3) {
        CHECK(changed[0].state == TURNED_OFF && changed[0].mod.id == "a");
        CHECK(changed[1].state == MISSING && changed[1].mod.file == "B.dta");
        CHECK(changed[2].state == OTHER_VERSION && changed[2].mod.id == "c");
    }
    // What is in use counts, not what load_order.txt says for the next start.
    mods::S_Listed next = Listed("B.dta", true);
    next.file.enabled = false;
    CHECK(saved_mods::FindChanged({saved[1]}, {next}).empty());
    CHECK(saved_mods::FindChanged({}, {next}).empty());
}

}  // namespace

int main()
{
    TestFile();
    TestChanged();
    std::printf("saved mods: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures != 0;
}
