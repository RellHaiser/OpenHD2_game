// Uniforms and disguise in co-op (game/coop_disguise.cpp): made-up soldiers, the humans' methods faked. MinGW; build.bat;
// run coop_disguise_test.exe ("coop_disguise: N checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <new>
#include <string>
#include <vector>

#define protected public
#define private public
#include "game/actors_module.h"
#include "game/controller_internal.h"
#include "game/controller_messages.h"
#include "game/coop_disguise.h"
#include "game/game.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/human_controller.h"
#include "game/human_internal.h"
#include "game/improved_options.h"
#include "game/item_defs.h"
#include "game/items.h"
#include "game/profile.h"
#include "game/soldier_tables.h"
#include "ls3d/i3d.h"
#undef private
#undef protected

namespace {

int checks, failures;
#define CHECK(cond)                                                                 \
    do {                                                                            \
        ++checks;                                                                   \
        if (!(cond)) {                                                              \
            ++failures;                                                             \
            std::printf("FAIL %s:%d: %s\n", __func__, __LINE__, #cond);             \
        }                                                                           \
    } while (0)

constexpr uint32_t SERVER = GAME_ROLE_SERVER, CLIENT = GAME_ROLE_CLIENT, LISTENING = GAME_ROLE_SERVER | GAME_ROLE_CLIENT;

// A zeroed object without its constructor (its class is not linked).
template <class T> T *Raw()
{
    char *memory = static_cast<char *>(::operator new(sizeof(T) + 16));
    memory += (16 - reinterpret_cast<uintptr_t>(memory) % 16) % 16;
    std::memset(static_cast<void *>(memory), 0, sizeof(T));
    return reinterpret_cast<T *>(memory);
}

struct S_State {
    bool unconscious = false;
    C_Item *uniform = nullptr;
};
std::map<const C_Human *, S_State> g_states;
bool g_option, g_cooperative;
C_game *g_testGame;

}  // namespace

// ---- the game's methods
bool C_Human::IsUnconscious() const { return g_states[this].unconscious; }
C_Item *C_Human::GetUniformItem() const { return g_states[this].uniform; }
void C_Human::SetDisguise(float value) { m_disguise = value; }
// (As the game's in co-op for the enemy's: by the uniform, without one by the role.)
int C_Human::GetSide() const
{
    if (const C_Item *uniform = g_states[this].uniform)
        return uniform->GetDef()->GetTeam();
    return m_role == HUMAN_ROLE_ENEMY || m_role == HUMAN_ROLE_NPC_TEAM_5 ? SIDE_AXIS : SIDE_NEUTRAL;
}
// (soldiers.toml's)
const soldier_tables::S_Soldiers &soldier_tables::Soldiers()
{
    static S_Soldiers rules;
    rules.disguise.shot = -30.0f;
    rules.disguise.action = -10.0f;
    return rules;
}
bool C_GameProfile::IsCooperativeGame() const { return g_cooperative; }
C_game *GetGame() { return g_testGame; }
void I3D_frame::UpdateWMatrixProc() {}
namespace improved {
bool KnifeTakedown() { return false; }
bool CoopKnifeTakedown() { return false; }
bool CarryBodies() { return false; }
bool CoopDisguise() { return g_option; }
bool Compass() { return false; }
bool SimulationFixes() { return false; }
bool ClimbVehicles() { return false; }
bool CheckTables() { return false; }
bool ModDownloads() { return false; }
}

namespace {

// ---- the scene
C_Item *Uniform(int side)
{
    C_Item *item = Raw<C_Item>();
    C_ItemDef *def = Raw<C_ItemDef>();
    def->m_team = side;
    item->m_def = def;
    return item;
}

C_Human *Human(E_HumanRole role, int side, float x, float z)
{
    C_Human *human = Raw<C_Human>();
    human->m_type = ACTOR_HUMAN;
    human->m_frame = Raw<I3D_frame>();
    human->m_frame->m_worldMatrix.m[3][0] = x;
    human->m_frame->m_worldMatrix.m[3][2] = z;
    human->m_stats[STAT_HEALTH] = 100;
    human->m_role = role;
    human->m_group = 1;
    human->m_unknown1a5 = role == HUMAN_ROLE_PLAYER;    // (the constructor's in a network game)
    g_states[human].uniform = Uniform(side);
    return human;
}

C_Human *g_player, *g_mate, *g_tied, *g_guard;

// A player in the enemy's uniform, his disguise whole, a mate, a tied enemy a metre away, a guard; the server.
void Clear(uint32_t role = SERVER)
{
    g_states.clear();
    g_option = g_cooperative = true;
    g_gameRole = role;
    g_testGame = Raw<C_game>();
    g_testGame->m_uniformDisguise = true;
    host_options::ReadRule(1);
    g_player = Human(HUMAN_ROLE_PLAYER, SIDE_AXIS, 0.0f, 0.0f);
    g_player->m_disguise = 100.0f;
    g_mate = Human(HUMAN_ROLE_PLAYER, SIDE_ALLIES, 1.0f, 0.0f);
    g_tied = Human(HUMAN_ROLE_ENEMY, SIDE_AXIS, 0.0f, 1.0f);
    g_states[g_tied].unconscious = true;
    g_guard = Human(HUMAN_ROLE_ENEMY, SIDE_AXIS, 0.0f, 9.0f);
}

// ---- the host's option
void TestOption()
{
    Clear();
    CHECK(coop_disguise::IsOn());
    CHECK(coop_disguise::Counts(g_player));
    CHECK(!coop_disguise::Counts(g_guard));
    g_option = false;
    CHECK(!coop_disguise::IsOn());
    CHECK(!coop_disguise::Counts(g_player));
    g_option = true;
    g_cooperative = false;
    CHECK(!coop_disguise::IsOn());
    // Single player keeps its own rules.
    g_cooperative = true;
    g_gameRole = GAME_ROLE_LOCAL;
    CHECK(!coop_disguise::IsOn());
    CHECK(!coop_disguise::Counts(g_player));
    Clear(LISTENING);
    CHECK(coop_disguise::Counts(g_player));
    // A client goes by the host's, and keeps no disguise.
    Clear(CLIENT);
    CHECK(!coop_disguise::IsOn());
    const int sent = host_options::WriteRule(1, true);
    g_option = false;
    CHECK(host_options::ReadRule(sent) == 1);
    CHECK(coop_disguise::IsOn());
    CHECK(!coop_disguise::Counts(g_player));
    CHECK(!host_options::IsOn(host_options::KNIFE_TAKEDOWN) && !host_options::IsOn(host_options::CARRY_BODIES));
    CHECK(host_options::ReadRule(0x4B03) == 1);
    CHECK(!coop_disguise::IsOn());
}

// ---- whom the enemy takes for whom
bool Friends(const std::function<void()> &change, C_Human **watcher = &g_guard, C_Human **other = &g_player)
{
    Clear();
    change();
    return coop_disguise::IsFriend(*watcher, *other);
}

void TestFriends()
{
    CHECK(Friends([] {}));
    CHECK(!Friends([] { g_option = false; }));
    CHECK(!Friends([] { g_player->m_disguise = 0.0f; }));
    CHECK(!Friends([] { g_player->m_disguise = -10.0f; }));
    CHECK(Friends([] { g_player->m_disguise = 0.5f; }));
    // The mission's word: no disguise at all, or an enemy who knows better.
    CHECK(!Friends([] { g_testGame->m_uniformDisguise = false; }));
    CHECK(!Friends([] { g_guard->m_hostileToPlayers = true; }));
    // The uniform is of the watcher's side, or of none.
    CHECK(!Friends([] { g_states[g_player].uniform = Uniform(SIDE_ALLIES); }));
    CHECK(Friends([] { g_states[g_player].uniform = Uniform(SIDE_NEUTRAL); }));
    CHECK(Friends([] { g_states[g_player].uniform = nullptr; }));
    CHECK(Friends([] { g_states[g_guard].uniform = Uniform(SIDE_NEUTRAL); }));
    CHECK(Friends([] { g_guard->m_role = HUMAN_ROLE_NPC_TEAM_5; }));
    // Only the server knows: on a client the enemy stays one.
    CHECK(!Friends([] {
        const int sent = host_options::WriteRule(1, true);
        g_gameRole = CLIENT;
        host_options::ReadRule(sent);
    }));
    // The players' side sees an enemy in every enemy, and one another as the game has it.
    CHECK(!Friends([] {}, &g_player, &g_guard));
    CHECK(!Friends([] {}, &g_player, &g_mate));
    CHECK(!Friends([] {}, &g_guard, &g_mate));
    CHECK(!Friends([] { g_guard->m_role = HUMAN_ROLE_NEUTRAL; }));
    // The enemy's own stay friends in the player's clothes, on a client too.
    CHECK(Friends([] { g_states[g_tied].uniform = Uniform(SIDE_ALLIES); }, &g_guard, &g_tied));
    CHECK(Friends([] { g_states[g_tied].uniform = Uniform(SIDE_ALLIES); }, &g_tied, &g_guard));
    CHECK(Friends([] { g_tied->m_role = HUMAN_ROLE_NPC_TEAM_5; }, &g_guard, &g_tied));
    CHECK(!Friends([] { g_option = false; }, &g_guard, &g_tied));
    CHECK(!Friends([] { g_tied->m_role = HUMAN_ROLE_NEUTRAL; }, &g_guard, &g_tied));
    // No human (the game asks about any actor).
    CHECK(!Friends([] { g_player->m_type = ACTOR_MELEE_TRACKER; }));
}

// ---- the swap
bool Swap(const std::function<void()> &change, bool otherWay = false)
{
    Clear();
    change();
    return otherWay ? coop_disguise::AllowsSwap(g_tied, g_player) : coop_disguise::AllowsSwap(g_player, g_tied);
}

void TestSwap()
{
    CHECK(Swap([] {}));
    CHECK(Swap([] {}, true));
    CHECK(!Swap([] { g_option = false; }));
    // The one who asks.
    CHECK(!Swap([] { g_player->m_stats[STAT_HEALTH] = 0; }));
    CHECK(!Swap([] { g_states[g_player].unconscious = true; }));
    CHECK(!Swap([] { g_player->m_vehicle = g_mate; }));
    CHECK(!Swap([] { g_player->m_role = HUMAN_ROLE_ENEMY; }));
    // The tied one: a living enemy, not another player, not one of another build.
    CHECK(!Swap([] { g_tied->m_stats[STAT_HEALTH] = 0; }));
    CHECK(!Swap([] { g_states[g_tied].unconscious = false; }));
    CHECK(!Swap([] { g_tied->m_role = HUMAN_ROLE_PLAYER; }));
    CHECK(!Swap([] { g_tied->m_group = 2; }));
    CHECK(!Swap([] { g_tied->m_type = ACTOR_CAR; }));
    CHECK(!Swap([] { g_player->m_type = ACTOR_CAR; }));
    CHECK(!Swap([] { g_tied->m_frame = nullptr; }));
    CHECK(!Swap([] { g_player->m_frame = nullptr; }));
    CHECK(!coop_disguise::AllowsSwap(g_player, nullptr));
    CHECK(!coop_disguise::AllowsSwap(nullptr, g_tied));
    // The mission's lock counts for him, the network game's not for the player.
    CHECK(!Swap([] { g_tied->m_unknown1a5 = true; }));
    Clear();
    CHECK(!coop_disguise::IsUniformLocked(g_player));
    CHECK(!coop_disguise::IsUniformLocked(g_tied));
    g_option = false;
    CHECK(coop_disguise::IsUniformLocked(g_player));
    // A uniform between two humans, whichever way it goes; not one's own, nor out of a vehicle's store.
    Clear();
    CHECK(coop_disguise::IsBetweenHumans(g_player, g_tied, ITEM_CONTAINER_UNIFORM, ITEM_CONTAINER_UNIFORM));
    CHECK(coop_disguise::IsBetweenHumans(g_player, g_tied, ITEM_CONTAINER_UNIFORM, ITEM_CONTAINER_COUNT));
    CHECK(coop_disguise::IsBetweenHumans(g_player, g_tied, ITEM_CONTAINER_BACKPACK, ITEM_CONTAINER_UNIFORM));
    CHECK(!coop_disguise::IsBetweenHumans(g_player, g_tied, ITEM_CONTAINER_HANDS, ITEM_CONTAINER_BELT));
    CHECK(!coop_disguise::IsBetweenHumans(g_player, g_player, ITEM_CONTAINER_UNIFORM, ITEM_CONTAINER_UNIFORM));
    CHECK(!coop_disguise::IsBetweenHumans(g_player, nullptr, ITEM_CONTAINER_UNIFORM, ITEM_CONTAINER_UNIFORM));
    g_option = false;
    CHECK(!coop_disguise::IsBetweenHumans(g_player, g_tied, ITEM_CONTAINER_UNIFORM, ITEM_CONTAINER_UNIFORM));
    g_option = true;
    g_tied->m_type = ACTOR_CAR;
    CHECK(!coop_disguise::IsBetweenHumans(g_player, g_tied, 0, ITEM_CONTAINER_UNIFORM));
    // How far, up and down.
    const auto at = [](float x, float y, float z) {
        return [=] {
            float *place = g_tied->m_frame->m_worldMatrix.m[3];
            place[0] = x, place[1] = y, place[2] = z;
        };
    };
    CHECK(Swap(at(2.4f, 0.0f, 2.4f)));
    CHECK(!Swap(at(2.6f, 0.0f, 2.6f)));
    CHECK(Swap(at(0.0f, -1.7f, 1.0f)));
    CHECK(!Swap(at(0.0f, -1.9f, 1.0f)));
    CHECK(!Swap(at(0.0f, 1.9f, 1.0f)));
}

// ---- what gives him away
float After(int action, const std::function<void()> &change = [] {})
{
    Clear();
    change();
    coop_disguise::OnAction(g_player, action);
    return g_player->m_disguise;
}

void TestActions()
{
    CHECK(After(CONTROLLER_ACTION_FIRE) == -30.0f);
    for (const int action : {CONTROLLER_ACTION_8, CONTROLLER_ACTION_MELEE_2, CONTROLLER_ACTION_START_THROW,
                             CONTROLLER_ACTION_START_THROW_2, CONTROLLER_ACTION_START_BELT_THROW})
        CHECK(After(action) == -10.0f);
    for (const int action : {CONTROLLER_ACTION_LOWER_WEAPON, CONTROLLER_ACTION_RAISE_WEAPON, CONTROLLER_ACTION_RELOAD,
                             CONTROLLER_ACTION_THROW, CONTROLLER_ACTION_EMPTY})
        CHECK(After(action) == 100.0f);
    CHECK(After(CONTROLLER_ACTION_FIRE, [] { g_option = false; }) == 100.0f);
    CHECK(After(CONTROLLER_ACTION_FIRE, [] { g_player->m_role = HUMAN_ROLE_ENEMY; }) == 100.0f);
}

// ---- the player's bar
int Level(float disguise)
{
    Clear();
    g_player->m_disguise = disguise;
    return coop_disguise::LevelOf(g_player);
}

void TestLevels()
{
    CHECK(Level(-30.0f) == 0);
    CHECK(Level(0.0f) == 0);
    CHECK(Level(0.5f) == 1);
    CHECK(Level(17.0f) == 2);
    CHECK(Level(50.0f) == 3);
    CHECK(Level(100.0f) == 6);
    CHECK(Level(250.0f) == 6);
    // Every one fits into the message types the original passes over, 25 to 31 in 5 bits.
    CHECK(CTRL_MSG_DISGUISE > CTRL_MSG_END);
    CHECK(CTRL_MSG_DISGUISE + coop_disguise::LEVELS - 1 < 1 << CTRL_MSG_TYPE_BITS);
    Clear();
    g_option = false;
    CHECK(coop_disguise::LevelOf(g_player) == 0);
    CHECK(coop_disguise::FromLevel(0) == 0.0f);
    CHECK(coop_disguise::FromLevel(3) == 50.0f);
    CHECK(coop_disguise::FromLevel(6) == 100.0f);
    CHECK(coop_disguise::FromLevel(9) == 100.0f);
}

}  // namespace

int main()
{
    TestOption();
    TestFriends();
    TestSwap();
    TestActions();
    TestLevels();
    std::printf("coop_disguise: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
