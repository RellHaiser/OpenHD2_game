// Test of the port's additions: the mod archives of the Mods folder (src/dta_mods.cpp) and the LZ4
// blocks (src/dta_lz4.cpp). The original DLL has neither, so this test runs on the port only.
//
//   test_mods <fixture dir> [rw_data.dll]
//
// The fixture (made by run_test.py: make_mods_fixture):
//   Game.dta             the host's archive, packed with the test key: readme.txt "game",
//                        game_only.txt "game only", Loose\loose.txt "game"
//   Loose/loose.txt      "disk" (a loose file on disk; the test runs in the fixture's folder)
//   Mods/a_mod.dta       blank key, LZ4:    readme.txt "mod a", a.txt "a", lz4.bin (Pattern 13)
//   Mods/B_Mod.DTA       blank key, LZ4 HC: readme.txt "mod b", b.txt "b", Loose\loose.txt "mod b",
//                        lz4hc.bin (Pattern 29)
//   Mods/Keyed.dta       packed with the test key (rejected)
//   Mods/Off.dta         blank key: off.txt "off"
//   Mods/NotAnArchive.dta "nope" (rejected)
//   FolderMods/          Arch.dta, MyMod.dta and the folders MyMod, OnlyToml and ZMod, which are mods, and Notes, Away and
//                        .hidden, which are not
// and Packs\<name>\campaign.xml to list: Game in Game.dta, One in a_mod (with Other\One\campaign.xml) and in another
// case in B_Mod, Two in B_Mod, Keyed in Keyed, Off in Off.
// It follows the Rust port's tests/archive.rs mod_archives. Exit code 0 when every check passed.
#include "rw_data.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#if defined(_WIN32) && !defined(LS3D_FORCE_POSIX)
#define TEST_LOAD_DLL 1
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#define TEST_LOAD_DLL 0
#include "platform/win_types.h"   // FILETIME, which rw_data.h only declares (-I rw_data/src)
#include <sys/stat.h>
#include <unistd.h>
#if defined(_WIN32)
#include <direct.h>
#endif
#endif

namespace {

constexpr uint32_t KEY_LOW = 0x12345678;    // run_test.py's TEST_KEY
constexpr uint32_t KEY_HIGH = 0x9ABCDEF0;
constexpr uint32_t BIG_SIZE = 3 * 0x8000 + 777;

struct S_Api {
    decltype(&dtaCreate) create;
    decltype(&dtaOpen) open;
    decltype(&dtaRead) read;
    decltype(&dtaClose) close;
    decltype(&dtaSetCallbackERR) setCallback;
    decltype(&dtaModsMounted) modsMounted;
    decltype(&dtaFindFiles) findFiles;
    decltype(&dtaOpenCopy) openCopy;
    decltype(&dtaSeek) seek;
    decltype(&dtaListMods) listMods;
    decltype(&dtaSaveMods) saveMods;
    decltype(&dtaReadFolders) readFolders;
    decltype(&dtaGetPackDirectAccess) directAccess;
};

S_Api g_api;
int g_failures = 0;
int g_errors = 0;

#if TEST_LOAD_DLL
template <typename T>
bool Load(HMODULE dll, const char *name, T &function)
{
#if !defined(_M_IX86)
    char plain[64];
    std::snprintf(plain, sizeof plain, "%s", name + 1);
    if (char *at = std::strchr(plain, '@'))
        *at = '\0';
    name = plain;
#endif
    function = reinterpret_cast<T>(GetProcAddress(dll, name));
    if (!function)
        std::printf("missing export %s\n", name);
    return function != nullptr;
}

bool LoadApi(const char *path)
{
    const HMODULE dll = LoadLibraryA(path);
    if (!dll) {
        std::printf("cannot load %s\n", path);
        return false;
    }
    bool ok = true;
    ok &= Load(dll, "_dtaCreate@4", g_api.create);
    ok &= Load(dll, "_dtaOpen@8", g_api.open);
    ok &= Load(dll, "_dtaRead@12", g_api.read);
    ok &= Load(dll, "_dtaClose@4", g_api.close);
    ok &= Load(dll, "_dtaSetCallbackERR@4", g_api.setCallback);
    ok &= Load(dll, "_dtaModsMounted@0", g_api.modsMounted);
    ok &= Load(dll, "_dtaFindFiles@16", g_api.findFiles);
    ok &= Load(dll, "_dtaOpenCopy@12", g_api.openCopy);
    ok &= Load(dll, "_dtaSeek@12", g_api.seek);
    ok &= Load(dll, "_dtaListMods@8", g_api.listMods);
    ok &= Load(dll, "_dtaSaveMods@12", g_api.saveMods);
    ok &= Load(dll, "_dtaReadFolders@0", g_api.readFolders);
    ok &= Load(dll, "_dtaGetPackDirectAccess@8", g_api.directAccess);
    return ok;
}

void SetVariable(const char *name, const std::string &value)
{
    SetEnvironmentVariableA(name, value.c_str());
}

void MakeDir(const std::string &dir)
{
    CreateDirectoryA(dir.c_str(), nullptr);
}

bool ChangeDir(const std::string &dir)
{
    return SetCurrentDirectoryA(dir.c_str()) != FALSE;
}
#else
bool LoadApi(const char *)
{
    g_api = {dtaCreate, dtaOpen, dtaRead, dtaClose, dtaSetCallbackERR, dtaModsMounted, dtaFindFiles, dtaOpenCopy,
             dtaSeek, dtaListMods, dtaSaveMods, dtaReadFolders, dtaGetPackDirectAccess};
    return true;
}

void SetVariable(const char *name, const std::string &value)
{
#if defined(_WIN32)
    _putenv_s(name, value.c_str());
#else
    setenv(name, value.c_str(), 1);
#endif
}

void MakeDir(const std::string &dir)
{
#if defined(_WIN32)
    _mkdir(dir.c_str());
#else
    mkdir(dir.c_str(), 0777);
#endif
}

bool ChangeDir(const std::string &dir)
{
#if defined(_WIN32)
    return _chdir(dir.c_str()) == 0;
#else
    return chdir(dir.c_str()) == 0;
#endif
}
#endif

void Check(bool ok, const std::string &what)
{
    std::printf("%s: %s\n", ok ? "ok" : "FAILED", what.c_str());
    if (!ok)
        ++g_failures;
}

void RW_DATA_CDECL CountErrors(C_DtaArchive *, const char *fileName, int error)
{
    std::printf("  error callback: %s %d\n", fileName ? fileName : "", error);
    ++g_errors;
}

void SetModsDir(const std::string &dir)
{
    SetVariable("RW_DATA_MODS_DIR", dir);
}

std::string Join(const std::string &dir, const char *name)
{
    return dir + "/" + name;
}

std::string ReadText(const std::string &path)
{
    std::string text;
    if (FILE *f = std::fopen(path.c_str(), "rb")) {
        char buffer[4096];
        size_t n;
        while ((n = std::fread(buffer, 1, sizeof(buffer), f)) > 0)
            text.append(buffer, n);
        std::fclose(f);
    }
    return text;
}

bool WriteText(const std::string &path, const char *text)
{
    FILE *f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;
    std::fputs(text, f);
    std::fclose(f);
    return true;
}

std::string ReadOpen(int handle)
{
    std::string data;
    char buffer[5000];   // (not a multiple of the 32 KB blocks)
    int n;
    while ((n = g_api.read(handle, buffer, sizeof(buffer))) > 0)
        data.append(buffer, static_cast<size_t>(n));
    g_api.close(handle);
    return data;
}

// Opens a file and reads it whole; "<none>" when it cannot be opened.
std::string Read(const char *name, bool archivesFirst)
{
    const int handle = g_api.open(name, archivesFirst);
    return handle < 0 ? "<none>" : ReadOpen(handle);
}

// Every file of the name in dtaOpenCopy's order: "text<archive|", the source before the archive (disk, mod, game).
std::string Copies(const char *name)
{
    const char *const sources[] = {"disk", "mod", "game"};
    std::string all;
    for (int copy = 0;; ++copy) {
        S_DtaCopy from = {-1, nullptr};
        const int handle = g_api.openCopy(name, copy, &from);
        if (handle < 0)
            return all;
        const std::string archive = from.archive;
        all += ReadOpen(handle) + "<" + sources[from.source] + " " + archive.substr(archive.find_last_of("\\/") + 1) + "|";
    }
}

// The contents of lz4.bin / lz4hc.bin (run_test.py's mods_pattern).
std::string Pattern(int k)
{
    std::string data(BIG_SIZE, '\0');
    for (uint32_t i = 0; i < BIG_SIZE; ++i)
        data[i] = static_cast<char>((i / 7 + (i >> 11) * k + (i % 251 == 0 ? i / 251 : 0)) & 0xFF);
    return data;
}

C_DtaArchive *MountGame(const std::string &dir)
{
    C_DtaArchive *archive = g_api.create(Join(dir, "Game.dta").c_str());
    if (archive)
        archive->SetKey(KEY_LOW, KEY_HIGH);
    return archive;
}

// dtaFindFiles' names, each with its archive's, sorted: "name<archive|". They can be opened from the callback.
void RW_DATA_CDECL AddFound(const char *fileName, const char *archiveName, void *context)
{
    const std::string archive = archiveName;
    const int handle = g_api.open(fileName, true);
    static_cast<std::vector<std::string> *>(context)->push_back(
        fileName + ("<" + archive.substr(archive.find_last_of("\\/") + 1)) + (handle < 0 ? "!" : "") + "|");
    g_api.close(handle);
}

std::string Find(const char *beginning, const char *ending)
{
    std::vector<std::string> found;
    const int count = g_api.findFiles(beginning, ending, AddFound, &found);
    std::sort(found.begin(), found.end());
    std::string all = count == static_cast<int>(found.size()) ? "" : "wrong count ";
    for (const std::string &file : found)
        all += file;
    return all;
}

bool Contains(const std::string &text, const char *part)
{
    return text.find(part) != std::string::npos;
}

// Mods that are folders: like archives, in every way.
void TestFolders(const std::string &dir)
{
    const std::string mods = Join(dir, "FolderMods");
    const char *loose = "Loose\\loose.txt";
    const int errors = g_errors;
    SetModsDir(mods);
    std::remove(Join(mods, "load_order.txt").c_str());
    C_DtaArchive *game = MountGame(dir);
    Check(g_api.modsMounted() == 4, "folders: Arch.dta, MyMod, OnlyToml and ZMod mounted");
    Check(game && game->GetPriority() == 4, "folders: before the game's archive");
    if (!game)
        return;
    Check(Copies("ReadMe.txt") == "arch<mod Arch.dta|folder<mod MyMod|z<mod ZMod|game<game Game.dta|",
          "folders: in one order with the archives, and not MyMod.dta");
    Check(Read("packed_only.txt", false) == "<none>", "folders: the archive of the same name is not used");
    Check(Read("models\\deep\\BIG.bin", false) == Pattern(13), "folders: a file below others, in any case");
    Check(Read("top.txt", false) == "top", "folders: one with a mod.toml alone");
    Check(Read("Models\\empty.txt", false).empty(), "folders: an empty file");
    Check(Read("notes.txt", false) == "<none>" && Read("Old.dta", false) == "<none>" &&
              Read("Tables\\hidden.txt", false) == "<none>" && Read(".git\\config", false) == "<none>",
          "folders: what is no mod's, or hidden");
    Check(Read("nothing.txt", false) == "<none>" && Read("Models", false) == "<none>", "folders: no such file");
    Check(Copies(loose) == "disk<disk |folder<mod MyMod|game<game Game.dta|", "folders: loose files go before them");
    Check(Read(loose, true) == "folder", "folders: archivesFirst");
    Check(Find("models\\", ".BIN") == "Models\\Deep\\Big.bin<MyMod|" && Find("packs\\", "\\campaign.xml") ==
              "Packs\\Game\\campaign.xml<Game.dta|Packs\\One\\campaign.xml<MyMod|" && Find("", "readme.txt") ==
              "Tables\\readme.txt<ZMod|readme.txt<Arch.dta|",
          "folders: listing");
    {
        const int file = g_api.open("Models\\Deep\\Big.bin", false);
        char part[4] = {};
        Check(g_api.seek(file, 0, 2) == static_cast<int>(BIG_SIZE) && g_api.seek(file, 70000, 0) == 70000 &&
                  g_api.read(file, part, 4) == 4 && std::string(part, 4) == Pattern(13).substr(70000, 4),
              "folders: seeking");
        g_api.close(file);
    }
    {
        int offset = -1;
        void *const none = reinterpret_cast<void *>(static_cast<intptr_t>(-1));
        void *const file = g_api.directAccess("Models\\Deep\\Big.bin", &offset);
        Check(file != none && file != nullptr && offset == 0, "folders: direct access");
#if TEST_LOAD_DLL
        Check(GetFileSize(file, nullptr) == BIG_SIZE, "folders: direct access to the file itself");
        CloseHandle(file);
#endif
        const int next = g_api.open("top.txt", false);
        Check(next == 0, "folders: no handle stays open");
        g_api.close(next);
    }
    // A change counts at once; a file that is gone is the next mod's.
    Check(WriteText(Join(mods, "ZMod/readme.txt"), "changed") && WriteText(Join(mods, "MyMod/readme.txt"), "again"),
          "folders: files changed");
    Check(Copies("readme.txt") == "arch<mod Arch.dta|again<mod MyMod|changed<mod ZMod|game<game Game.dta|", "folders: the changes");
    std::remove(Join(mods, "MyMod/readme.txt").c_str());
    Check(Copies("readme.txt") == "arch<mod Arch.dta|changed<mod ZMod|game<game Game.dta|", "folders: a file taken away");
    // A new file is found when the host asks for it, also in a new folder, and the others stay.
    const int held = g_api.open("top.txt", false);
    MakeDir(Join(mods, "MyMod/Later"));
    Check(WriteText(Join(mods, "MyMod/Later/new.txt"), "new") && Read("Later\\new.txt", false) == "<none>", "folders: a new file, not looked for");
    Check(g_api.readFolders() == 3 && Read("later\\NEW.txt", false) == "new", "folders: a new file, looked for");
    Check(Copies("readme.txt") == "arch<mod Arch.dta|changed<mod ZMod|game<game Game.dta|", "folders: the others after it");
    char text[4] = {};
    Check(g_api.read(held, text, 3) == 3 && std::string(text) == "top" && g_api.close(held), "folders: an open file stays open");
    std::remove(Join(mods, "MyMod/Later/new.txt").c_str());
    Check(g_api.readFolders() == 3 && Read("Later\\new.txt", false) == "<none>", "folders: and gone again");
    Check(g_errors == errors, "folders: no errors");
    std::string log = ReadText(Join(mods, "mods.log"));
    Check(Contains(log, "Mod archive 1: ") && Contains(log, "Mod folder 2: "), "folders: mods.log numbers both");
    Check(Contains(log, "Mod archive not used: ") && Contains(log, "(the folder MyMod is, in its place)"), "folders: mods.log, MyMod.dta");
    Check(Contains(log, "Notes (a mod's has folders like Models or Tables in it, or a mod.toml)") &&
              Contains(log, "Away (its archives have to be in the Mods folder itself)") && !Contains(log, "hidden"),
          "folders: mods.log, those that are no mods");
    game->Release();
    Check(g_api.modsMounted() == 0 && Read("top.txt", false) == "<none>", "folders: released");

    // The load order has them by their names, with ".dta" or without.
    Check(WriteText(Join(mods, "load_order.txt"), "ZMOD\n+mymod.dta\n-OnlyToml\nNotes\n"), "folders: load_order.txt");
    game = MountGame(dir);
    Check(g_api.modsMounted() == 3 && Read("top.txt", false) == "<none>", "folders: one is off");
    Check(Copies(loose) == "folder<mod MyMod|disk<disk |game<game Game.dta|", "folders: '+'");
    Check(Copies("readme.txt") == "changed<mod ZMod|arch<mod Arch.dta|game<game Game.dta|", "folders: their order");
    log = ReadText(Join(mods, "mods.log"));
    Check(Contains(log, "MyMod (searched before loose files)") && Contains(log, "Mod folder disabled: ") &&
              Contains(log, "'Notes.dta' is in load_order.txt but not"),
          "folders: mods.log, the order");
    game->Release();

    Check(WriteText(Join(mods, "load_order.txt"), "-MyMod\n"), "folders: load_order.txt again");
    game = MountGame(dir);
    Check(Read(loose, true) == "game" && Read("packed_only.txt", false) == "<none>", "folders: off, with its archive");
    game->Release();
}

void RW_DATA_CDECL AddMod(const S_DtaMod *mod, void *context)
{
    std::string &text = *static_cast<std::string *>(context);
    text += mod->file;
    text += mod->flags & DTA_MOD_FOLDER ? "/" : "";
    text += mod->flags & DTA_MOD_ENABLED ? " on" : " off";
    text += mod->flags & DTA_MOD_MOUNTED ? " mounted" : "";
    text += mod->flags & DTA_MOD_FAILED ? " failed" : "";
    if (mod->description)
        text += " <" + std::string(mod->description, static_cast<size_t>(mod->descriptionSize)) + ">";
    text += "|";
}

std::string Mods()
{
    std::string text;
    g_api.listMods(AddMod, &text);
    return text;
}

bool Save(const std::vector<std::pair<const char *, int>> &mods)
{
    std::vector<const char *> files;
    std::vector<int> enabled;
    for (const auto &mod : mods) {
        files.push_back(mod.first);
        enabled.push_back(mod.second);
    }
    return g_api.saveMods(files.data(), enabled.data(), static_cast<int>(mods.size()));
}

// The list of the mods, and another order for the next start.
void TestList(const std::string &dir)
{
    const std::string mods = Join(dir, "FolderMods"), file = Join(mods, "load_order.txt"), bad = Join(mods, "Bad.dta");
    std::remove(file.c_str());
    Check(WriteText(bad, "no archive, but text that is long enough"), "list: a file that is no archive");
    C_DtaArchive *game = MountGame(dir);
    const int errors = g_errors;
    Check(Mods() == "Arch.dta on mounted <name = 'Arch'>|Bad.dta on failed|MyMod/ on mounted|OnlyToml/ on mounted <>|ZMod/ on mounted|",
          "list: without a load_order.txt");
    const std::string start = "# the first line\r\nprefer_archives = no\r\nzmod   # the best\r\n\r\nGone.dta # not here\r\n+MyMod.dta\r\n"
                              "-Arch\r\nzmod\r\n# the end";
    Check(WriteText(file, start.c_str()), "list: load_order.txt");
    Check(Mods() == "ZMod/ on mounted|MyMod/ on mounted|Arch.dta off mounted <name = 'Arch'>|Bad.dta on failed|OnlyToml/ on mounted <>|",
          "list: as the file is now");
    Check(Save({{"Arch.dta", 1}, {"MyMod", 0}, {"ZMod", 1}, {"OnlyToml", 1}, {"Bad.dta", 0}}), "list: saved");
    Check(ReadText(file) == "# the first line\r\nprefer_archives = no\r\nArch.dta\r\n\r\nGone.dta # not here\r\n+MyMod\r\n-MyMod\r\n"
                            "ZMod  # the best\r\nOnlyToml\r\n-Bad.dta\r\n# the end\r\n",
          "list: the rest of the file stays");
    const char *const saved = "Arch.dta on mounted <name = 'Arch'>|MyMod/ off mounted|ZMod/ on mounted|OnlyToml/ on mounted <>|Bad.dta off failed|";
    Check(Mods() == saved, "list: the new order");
    Check(g_api.modsMounted() == 4, "list: what is mounted stays");
    game->Release();
    game = MountGame(dir);
    Check(g_api.modsMounted() == 3 &&
              Mods() == "Arch.dta on mounted <name = 'Arch'>|MyMod/ off|ZMod/ on mounted|OnlyToml/ on mounted <>|Bad.dta off|",
          "list: after the next start");
    // Turned on again it has its '+' as before, and nothing is doubled.
    Check(Save({{"MyMod", 1}, {"Arch.dta", 0}, {"ZMod", 1}, {"OnlyToml", 1}, {"Bad.dta", 0}}) &&
              Contains(ReadText(file), "\r\n+MyMod\r\n\r\nGone.dta # not here\r\n-Arch.dta\r\nZMod  # the best\r\nOnlyToml\r\n"),
          "list: on again");
    Check(Mods() == "MyMod/ on|Arch.dta off mounted <name = 'Arch'>|ZMod/ on mounted|OnlyToml/ on mounted <>|Bad.dta off|",
          "list: an archive that is off");
    game->Release();

    // An archive that is not mounted is read all the same; and a file of our own.
    std::remove(file.c_str());
    std::remove(bad.c_str());
    Check(Save({{"ZMod", 1}, {"Arch.dta", 0}, {"MyMod", 1}, {"OnlyToml", 1}, {"not#possible.dta", 1}}) &&
              ReadText(file).substr(0, 2) == "# " &&
              Contains(ReadText(file), ".\r\nZMod\r\n-Arch.dta\r\nMyMod\r\nOnlyToml\r\n") && !Contains(ReadText(file), "possible"),
          "list: a new load_order.txt");
    game = MountGame(dir);
    const int before = g_api.open("top.txt", false);
    g_api.close(before);
    Check(Mods() == "ZMod/ on mounted|Arch.dta off <name = 'Arch'>|MyMod/ on mounted|OnlyToml/ on mounted <>|",
          "list: the description of an archive that is not mounted");
    const int after = g_api.open("top.txt", false);
    Check(before == after && Read("arch.txt", false) == "<none>" && g_api.modsMounted() == 3, "list: nothing of it stays open");
    g_api.close(after);
    game->Release();
    Check(g_errors == errors, "list: no errors");

    SetModsDir(Join(dir, "NoMods"));
    Check(Mods().empty() && !Save({{"A.dta", 1}}), "list: no Mods folder");
}

// Profiles: another file in load_order.txt's place, in which the mods that it does not name are off.
void TestProfiles(const std::string &dir)
{
    const std::string mods = Join(dir, "FolderMods"), order = Join(mods, "load_order.txt"), chosen = Join(mods, "profile.txt"),
                      coop = Join(mods, "profiles/Co-op server.txt");
    const char *const log = "mods.log";
    const std::string all = "Arch.dta on <name = 'Arch'>|MyMod/ on|OnlyToml/ on <>|ZMod/ on|";
    const std::string none = "Arch.dta off <name = 'Arch'>|MyMod/ off|OnlyToml/ off <>|ZMod/ off|";
    SetModsDir(mods);
    std::remove(order.c_str());
    MakeDir(Join(mods, "profiles"));
    Check(WriteText(coop, "# for the server\r\nzmod\r\n+Arch\r\n") && WriteText(chosen, "\r\n# the one in use\r\n co-op SERVER  # yes\r\n"),
          "profiles: the files");
    Check(Mods() == "ZMod/ on|Arch.dta on <name = 'Arch'>|MyMod/ off|OnlyToml/ off <>|", "profiles: what is not named is off");
    std::remove(Join(mods, log).c_str());
    C_DtaArchive *game = MountGame(dir);
    Check(g_api.modsMounted() == 2, "profiles: mounted");
    std::string text = ReadText(Join(mods, log));
    Check(Contains(text, "Profile: co-op SERVER") && !Contains(text, "ERROR") && !Contains(text, "profiles ("), "profiles: mods.log");
    game->Release();

    // What is saved is the profile's; load_order.txt stays as it is.
    Check(Save({{"MyMod", 1}, {"ZMod", 1}, {"Arch.dta", 0}, {"OnlyToml", 0}}) && ReadText(order).empty() &&
              ReadText(coop) == "# for the server\r\nMyMod\r\nZMod\r\n+Arch.dta\r\n-Arch.dta\r\n-OnlyToml\r\n",
          "profiles: saved");
    Check(Mods() == "MyMod/ on|ZMod/ on|Arch.dta off <name = 'Arch'>|OnlyToml/ off <>|", "profiles: the new order");

    // The variable counts before the file. "vanilla" and "default" need none, and vanilla cannot be changed.
    SetVariable("RW_DATA_MOD_PROFILE", "Vanilla");
    Check(Mods() == none && !Save({{"MyMod", 1}}), "profiles: vanilla");
    game = MountGame(dir);
    Check(g_api.modsMounted() == 0, "profiles: vanilla has no mods");
    game->Release();
    SetVariable("RW_DATA_MOD_PROFILE", "default");
    Check(Mods() == all, "profiles: default");
    // One that is not there, or is no name of a file in that folder.
    for (const char *const wrong : {"nothing", "../load_order", "..\\load_order"}) {
        SetVariable("RW_DATA_MOD_PROFILE", wrong);
        std::remove(Join(mods, log).c_str());
        game = MountGame(dir);
        Check(g_api.modsMounted() == 4, "profiles: load_order.txt in the place of a missing one");
        Check(Contains(ReadText(Join(mods, log)), (std::string("ERROR: there is no profile '") + wrong + "'").c_str()),
              "profiles: said in mods.log");
        game->Release();
    }
    SetVariable("RW_DATA_MOD_PROFILE", "");
    std::remove(chosen.c_str());
    std::remove(coop.c_str());
    Check(Mods() == all, "profiles: none chosen");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc < 2) {
        std::printf("usage: test_mods <fixture dir> [rw_data.dll]\n");
        return 2;
    }
    const std::string dir = argv[1];
    const std::string mods = Join(dir, "Mods");
    if (!LoadApi(argc > 2 ? argv[2] : nullptr))
        return 2;
    Check(ChangeDir(dir), "the fixture is the current folder");
    SetModsDir(mods);
    std::remove(Join(mods, "load_order.txt").c_str());   // (left by an earlier run)
    std::remove(Join(mods, "mods.log").c_str());
    const dtaErrorCallback previous = g_api.setCallback(CountErrors);
    const char *loose = "Loose\\loose.txt";

    // 1. No load order: alphabetical, the first mod wins; loose files win over archives.
    Check(g_api.modsMounted() == 0, "nothing mounted before the first dtaCreate");
    C_DtaArchive *game = MountGame(dir);
    Check(game != nullptr, "the game's archive mounts");
    if (!game)
        return 1;
    Check(g_api.modsMounted() == 3, "a_mod, B_Mod and Off mounted (Keyed and NotAnArchive rejected)");
    Check(game->GetPriority() == 3, "the mods come before the game's archive");
    Check(Read("readme.txt", false) == "mod a", "the first mod wins");
    Check(Read("game_only.txt", false) == "game only", "the game's own file");
    Check(Read("b.txt", false) == "b", "the second mod's own file");
    Check(Read("off.txt", false) == "off", "Off is mounted without a load order");
    Check(Read("keyed.txt", false) == "<none>", "the keyed mod is not mounted");
    Check(Read(loose, false) == "disk", "a loose file wins over the archives");
    Check(Read(loose, true) == "mod b", "archivesFirst: the mod wins over the disk");
    Check(Read("lz4.bin", false) == Pattern(13), "LZ4 blocks decode");
    Check(Read("lz4hc.bin", false) == Pattern(29), "LZ4 HC blocks decode");
    Check(g_errors == 0, "the rejected mods did not reach the host's callback");
    std::string log = ReadText(Join(mods, "mods.log"));
    Check(Contains(log, "Mod archive 1: ") && Contains(log, "a_mod.dta"), "mods.log lists a_mod first");
    Check(Contains(log, "Keyed.dta' could not be read"), "mods.log: the keyed archive");
    Check(Contains(log, "NotAnArchive.dta' is not a .dta archive"), "mods.log: the file that is not an archive");

    // Listing: a name in two archives once, the first's; nothing of the rejected ones, nor from the disk.
    Check(Find("packs\\", "\\Campaign.xml") == "PACKS\\Two\\campaign.xml<B_Mod.DTA|Packs\\Game\\campaign.xml<Game.dta|"
                                             "Packs\\Off\\campaign.xml<Off.dta|Packs\\One\\campaign.xml<a_mod.dta|",
          "the files of a folder by their ending");
    Check(Find("packs\\o", "\\campaign.xml") == "Packs\\Off\\campaign.xml<Off.dta|Packs\\One\\campaign.xml<a_mod.dta|",
          "a part of a name to begin with");
    Check(Find("", "\\One\\campaign.xml") == "Other\\One\\campaign.xml<a_mod.dta|Packs\\One\\campaign.xml<a_mod.dta|",
          "an ending as long as the table's names");
    Check(g_api.findFiles(nullptr, "", AddFound, nullptr) == 0 && g_api.findFiles("", nullptr, AddFound, nullptr) == 0 &&
              g_api.findFiles("", "", nullptr, nullptr) == 0,
          "a null argument finds nothing");
    Check(Find("", "packs\\one\\campaign.xml") == "Packs\\One\\campaign.xml<a_mod.dta|", "a longer ending");
    Check(Find("", "a.txt") == "a.txt<a_mod.dta|", "a whole short name");
    Check(Find("a", ".txt") == "a.txt<a_mod.dta|" && Find("a.t", ".txt") == "", "the two parts do not overlap");
    Check(Find("lz4", "") == "lz4.bin<a_mod.dta|lz4hc.bin<B_Mod.DTA|", "no ending");
    Check(Find("loose", "") == "Loose\\loose.txt<B_Mod.DTA|", "a file on the disk too, from its archive");
    Check(Find("packs\\", ".dat") == "" && Find("nothing", "") == "", "none");
    Check(g_errors == 0, "listing reports no errors");

    // Each of the files of one name.
    Check(Copies("ReadMe.txt") == "mod a<mod a_mod.dta|mod b<mod B_Mod.DTA|game<game Game.dta|", "the copies in three archives");
    Check(Copies(loose) == "disk<disk |mod b<mod B_Mod.DTA|game<game Game.dta|", "the loose file's copies after it");
    Check(Copies("game_only.txt") == "game only<game Game.dta|" && Copies("keyed.txt").empty() && Copies("nothing.txt").empty(),
          "one copy, and none");
    Check(g_api.openCopy(nullptr, 0, nullptr) == -1 && g_api.openCopy("readme.txt", -1, nullptr) == -1 &&
              g_api.openCopy("readme.txt", 3, nullptr) == -1,
          "no such copy");
    {
        // (The copies passed over are closed: the next file gets the first handle again.)
        const int last = g_api.openCopy("readme.txt", 2, nullptr);
        const int next = g_api.open("a.txt", true);
        Check(last == 0 && next == 1, "no handle stays open");
        g_api.close(last);
        g_api.close(next);
    }
    Check(g_errors == 0, "no copy reports an error");

    // 2. Releasing the host's last archive releases the mods.
    game->Release();
    Check(g_api.modsMounted() == 0, "the mods go with the host's last archive");
    Check(Read("a.txt", true) == "<none>", "a mod's file is gone");
    Check(Find("", "") == "", "nothing to list");

    // 3. A load order: B first and before loose files, Off disabled, a missing name, prefer_archives
    //    off. The next dtaCreate mounts the mods again.
    Check(WriteText(Join(mods, "load_order.txt"),
                    "# test\r\nprefer_archives = no\r\n+b_mod   # comment\r\n-off\r\nMissing.dta\r\n"),
          "load_order.txt written");
    game = MountGame(dir);
    Check(g_api.modsMounted() == 2, "B_Mod and a_mod mounted");
    Check(Read("readme.txt", false) == "mod b", "B_Mod comes first");
    Check(Read("a.txt", false) == "a", "a_mod is still mounted");
    Check(Read("off.txt", false) == "<none>", "Off is disabled");
    Check(Read(loose, false) == "mod b", "'+': B_Mod is searched before the disk");
    Check(Copies(loose) == "mod b<mod B_Mod.DTA|disk<disk |game<game Game.dta|", "its copies in that order");
    Check(Find("packs\\", "\\campaign.xml") == "PACKS\\Two\\campaign.xml<B_Mod.DTA|PACKS\\one\\Campaign.XML<B_Mod.DTA|"
                                             "Packs\\Game\\campaign.xml<Game.dta|",
          "listing goes by the load order");
    log = ReadText(Join(mods, "mods.log"));
    Check(Contains(log, "B_Mod.DTA (searched before loose files)"), "mods.log: '+'");
    Check(Contains(log, "'Missing.dta' is in load_order.txt"), "mods.log: the missing name");
    Check(Contains(log, "Mod archive disabled: "), "mods.log: the disabled archive");
    Check(Contains(log, "prefer_archives = no"), "mods.log: the setting");
    Check(Contains(log, "Keyed.dta' could not be read"), "mods.log keeps the first mount's lines");

    // 4. prefer_archives = yes: every archive comes before the disk, and the switch is restored.
    Check(!game->SetPreferArchives(false), "prefer_archives was no");
    game->Release();
    Check(WriteText(Join(mods, "load_order.txt"), "prefer_archives = yes\n"), "load_order.txt rewritten");
    game = MountGame(dir);
    Check(Read(loose, false) == "mod b", "prefer_archives: the archives come before the disk");
    Check(Copies(loose) == "mod b<mod B_Mod.DTA|game<game Game.dta|disk<disk |", "the copies too: the disk's is the last");
    Check(Read("readme.txt", false) == "mod a", "alphabetical again");
    game->Release();
    Check(g_api.modsMounted() == 0, "released again");
    SetModsDir(Join(dir, "no_such_folder"));
    C_DtaArchive *probe = MountGame(dir);
    Check(probe != nullptr && g_api.modsMounted() == 0, "no Mods folder: nothing mounted");
    if (probe) {
        Check(!probe->SetPreferArchives(false), "prefer_archives went back to no with the mods");
        probe->Release();
    }

    // A '+' archive after another: dtaOpen asks it first, and so does the listing.
    SetModsDir(mods);
    Check(WriteText(Join(mods, "load_order.txt"), "a_mod\n+B_Mod\n"), "load_order.txt: a_mod, then +B_Mod");
    game = MountGame(dir);
    Check(Read("readme.txt", false) == "mod b", "the '+' archive wins");
    Check(Find("packs\\one\\", "") == "PACKS\\one\\Campaign.XML<B_Mod.DTA|", "the listing names it");
    game->Release();

    // 5. A failed dtaCreate mounts nothing.
    SetModsDir(mods);
    Check(g_api.create(Join(dir, "missing_archive.dta").c_str()) == nullptr, "a missing archive fails");
    Check(g_api.modsMounted() == 0, "a failed dtaCreate mounts nothing");

    TestFolders(dir);
    TestList(dir);
    TestProfiles(dir);

    g_api.setCallback(previous);
    std::printf("test_mods: %d failure(s)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
