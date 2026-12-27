#include "formation_tables.inc"
#include "game/soldier_tables.h"

// Raw storage for what the formations read, so those classes need not be linked.
alignas(16) unsigned char g_actorsModule[0x4000];

// (formations.toml's: the original's.)
const soldier_tables::S_Formations &soldier_tables::Formations()
{
    static const S_Formations formations = [] {
        S_Formations table;
        table.rules.apart = 1.2f;
        for (int type = 0; type < FORMATIONS; ++type) {
            for (int i = 0; i < FORMATION_PLACES; ++i) {
                const float *const row = FORMATION_TABLE[type][i];
                float (&place)[4] = table.types[type].places[i];
                place[0] = row[0], place[1] = row[2], place[2] = row[3], place[3] = row[5];
            }
        }
        return table;
    }();
    return formations;
}
