// OpenHD2's table of the rules of network games (see mp_table.h).
#include "game/mp_table.h"

#include "game/table_fields.h"

namespace mp_table {

namespace {

using namespace table_check;
using namespace table_fields;

// (The clients get each rule in 16 bits with a sign, and there are places for 32 players.)
constexpr float MOST = 32767.0f;
constexpr float PLAYERS = 32.0f;

const Fields<S_MpGameRules> &RulesFields()
{
    using T = S_MpGameRules;
    static const Fields<T> fields = {
        Field("maxclients", &T::maxClients, 1.0f, PLAYERS),
        Field("pointlimit", &T::pointLimit, 0.0f, MOST),
        Field("roundlimit", &T::roundLimit, 0.0f, MOST),
        Field("roundcount", &T::roundCount, 1.0f, MOST),
        Field("warmup", &T::warmup, 0.0f, MOST),
        Field("respawntime", &T::respawnTime, 0.0f, MOST),
        Field("allowrespawn", &T::allowRespawn, 0.0f, 1.0f),
        Field("friendlyfire", &T::friendlyFire, 0.0f, 1.0f),
        Field("autoteambalance", &T::autoTeamBalance, 0.0f, 1.0f),
        Field("3rdpersonview", &T::thirdPersonView, 0.0f, 1.0f),
        Field("spawnprotection", &T::spawnProtection, 0.0f, MOST),
        Field("inversedamage", &T::inverseDamage, 0.0f, MOST),
        Field("fallingdmg", &T::fallingDamage, 0.0f, 1.0f),
        Field("allowvehicles", &T::allowVehicles, 0.0f, 1.0f),
        Field("autorestart", &T::autoRestart, 0.0f, 1.0f),
        Field("coopdifficulty", &T::coopDifficulty, 1.0f, 4.0f),
        Field("cooplives", &T::coopLives, -1.0f, MOST),
        Field("allowcrosshair", &T::allowCrosshair, 0.0f, 1.0f),
        Field("spawnonstart", &T::spawnOnStart, 0.0f, 1.0f),
        Field("teamlives", &T::teamLives, 0.0f, 1.0f),
    };
    return fields;
}

const Fields<S_Network> &NetworkFields()
{
    // (As the Create Server screen's: the three ports after it are used too.)
    static const Fields<S_Network> fields = {Field("port", &S_Network::port, 1024.0f, 65530.0f)};
    return fields;
}

const Fields<S_MasterServer> &MasterServerFields()
{
    using T = S_MasterServer;
    static const Fields<T> fields = {
        Text("list", &T::list, 1),
        Field("list_port", &T::listPort, 1.0f, 65535.0f),
        Text("heartbeats", &T::heartbeats, 1),
        Field("heartbeats_port", &T::heartbeatsPort, 1.0f, 65535.0f),
    };
    return fields;
}

const Fields<S_ScreenLimits> &ScreenFields()
{
    using T = S_ScreenLimits;
    static const Fields<T> fields = {
        Field("maxclients", &T::maxClients, 1.0f, PLAYERS),
        Field("maxclients_cooperative", &T::maxClientsCooperative, 1.0f, PLAYERS),
        Field("pointlimit", &T::pointLimit, 0.0f, MOST),
        Field("roundlimit", &T::roundLimit, 0.0f, MOST),
        Field("roundcount", &T::roundCount, 1.0f, MOST),
        Field("warmup", &T::warmup, 0.0f, MOST),
        Field("respawntime", &T::respawnTime, 0.0f, MOST),
        Field("spawnprotection", &T::spawnProtection, 0.0f, MOST),
        Field("inversedamage", &T::inverseDamage, 0.0f, MOST),
        Field("cooplives", &T::coopLives, -1.0f, MOST),
    };
    return fields;
}

const Fields<S_CommandLimits> &CommandFields()
{
    using T = S_CommandLimits;
    static const Fields<T> fields = {
        Field("maxclients", &T::maxClients, 1.0f, PLAYERS),
        Field("maxclients_cooperative", &T::maxClientsCooperative, 1.0f, PLAYERS),
        Field("roundlimit", &T::roundLimit, 0.0f, MOST),
        Field("warmup", &T::warmup, 0.0f, MOST),
        Field("respawntime", &T::respawnTime, 0.0f, MOST),
        Field("spawnprotection", &T::spawnProtection, 0.0f, MOST),
        Field("cooplives", &T::coopLives, -1.0f, MOST),
    };
    return fields;
}

const Fields<S_Rounds> &RoundsFields()
{
    using T = S_Rounds;
    static const Fields<T> fields = {
        Field("over", &T::over, 0.0f, 600000.0f),
        Field("scores", &T::scores, 0.0f, 600000.0f),
        Field("closing", &T::closing, 0.0f, 600000.0f),
        Field("join_time", &T::joinTime, 0.0f, 1e7f),
        Field("zone_wait", &T::zoneWait, 0.0f, 3600.0f),
        Field("send_scores", &T::sendScores, 1000.0f, 60000.0f),
    };
    return fields;
}

// (The clients get a player's points in 11 bits with a sign, a team's in 10 bits without one, a rank in 5 bits; there are texts
// for eight ranks.)
constexpr float POINTS = 100.0f;

const Fields<S_Points> &PointsFields()
{
    using T = S_Points;
    static const Fields<T> fields = {
        Field("kill", &T::kill, -POINTS, POINTS),
        Field("suicide", &T::suicide, -POINTS, POINTS),
        Field("team_kill", &T::teamKill, -POINTS, POINTS),
        Field("enemy", &T::enemy, -POINTS, POINTS),
        Field("friend_killed", &T::friendKilled, -POINTS, POINTS),
        Field("zone_taken", &T::zoneTaken, -POINTS, POINTS),
        Field("zone_neutral", &T::zoneNeutral, -POINTS, POINTS),
        Field("healing", &T::healing, 0.0f, 1.0f),
        Field("team_objective_kill", &T::teamObjectiveKill, 0.0f, POINTS),
        Field("team_wiped_out", &T::teamWipedOut, 0.0f, POINTS),
        Field("team_zone", &T::teamZone, 0.0f, POINTS),
        Field("ranks", &T::ranks, -1000.0f, 1000.0f),
        Field("kick_after", &T::kickAfter, 0.0f, 1000.0f),
    };
    return fields;
}

}  // namespace

// (See table_fields.h.)
template <class F> static void ForEach(S_Multiplayer &table, F section)
{
    // (The command "style"'s words.)
    static const char *const TYPES[] = {"deathmatch", "occupation", "objectives", "cooperative"};
    static_assert(sizeof TYPES / sizeof *TYPES == MP_GAME_TYPES);
    for (int type = 0; type < MP_GAME_TYPES; ++type)
        section(TYPES[type], table.types[type], RulesFields());
    section("server", table.server, RulesFields());
    section("network", table.network, NetworkFields());
    section("master_server", table.masterServer, MasterServerFields());
    section("screen", table.screen, ScreenFields());
    section("commands", table.commands, CommandFields());
    section("rounds", table.rounds, RoundsFields());
    section("points", table.points, PointsFields());
}

namespace {

void ReadMultiplayer(S_Multiplayer &table, Problems &problems)
{
    ReadFile("multiplayer", table, problems);
    // The two rules that do nothing in the game: "floodprotect" and one without a command.
    for (S_MpGameRules *rules : {&table.types[0], &table.types[1], &table.types[2], &table.types[3], &table.server})
        rules->unknown34 = rules->unknown38 = 1;
    static_assert(MP_GAME_TYPES == 4);
    if (table.points.ranks.size() > PLAYER_RANKS - 1)
        table.points.ranks.resize(PLAYER_RANKS - 1);
}

using MultiplayerTable = C_Table<S_Multiplayer, &ReadMultiplayer>;

}  // namespace

const S_Multiplayer &Get() { return MultiplayerTable::Get(); }

void Forget() { MultiplayerTable::Forget(); }

void Describe(table_schema::S_Schema &schema)
{
    table_fields::DescribeFile<S_Multiplayer>("multiplayer", schema);
}

}  // namespace mp_table
