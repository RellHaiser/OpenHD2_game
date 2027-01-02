// (Port) The rules of network games as a table, multiplayer.toml: what a server has while its host sets nothing else, and how far
// a host can go. (data_tables.h; docs/Data_Tables.md describes the file.) It is read when it is first asked for, so not before
// the archives are open. Nothing of it is in a checksum: the players get the server's rules when they join, and with another master
// server each machine only sees other servers.
#pragma once

#include <string>
#include <vector>

#include "game/mp_game_setup.h"
#include "game/table_values.h"

namespace table_schema {
struct S_Schema;
}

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
// The rounds of a game (game_rounds.cpp, mp_zone.cpp). In ms.
struct S_Rounds {
    int over = 0;                                       // the world goes on after a round
    int scores = 0;                                     // then the scores are shown, until the next one starts
    int closing = 0;                                    // a server that ends: until the players are in the lobby
    int joinTime = 0;                                   // objectives without respawns: who comes later only watches
    int zoneWait = 0;                                   // s after the warm-up in which nobody takes a zone
    int sendScores = 0;                                 // between two messages with the scores
};
constexpr int PLAYER_RANKS = 8;                         // (0 to 7: S_NetPlayerState::GetRankName's texts)
struct S_Points {
    int kill = 0;
    int suicide = 0;
    int teamKill = 0;                                   // for the player and his team
    int enemy = 0;                                      // cooperative games: an enemy soldier
    int friendKilled = 0;                               // one on the players' side, or neutral
    int zoneTaken = 0, zoneNeutral = 0;                 // for each player of the side in it
    float healing = 0.0f;                               // for each point of health given to another player
    int teamObjectiveKill = 0;                          // objectives: for the team, a kill
    int teamWipedOut = 0;                               // and the attackers' for nobody left of the others (each of them too)
    double teamZone = 0.0;                              // occupation: for the team, a second in which it holds a zone
    std::vector<int> ranks;                             // the points of the ranks above the lowest
    int kickAfter = 0;                                  // team kills. 0: never

    // (The original's number is for a millisecond, 1.25e-05: a double here so that it is the same.)
    float TeamZonePerMs() const { return static_cast<float>(teamZone * 0.001); }
    // The rank with `points`: 0 the lowest.
    int GetRank(int points) const
    {
        int rank = 0;
        while (rank < static_cast<int>(ranks.size()) && ranks[static_cast<size_t>(rank)] <= points)
            ++rank;
        return rank;
    }
};
struct S_Multiplayer {
    S_MpGameRules types[MP_GAME_TYPES] = {};            // by E_MpGameType: a set-up's (C_MpGameSetup)
    S_MpGameRules server = {};                          // a session's before a set-up's are taken (S_MultiplayerSettings::Reset)
    S_Network network;
    S_MasterServer masterServer;
    S_ScreenLimits screen;
    S_CommandLimits commands;
    S_Rounds rounds;
    S_Points points;
};
const S_Multiplayer &Get();

// (The test: the table is read again.)
void Forget();

// What the tables can have (table_schema.h), for hd2mod.
void Describe(table_schema::S_Schema &schema);

}  // namespace mp_table
