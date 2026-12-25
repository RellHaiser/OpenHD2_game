// [Game] CoopKnifeTakedown (game/improved_options.h), read from the real file: without the key as KnifeTakedown, on or off.
#include <cstdio>

#include "game/improved_options.h"
#include "ls3d/win_types.h"

namespace {

// (The test's own folder: the options are read from beside the executable. The 32-bit Windows build has no settings.ini.)
#if LS3D_PORTABLE
constexpr char FILE_NAME[] = "settings.ini";
#else
constexpr char FILE_NAME[] = "HD2_Improved.ini";
#endif

bool Write(const char *text)
{
    std::FILE *file = std::fopen(FILE_NAME, "wb");
    if (!file)
        return false;
    std::fputs(text, file);
    return std::fclose(file) == 0;
}

} // namespace

int main()
{
    const struct {
        const char *text;
        bool single, hosted;
    } cases[] = {{"[Game]\r\nTakedownCue=1\r\n", true, true},
                 {"[Game]\r\nKnifeTakedown=0\r\n", false, false},
                 {"[Game]\r\nKnifeTakedown=1\r\n", true, true},
                 {"[Game]\r\nKnifeTakedown=0\r\nCoopKnifeTakedown=1\r\n", false, true},
                 {"[Game]\r\nKnifeTakedown=1\r\nCoopKnifeTakedown=0\r\n", true, false},
                 {"[Game]\r\nCoopKnifeTakedown=0\r\n", true, false}};
    int failed = 0;
    for (const auto &c : cases) {
        const bool written = Write(c.text);
        improved::Reload();
        // (The hosted games' first: it asks for the other itself.)
        const bool hosted = improved::CoopKnifeTakedown(), single = improved::KnifeTakedown();
        const bool ok = written && single == c.single && hosted == c.hosted;
        std::printf("%s single %d hosted %d\n", ok ? "ok    " : "FAILED", single, hosted);
        failed += !ok;
    }
    std::remove(FILE_NAME);
    std::printf("%d failed\n", failed);
    return failed != 0;
}
