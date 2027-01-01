// Where a mounted gun's ammunition box is set down (src/game/belt_stand.h).
#include <cstdio>
#include <cstdlib>

#include "game/belt_stand.h"

static int s_failed;

static void Check(bool ok, const char *what, const S_BeltStand &stand)
{
    std::printf("%-6s %s: aside %.3f, ahead %.3f, up %.3f\n", ok ? "ok" : "FAILED", what, stand.aside, stand.ahead, stand.up);
    s_failed += !ok;
}

static bool Near(float a, float b) { return std::fabs(a - b) < 0.001f; }

int main()
{
    const float length = 0.30f, width = 0.10f, away = -0.40f;
    S_BeltStand stand = FindBeltStand(length, width, away, [](float, float, float &y) { y = 0.0f; return true; });
    Check(Near(stand.aside, 0.0f) && Near(stand.up, 0.0f), "stays on level ground", stand);

    stand = FindBeltStand(length, width, away, [](float, float, float &y) { y = -0.3f; return true; });
    Check(Near(stand.aside, 0.0f) && Near(stand.up, -0.3f), "goes down to the ground", stand);

    stand = FindBeltStand(length, width, away, [](float x, float, float &y) { y = 0.1f * x; return true; });
    Check(Near(stand.aside, 0.0f) && std::fabs(stand.up) < 0.001f, "stays on a slight slope", stand);

    // Sandbags that end under the box's middle.
    stand = FindBeltStand(length, width, away, [](float x, float, float &y) { y = x > 0.0f ? 0.0f : -0.5f; return true; });
    Check(stand.aside <= -0.45f * length && stand.aside > -0.45f * length - 2.0f * BELT_STAND_STEP && Near(stand.up, -0.5f), "goes beside the sandbags", stand);

    // The same to the right.
    stand = FindBeltStand(length, width, -away, [](float x, float, float &y) { y = x < 0.0f ? 0.0f : -0.5f; return true; });
    Check(stand.aside >= 0.45f * length && Near(stand.up, -0.5f), "to the other side too", stand);

    // The sandbags again, and a parapet along the gun's left: between the two, and back.
    stand = FindBeltStand(length, width, away, [](float x, float z, float &y) { y = x > 0.0f ? 0.4f : 0.0f; return z < 0.02f; });
    Check(stand.aside <= -0.45f * length && Near(stand.ahead, -BELT_STAND_STEP) && Near(stand.up, 0.0f), "between sandbags and a wall", stand);

    // A wall before the sandbags are cleared.
    stand = FindBeltStand(length, width, away, [](float x, float, float &y) { y = x > -0.1f ? 0.0f : -0.5f; return x > -0.2f; });
    Check(Near(stand.aside, 0.0f) && Near(stand.ahead, 0.0f) && Near(stand.up, 0.0f), "stays when it would not stand level", stand);

    stand = FindBeltStand(length, width, away, [](float, float, float &) { return false; });
    Check(Near(stand.aside, 0.0f) && Near(stand.up, 0.0f), "stays when there is no ground", stand);

    std::printf("%d failed\n", s_failed);
    return s_failed != 0;
}
