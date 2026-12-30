// (Port) A server's mods in a network game (docs/Mods.md, "Mods of a server"): the host's tells the players which it uses and
// can give them out; a player who is refused, or has not got the map, is shown what they lack and can fetch it.
//
// net/mod_share.h has how the two talk. The server's join answer says on which port (C_NetGame::OnConnectRequest). Nothing
// of it in the 1.12-compatible build, nor with the original's rw_data.dll, which knows no mods.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "game/mod_comparison.h"

namespace server_mods {

// ---- the host's ----

// The download port of a session on `sessionPort`; 0: none. [Game] DownloadPort, or the console's "downloadport" before it;
// neither: the session's + mod_share::PORT_OFFSET. (PORT_BY_SESSION: that.)
constexpr int PORT_BY_SESSION = -1;
int PortFor(int sessionPort);
// The two as they are set, for the console and the config of a server that is started from the menu.
int DownloadPort();
void SetDownloadPort(int port);
// The most KB a second for all players together, 0: no limit. [Game] DownloadSpeed, "downloadspeed".
int DownloadSpeed();
void SetDownloadSpeed(int speed);

// A session begins on this machine: its mods are told of from now on, and given out with host_options::GIVE_MODS. The port
// they are at, 0: none; the console says what is the case.
int Open(int sessionPort);
void Close();
// What was given to whom, on the console (each frame).
void Update();

// ---- the player's ----

// Asks the server at `address` (in the network's order) for its mods; port 0: it has none to tell of. Whoever shows a menu
// asks TakeComparison.
void Ask(uint32_t address, int port);
void Forget();
// Once, when the server has answered and its mods are not the player's: true.
bool TakeComparison(mod_comparison::S_Comparison &comparison);

// Does what is chosen: fetches, and then saves the mods' order. The progress is asked for with GetProgress.
void Apply(const mod_comparison::S_Comparison &comparison);
enum E_Progress { NOTHING, FETCHING, DONE, FAILED };
struct S_Progress {
    E_Progress state = NOTHING;
    uint64_t done = 0, total = 0;       // bytes
};
// DONE and FAILED once, then NOTHING.
S_Progress GetProgress();
// What would be fetched, in bytes.
uint64_t SizeOf(const mod_comparison::S_Comparison &comparison);

}  // namespace server_mods
