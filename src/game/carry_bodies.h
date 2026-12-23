// (Port) Carrying dead enemies' bodies in co-op ([Game] CarryBodies), as single player's soldiers do: the original leaves
// the menu's entry out of network games, but has the rest of it. The host's option counts for everybody
// (game/host_options.h). The clients ask with the original's own commands and the server judges the request; every machine
// then plays the picking up and the putting down itself.
//
// What the original has no need for in single player is done here: who may take which body, a carrier who dies, leaves or
// walks into the water, a player who joins while someone carries.
#pragma once

class C_Actor;
class C_Human;

namespace carry_bodies {

// How far a body may lie from the one who asks for it (m, on the ground; up or down): the menu's reach (1.8 m), and as the
// body falls by itself on each machine, what two places of it are apart, with the delay's share.
constexpr float LATE_REACH = 3.5f;
constexpr float LATE_HEIGHT = 1.8f;

// A co-op game whose host has the option.
bool IsOn();

// Somebody has the body on his shoulder, or is picking it up or putting it down.
bool IsCarried(const C_Actor *body);
// A dead enemy who lies there: not in a seat, not in the water, carried by nobody.
bool CanBeCarried(const C_Human *body);

// The server of a network game: whether `carrier` may pick up the actor `bodyId` a client asks for.
bool Allows(const C_Human *carrier, int bodyId);

// Into the water with a body: the machine whose soldier it is asks for the putting down (the others wait for it).
void AskToDrop(C_Human *carrier);

// A network game, on every machine: `human` lets go of the body at once, or is let go of when it is the body itself.
void LetGo(C_Human *human);

// The server without a picture: the body lies on the ground (the others let it fall).
void LayOnGround(C_Human *body);

// The server: tells a player who has just been sent the game who carries whom.
void SendCarriers(int connection);

}  // namespace carry_bodies
