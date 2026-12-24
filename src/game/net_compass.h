// (Port) The compass in network games ([Game] Compass, the console's "compass"): the original shows it in single player
// only. The host's option counts for everybody (game/host_options.h), and a soldier has to carry one, as in single player.
//
// In co-op it has all it has there: the other players' soldiers, the enemies one of them sees, and the marks of the
// sounds. In the other games only the needle, since the rest would give players away.
//
// In single player the radar and the marks come from the senses of the squad's soldiers, which only a server has. Here
// each player's machine finds out by itself, from the places of the soldiers and the sounds it has anyway, so nothing
// more is sent.
#pragma once

#include <cstdint>
#include <vector>

struct S_HeardSound;
struct S_vector;
class C_Human;
class C_Radar;

namespace net_compass {

// Rays through the level a frame at most, two for a pair of soldiers.
constexpr int RAYS_A_FRAME = 8;

// A network game whose host has the option; and one with the radar and the marks (co-op).
bool IsOn();
bool IsFull();

// Whether `watcher` sees the enemy `enemy`: within single player's reach and its 60 degrees to each side, nothing in between.
bool IsInView(const C_Human *watcher, const C_Human *enemy, float viewDistance);
bool IsInSight(const C_Human *watcher, const C_Human *enemy);

// A sound this machine plays marks the compass of `listener`, by single player's rules for a soldier's hearing.
bool Marks(const C_Human *listener, const S_HeardSound &sound);

// Who is on the radar: the players' soldiers and the enemies they see.
class C_Spotter {
public:
    // A frame of the game: `radar` shows them for the player's soldier `active`; `carried`: he has a compass.
    void Update(C_Radar &radar, const C_Human *active, bool carried, float viewDistance);
    // Nobody is seen any more (a mission's start or end).
    void Clear();

private:
    struct S_Seen {
        int enemy;                  // its actor id
        uint32_t by;                // a bit for each player's soldier (its slot) who sees it
    };
    uint32_t *Find(int enemy, bool add);

    std::vector<S_Seen> m_seen;
    unsigned m_next = 0;            // the pair to look at next
};

}  // namespace net_compass
