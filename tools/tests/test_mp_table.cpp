// The table of the rules of network games (src/game/mp_table.h): that data/tables/multiplayer.toml has the original's numbers,
// what a file of the game's folder changes, that none of it is in the checksum, and what a wrong file does.
#include "game/mp_table.h"

#include <cstdio>
#include <cstring>
#include <string>

#include "game/game_tables.h"
#include "game/pending.h"
#include "ls3d/rw_data.h"
#include "table_files.h"

// (Only game_tables.cpp reads one, Tables\airsupport.tbl.)
int RW_DATA_CALL dtaOpen(const char *, bool) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaOpenWrite(const char *, int) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaSeek(int, int, int) { return 0; }
int RW_DATA_CALL dtaRead(int, void *, int) { return 0; }
int RW_DATA_CALL dtaWrite(int, const void *, int) { return 0; }
bool RW_DATA_CALL dtaClose(int) { return true; }

namespace {

bool Are(const S_MpGameRules &rules, const int (&values)[22])
{
    static_assert(sizeof rules == sizeof values);
    return std::memcmp(&rules, values, sizeof values) == 0;
}

bool Are(const S_Limits &limits, int least, int most) { return limits.least == least && limits.most == most; }

void TestOriginal()
{
    const mp_table::S_Multiplayer &table = mp_table::Get();
    // C_MpGameSetup::LoadMapList
    CHECK(Are(table.types[MP_GAME_DEATHMATCH], {32, 20, 0, 3, 10, 5, 1, 0, 0, 0, 5, 100, 1, 1, 1, 1, 0, 3, -1, 1, 0, 1}));
    CHECK(Are(table.types[MP_GAME_OCCUPATION], {32, 0, 30, 3, 10, 30, 1, 1, 1, 0, 5, 100, 1, 1, 1, 1, 0, 3, -1, 1, 0, 1}));
    CHECK(Are(table.types[MP_GAME_OBJECTIVES], {32, 0, 5, 3, 10, 0, 0, 1, 1, 0, 5, 100, 1, 1, 1, 1, 0, 3, -1, 1, 0, 1}));
    CHECK(Are(table.types[MP_GAME_COOPERATIVE], {6, 0, 0, 3, 10, 5, 1, 1, 0, 0, 5, 100, 1, 1, 1, 1, 0, 3, 30, 1, 0, 1}));
    // S_MultiplayerSettings::Reset
    CHECK(Are(table.server, {32, 20, 0, 3, 30, 10, 1, 1, 1, 0, 1, 100, 1, 1, 1, 1, 0, 3, -1, 1, 0, 1}));
    CHECK(table.network.port == 11001);
    // ConnectToMaster (gamespy_browser.cpp), with the hash of the game's name, and InitRecord (gamespy_qr2.cpp); under
    // "openhd2.org" in place of "gamespy.com".
    uint32_t hash = 0;
    for (const char c : {'h', 'd', '2'})
        hash = hash * 0x9CCF9319u + static_cast<uint32_t>(c);
    CHECK(table.masterServer.list == "hd2.ms" + std::to_string(hash % 0x14) + ".openhd2.org");
    CHECK(table.masterServer.listPort == 28910 && table.masterServer.heartbeats == "hd2.master.openhd2.org");
    CHECK(table.masterServer.heartbeatsPort == 27900);
    // C_MainMenu::DescribeOptionsPanel, ShowServerOptions
    const mp_table::S_ScreenLimits &screen = table.screen;
    CHECK(Are(screen.maxClients, 2, 32) && Are(screen.maxClientsCooperative, 2, 6) && Are(screen.pointLimit, 0, 999));
    CHECK(Are(screen.roundLimit, 1, 99) && Are(screen.roundCount, 1, 999) && Are(screen.warmup, 0, 99));
    CHECK(Are(screen.respawnTime, 5, 99) && Are(screen.spawnProtection, 0, 15) && Are(screen.inverseDamage, 0, 999));
    CHECK(Are(screen.coopLives, -1, 99));
    // ClampRule (net_console_commands.cpp)
    const mp_table::S_CommandLimits &commands = table.commands;
    CHECK(commands.maxClients == 32 && commands.maxClientsCooperative == 6 && commands.spawnProtection == 15 && commands.coopLives == 99);
    CHECK(Are(commands.roundLimit, 1, 99) && Are(commands.warmup, 1, 5940) && Are(commands.respawnTime, 3, 5940));
    // C_game's rounds (game_rounds.cpp), C_MpZone
    const mp_table::S_Rounds &rounds = table.rounds;
    CHECK(rounds.over == 4000 && rounds.scores == 5000 && rounds.closing == 4000 && rounds.joinTime == 30000 && rounds.zoneWait == 5 && rounds.sendScores == 5000);
    // C_NetGame::OnPlayerKilled, UpdateRank; C_MpZone; C_PlayerController
    const mp_table::S_Points &points = table.points;
    CHECK(points.kill == 1 && points.suicide == -1 && points.teamKill == -10 && points.enemy == 1 && points.friendKilled == -10 && points.kickAfter == 3);
    CHECK(points.zoneTaken == 5 && points.zoneNeutral == 2 && points.healing == 0.004f && points.teamObjectiveKill == 1 && points.teamWipedOut == 2);
    CHECK(points.TeamZonePerMs() == 1.25e-05f && points.ranks == std::vector<int>({10, 20, 30, 40, 50, 60, 70}));
    CHECK(points.GetRank(-5) == 0 && points.GetRank(9) == 0 && points.GetRank(10) == 1 && points.GetRank(69) == 6 && points.GetRank(70) == 7 && points.GetRank(500) == 7);
    CHECK(g_reported.empty());
}

void TestKeep()
{
    const S_Limits limits = {3, 5};
    CHECK(limits.Keep(-7) == 3 && limits.Keep(3) == 3 && limits.Keep(4) == 4 && limits.Keep(5) == 5 && limits.Keep(6) == 5);
}

// A file of the game's folder changes what it names, and nothing that the machines of a game compare.
void TestChanges()
{
    const uint32_t checksum = game_tables::Checksum();
    Use("multiplayer", "[cooperative]\nmaxclients = 12\nfriendlyfire = 0\n[server]\nwarmup = 0\n[network]\nport = 12000\n"
                       "[master_server]\nlist = \"192.0.2.7\"\nheartbeats_port = 27901\n"
                       "[screen]\nmaxclients_cooperative = [1, 16]\n[commands]\nmaxclients_cooperative = 16\nrespawntime = [0, 60]\n");
    const mp_table::S_Multiplayer &table = mp_table::Get();
    CHECK(Are(table.types[MP_GAME_COOPERATIVE], {12, 0, 0, 3, 10, 5, 1, 0, 0, 0, 5, 100, 1, 1, 1, 1, 0, 3, 30, 1, 0, 1}));
    CHECK(Are(table.types[MP_GAME_DEATHMATCH], {32, 20, 0, 3, 10, 5, 1, 0, 0, 0, 5, 100, 1, 1, 1, 1, 0, 3, -1, 1, 0, 1}));
    CHECK(table.server.warmup == 0 && table.server.respawnTime == 10 && table.network.port == 12000);
    CHECK(table.masterServer.list == "192.0.2.7" && table.masterServer.listPort == 28910);
    CHECK(table.masterServer.heartbeats == "hd2.master.openhd2.org" && table.masterServer.heartbeatsPort == 27901);
    CHECK(Are(table.screen.maxClientsCooperative, 1, 16) && Are(table.screen.maxClients, 2, 32));
    CHECK(table.commands.maxClientsCooperative == 16 && table.commands.maxClients == 32 && Are(table.commands.respawnTime, 0, 60));
    CHECK(g_reported.empty());
    CHECK(game_tables::Checksum() == checksum);
    Use("multiplayer", "[points]\nranks = [5, 100]\nkill = 2\nkick_after = 0\n[rounds]\nscores = 8000\n");
    const mp_table::S_Points &points = mp_table::Get().points;
    CHECK(points.GetRank(4) == 0 && points.GetRank(5) == 1 && points.GetRank(1000) == 2 && points.kill == 2 && points.kickAfter == 0 && points.suicide == -1);
    CHECK(mp_table::Get().rounds.scores == 8000 && mp_table::Get().rounds.over == 4000);
    CHECK(g_reported.empty() && game_tables::Checksum() == checksum);
    Use();
}

void TestMistakes()
{
    const struct {
        const char *text, *said;
    } mistakes[] = {
        {"[deathmatch]\nmaxclients = 33\n", "test.toml, line 2: deathmatch.maxclients has to be a whole number from 1 to 32"},
        {"[server]\nfriendlyfire = true\n", "test.toml, line 2: server.friendlyfire has to be a whole number from 0 to 1"},
        {"[cooperative]\ncooplives = -2\n", "test.toml, line 2: cooperative.cooplives has to be a whole number from -1 to 32767"},
        {"[cooperative]\nfloodprotect = 1\n", "test.toml, line 2: cooperative.floodprotect is not known"},
        {"[screen]\nwarmup = [9, 9]\n",
         "test.toml, line 2: screen.warmup has to be two whole numbers from 0 to 32767, the second larger, as [1, 2]"},
        {"[screen]\nwarmup = [0, 9.5]\n",
         "test.toml, line 2: screen.warmup has to be two whole numbers from 0 to 32767, the second larger, as [1, 2]"},
        {"[commands]\nrespawntime = 60\n",
         "test.toml, line 2: commands.respawntime has to be two whole numbers from 0 to 32767, the second larger, as [1, 2]"},
        {"[commands]\nmaxclients_cooperative = 64\n",
         "test.toml, line 2: commands.maxclients_cooperative has to be a whole number from 1 to 32"},
        {"[network]\nport = 80\n", "test.toml, line 2: network.port has to be a whole number from 1024 to 65530"},
        {"[master_server]\nlist = \"\"\n", "test.toml, line 2: master_server.list has to be a text of 1 to 63 plain characters"},
        {"[master_server]\nlist_port = 0\n", "test.toml, line 2: master_server.list_port has to be a whole number from 1 to 65535"},
        {"[hd2multiplayer]\n", "test.toml, line 1: hd2multiplayer is not known"},
    };
    for (const auto &mistake : mistakes) {
        Use("multiplayer", mistake.text);
        const mp_table::S_Multiplayer &table = mp_table::Get();
        if (!CHECK(g_reported.size() == 1 && g_reported[0] == mistake.said))
            std::printf("  %s\n", g_reported.empty() ? "(nothing said)" : g_reported[0].c_str());
        // (What is wrong is left out.)
        CHECK(table.types[MP_GAME_DEATHMATCH].maxClients == 32 && table.server.friendlyFire == 1 && Are(table.screen.warmup, 0, 99) &&
              Are(table.commands.respawnTime, 3, 5940) && table.commands.maxClientsCooperative == 6 && table.network.port == 11001);
    }
    Use();
}

}  // namespace

int main()
{
    Use();
    TestOriginal();
    TestKeep();
    TestChanges();
    TestMistakes();
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}
