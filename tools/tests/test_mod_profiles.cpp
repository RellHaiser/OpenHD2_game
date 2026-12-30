// The mod profiles' files and names (game/mod_profiles.h), in a folder of their own.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "common/archive_files.h"
#include "common/os_files.h"
#include "game/data_tables.h"
#include "game/mod_profiles.h"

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

const std::string FOLDER = "test_mod_profiles_files";
std::vector<std::string> g_said;
int g_saves;
bool g_canSave = true;

void SetVariable(const char *value)
{
#ifdef _WIN32
    _putenv_s("RW_DATA_MOD_PROFILE", value);
#else
    setenv("RW_DATA_MOD_PROFILE", value, 1);
#endif
}

std::string Read(const std::string &file)
{
    std::string text;
    if (FILE *f = std::fopen((FOLDER + "/" + file).c_str(), "rb")) {
        for (int c; (c = std::fgetc(f)) != EOF;)
            text += static_cast<char>(c);
        std::fclose(f);
    }
    return text;
}

void Write(const std::string &file, const std::string &text)
{
    if (FILE *f = std::fopen((FOLDER + "/" + file).c_str(), "wb")) {
        std::fwrite(text.data(), 1, text.size(), f);
        std::fclose(f);
    }
}

std::string Names()
{
    std::string names;
    for (const std::string &name : mod_profiles::List())
        names += name + "|";
    return names;
}

}  // namespace

// The rest of the game that they use.
bool CanListMods() { return true; }
std::vector<S_ModFile> FindModFiles() { return std::vector<S_ModFile>(2); }
bool SaveModOrder(const std::vector<S_ModFile> &) { ++g_saves; return g_canSave; }
std::string ModPath(const std::string &file) { return FOLDER + "/" + file; }
void MakeModsFolder() { MakeDirectory(FOLDER.c_str()); }
void data_tables::Report(const std::vector<std::string> &problems) { g_said.insert(g_said.end(), problems.begin(), problems.end()); }

int main()
{
    using namespace mod_profiles;
    DeleteDirectoryTree(FOLDER.c_str());                // (of an earlier run)

    // Nothing there yet, not even the Mods folder.
    CHECK(Names() == "default|vanilla|" && Current() == "default" && !IsForced());
    CHECK(Select("VANILLA") && Current() == "vanilla" && Read("profile.txt") == "vanilla\r\n");
    CHECK(!Select("nothing") && Current() == "vanilla");
    CHECK(Select("default") && Current() == "default");

    // A new one is the current one's copy, and current.
    Write("load_order.txt", "# mine\r\nA.dta\r\n");
    CHECK(Create("Co-op server") == DONE && g_saves == 1 && Current() == "Co-op server");
    CHECK(Read("profiles/Co-op server.txt") == "# mine\r\nA.dta\r\n" && Read("load_order.txt") == "# mine\r\nA.dta\r\n");
    Write("profiles/Co-op server.txt", "B.dta\r\n");
    CHECK(Create("cmp") == DONE && Read("profiles/cmp.txt") == "B.dta\r\n");
    CHECK(Names() == "default|vanilla|cmp|Co-op server|");
    CHECK(Create("CMP") == EXISTS && Current() == "cmp");
    for (const char *const wrong : {"", " a", "a ", ".a", "a.", "a/b", "a\\b", "a:b", "a#b", "a\"b", "a\tb", "Default", "vanilla"})
        CHECK(!IsNameAllowed(wrong) && Create(wrong) == FAILED && Rename("cmp", wrong) == FAILED);
    // One whose order cannot be written is not left behind.
    g_canSave = false;
    CHECK(Create("half") == FAILED && Current() == "cmp" && Names() == "default|vanilla|cmp|Co-op server|");
    g_canSave = true;

    // Another name: the current one stays the current one.
    CHECK(Rename("cmp", "co-op SERVER") == EXISTS && Rename("nothing", "x") == FAILED && Rename("default", "x") == FAILED);
    CHECK(Rename("cmp", "Community maps") == DONE && Current() == "Community maps" && Read("profiles/cmp.txt").empty());
    CHECK(Rename("Community maps", "COMMUNITY maps") == DONE && Current() == "COMMUNITY maps");
    CHECK(Rename("co-op server", "server") == DONE && Current() == "COMMUNITY maps" && Names() == "default|vanilla|COMMUNITY maps|server|");

    // Written by hand; other files in the folder; the file gone.
    Write("profile.txt", "# which one\n\n  SERVER # this one");
    Write("profiles/readme.md", "x");
    CHECK(Current() == "server" && Names() == "default|vanilla|COMMUNITY maps|server|");
    Report();
    CHECK(g_said.empty());
    Write("profile.txt", "gone");
    CHECK(Current() == "default");
    Report();
    CHECK(g_said.size() == 1 && g_said[0].find("\"gone\"") != std::string::npos);

    // A server's mods do not go into vanilla.
    CHECK(MakeChangeable() && Current() == "default");
    CHECK(Select("vanilla") && MakeChangeable() && Current() == "server");
    CHECK(Delete("server") && Current() == "default" && Select("vanilla") && MakeChangeable() && Current() == "server");

    CHECK(!Delete("default") && !Delete("vanilla") && !Delete("nothing"));
    CHECK(Delete("COMMUNITY maps") && Current() == "server");

    // The command line's.
    CHECK(FromCommandLine("game.exe").empty() && FromCommandLine("game.exe -modprofile ").empty() && FromCommandLine("game.exe -modprofile").empty());
    CHECK(FromCommandLine("game.exe -modprofile coop -window") == "coop" && FromCommandLine("game.exe -modprofile  coop") == "coop");
    CHECK(FromCommandLine("\"C:\\a b\\game.exe\" -modprofile \"co-op server\" -c x.cfg") == "co-op server");
    CHECK(FromCommandLine("game.exe -modprofile \"open") == "open");
    UseCommandLine("game.exe -window");
    CHECK(!IsForced());
    UseCommandLine("game.exe -modprofile Vanilla");
    CHECK(IsForced() && Current() == "vanilla" && Read("profile.txt") == "server\r\n");
    CHECK(!Select("server") && Create("new") == FAILED && !Delete("server") && Rename("server", "new") == FAILED && !MakeChangeable());
    SetVariable("");

    DeleteDirectoryTree(FOLDER.c_str());
    RemoveDir(FOLDER.c_str());
    std::printf("mod profiles: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures != 0;
}
