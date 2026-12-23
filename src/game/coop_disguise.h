// (Port) Uniforms and disguise in co-op ([Game] CoopDisguise), as single player has them: a player swaps his uniform for a
// tied enemy's, and with nothing of the allies left on him the enemy takes him for one of theirs until he gives himself
// away. The original keeps the uniforms in place in every network game and has no disguise there. The host's option counts
// for everybody (game/host_options.h).
//
// The server alone knows how much of his disguise a soldier has left, and only its enemies ask: for the players an enemy
// stays one, as in single player. The player's own machine is told for his bar.
#pragma once

class C_Actor;
class C_Human;

namespace coop_disguise {

// How far apart the two of a swap may be (m, on the ground; up or down): the menu's reach (1.8 m) with the delay's share.
constexpr float LATE_REACH = 3.5f;
constexpr float LATE_HEIGHT = 1.8f;

// What a player's machine is told of his disguise: none, or how many of the parts.
constexpr int LEVELS = 7;

// A co-op game whose host has the option.
bool IsOn();
// The server: a player's soldier, whose disguise it keeps.
bool Counts(const C_Human *soldier);
// One of the enemy's sees a friend in `other`, whatever the game says: in the enemy's own always, though one lies tied up in
// a player's uniform, and (on the server) in a player's disguised soldier.
bool IsFriend(const C_Human *watcher, const C_Human *other);

// His uniform is not to be taken. (The original locks every player's in a network game; an enemy's is the mission's word.)
bool IsUniformLocked(const C_Human *human);
// The server: a uniform goes from one human to another here (not from a vehicle's store), which is only for a swap.
bool IsBetweenHumans(const C_Human *human, const C_Actor *from, int container, int otherContainer);
// The server: whether the two may swap their uniforms, a living player's soldier and a tied man by him.
bool AllowsSwap(const C_Actor *one, const C_Actor *other);

// The server: a client's soldier has carried out an action (E_ControllerAction) that costs him some of the disguise.
void OnAction(C_Human *soldier, int action);

// The level of a soldier's disguise to send (0: none), and what the bar shows for it (0..100).
int LevelOf(const C_Human *soldier);
float FromLevel(int level);

}  // namespace coop_disguise
