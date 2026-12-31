// The update check (game/update_check.h): which versions are offered, and what a broken or strange update file does.
#include <cstdio>
#include <string>

#include "game/update_check.h"
#include "game/version_text.h"

using update_check::FindNewer;
using version_text::ParseVersion;
using update_check::S_Release;

namespace {

int g_failed;

void Check(bool ok, const std::string &what)
{
    std::printf("%s %s\n", ok ? "ok    " : "FAILED", what.c_str());
    g_failed += !ok;
}

// An update file as tools/build/downloads.py makes it.
std::string File(const std::string &version, const std::string &tag, const std::string &packages = "\"linux-x64\", \"windows-x64\"")
{
    return "{\n  \"format\": 1,\n  \"mod\": {\"version\": \"9.9\"},\n  \"releases\": {\n"
           "    \"full\": {\"version\": \"" + version + "\", \"tag\": \"" + tag + "\", \"packages\": [" + packages + "]},\n"
           "    \"1.12-compatible\": {\"version\": \"1.12.3\", \"tag\": \"v1.12.3\", \"packages\": [\"windows-x64\"]}\n  }\n}\n";
}

void Offer(const char *name, const std::string &file, const char *expected, const char *skipped = "", const char *line = "full",
           const char *package = "windows-x64", int minor = 13, int patch = 1)
{
    const int own[3] = {1, minor, patch};
    S_Release release;
    std::string why;
    const bool found = FindNewer(file, line, package, own, skipped, &release, &why);
    Check(found == (*expected != 0) && release.version == expected && (found || !why.empty()),
          std::string(name) + ": " + (found ? "offered " + release.version : why));
}

void Version(const char *text, bool expected, int major = 0, int minor = 0, int patch = 0)
{
    int v[3];
    const bool read = ParseVersion(text, v);
    Check(read == expected && (!read || (v[0] == major && v[1] == minor && v[2] == patch)), std::string("version \"") + text + "\"");
}

} // namespace

int main()
{
    Version("1.14", true, 1, 14, 0);
    Version("1.13.10", true, 1, 13, 10);
    for (const char *bad : {"", "1", "1.", ".1", "1..2", "1.2.3.4", "1.2.", "v1.2", "1.2-test", " 1.2", "1.99999"})
        Version(bad, false);

    Offer("a newer minor version", File("1.14", "v1.14"), "1.14");
    Offer("a newer patch, by number and not by letters", File("1.13.10", "v1.13.10"), "1.13.10", "", "full", "windows-x64", 13, 9);
    Offer("the same version", File("1.13.1", "v1.13.1"), "");
    Offer("the same, its zero not written", File("1.14", "v1.14"), "", "", "full", "windows-x64", 14, 0);
    Offer("an older version", File("1.13", "v1.13"), "");
    Offer("passed over", File("1.14", "v1.14"), "", "1.14");
    Offer("passed over, written otherwise", File("1.14", "v1.14"), "", "1.14.0");
    Offer("newer than the one passed over", File("1.14.1", "v1.14.1"), "1.14.1", "1.14");
    Offer("a skipped value that is no version", File("1.14", "v1.14"), "1.14", "yes");
    Offer("no package for the system", File("1.14", "v1.14", "\"linux-x64\""), "");
    Offer("the 1.12-compatible build's own line", File("1.14", "v1.14"), "1.12.3", "", "1.12-compatible", "windows-x64", 12, 2);
    Offer("  not the full game for it", File("1.14", "v1.14"), "", "", "1.12-compatible", "windows-x64", 12, 3);

    // What must never reach the browser's address, or the game.
    for (const char *tag : {"", "../../../evil", "v1.14?x=1", "v1.14 & calc", "v1.14\\\"", "v1.14#a", "http://evil.example",
                            "v1.14-aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"})
        Offer((std::string("tag \"") + tag + "\"").c_str(), File("1.14", tag), "");
    Offer("a version with a format in it", File("1.14%s%n", "v1.14"), "");
    Offer("an empty file", "", "");
    Offer("a page instead of the file", "<!DOCTYPE html><html></html>", "");
    Offer("a file cut off", File("1.14", "v1.14").substr(0, 120), "");
    Offer("another format", "{\"format\": 2, \"releases\": {}}", "");
    Offer("no releases", "{\"format\": 1}", "");
    Offer("members of other types", "{\"format\": 1, \"releases\": {\"full\": {\"version\": 1.14, \"tag\": [], \"packages\": 3}}}", "");
    Offer("a list", "[1, 2]", "");

    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
