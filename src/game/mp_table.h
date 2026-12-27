// (Port) The rules of network games as a table, multiplayer.toml: what a server has while its host sets nothing else, and how far
// a host can go. (data_tables.h; docs/Data_Tables.md describes the file.) It is read when it is first asked for, so not before
// the archives are open. Nothing of it is in a checksum: the players get the server's rules when they join, and with another master
// server each machine only sees other servers.
#pragma once

#include <string>

#include "game/mp_game_setup.h"
#include "game/table_values.h"

namespace mp_table {

// The Create Server screen's rows.
struct S_ScreenLimits {
    S_Limits maxClients, maxClientsCooperative;
    S_Limits pointLimit;
    S_Limits roundLimit;                                // min
    S_Limits roundCount;
    S_Limits warmup, respawnTime, spawnProtection;      // s
    S_Limits inverseDamage;                             // per cent
    S_Limits coopLives;                                 // -1: no end of them
};
// The server's commands (net_console_commands.cpp). A single number: the largest.
struct S_CommandLimits {
    int maxClients = 0, maxClientsCooperative = 0;
    S_Limits roundLimit;
    S_Limits warmup, respawnTime;
    int spawnProtection = 0;
    int coopLives = 0;
};
struct S_Network {
    int port = 0;
};
// Names or addresses (net/gamespy.h's S_GameSpyMaster).
struct S_MasterServer {
    std::string list, heartbeats;
    int listPort = 0, heartbeatsPort = 0;
};
struct S_Multiplayer {
    S_MpGameRules types[MP_GAME_TYPES] = {};            // by E_MpGameType: a set-up's (C_MpGameSetup)
    S_MpGameRules server = {};                          // a session's before a set-up's are taken (S_MultiplayerSettings::Reset)
    S_Network network;
    S_MasterServer masterServer;
    S_ScreenLimits screen;
    S_CommandLimits commands;
};
const S_Multiplayer &Get();

// (The test: the table is read again.)
void Forget();

}  // namespace mp_table
