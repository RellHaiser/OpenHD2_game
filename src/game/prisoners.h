// (Port) Surrendered and tied-up enemies in co-op. The original plays all of it in network games, but the server takes any
// request to tie somebody up, and a player who joins later sees the pose and nothing else: he cannot tie up the one or
// search the other, who lies where the mission put him.
#pragma once

class C_Actor;
class C_Human;
class C_NetObject;

namespace prisoners {

// How far the server lets one be from the enemy he ties up (m, on the ground; up or down): the menu's reach (1.8 m) and what
// the delay adds.
constexpr float LATE_REACH = 3.5f;
constexpr float LATE_HEIGHT = 1.8f;

// The server of a network game: whether `captor` may tie up `target`: an enemy who has surrendered, in reach, whom nobody
// ties up already.
bool Allows(const C_Human *captor, const C_Actor *target);

// The server, each frame of a tied-up man: his place goes on to be sent again (every second), as the others' does.
void KeepPlaceSent(const C_Human *human, C_NetObject *object, int frameTime);

}  // namespace prisoners
