// Raw storage for the objects the modules only name (g++ does not put a variable's type in its name).
#include <cstdint>

#include "game/soldier_tables.h"

// (Port) The heights of soldiers.toml.
const soldier_tables::S_Soldiers &soldier_tables::Soldiers()
{
    static const S_Soldiers table = [] {
        S_Soldiers made;
        made.climbs.lowest = 0.45f;
        made.climbs.step = 0.6f;
        made.climbs.low = 1.078f;
        made.climbs.medium = 1.55f;
        made.climbs.highest = 2.5f;
        return made;
    }();
    return table;
}

uint32_t g_gameRole = 7;                                // GAME_ROLE_LOCAL
float g_moveIterations = 10.0f;
void *g_humanAnimTable, *g_humanAnimTable2;
