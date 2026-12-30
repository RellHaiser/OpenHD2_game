// The knife's takedown (game/knife_takedown.cpp), the knife's keys and the rate of fire (game/player_weapons.cpp): made-up
// soldiers and walls, the humans' and the engine's methods faked. MinGW; build.bat; run knife_takedown_test.exe ("knife_takedown: N
// checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <map>
#include <new>
#include <string>
#include <vector>

#define protected public
#define private public
#include "game/actors_module.h"
#include "game/camera_module.h"
#include "game/car.h"
#include "game/collision.h"
#include "game/combat_tables.h"
#include "game/controller_internal.h"
#include "game/fire_modes.h"
#include "game/first_person_view.h"
#include "game/game.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/human_controller.h"
#include "game/human_movement.h"
#include "game/improved_options.h"
#include "game/item_defs.h"
#include "game/items.h"
#include "game/knife_takedown.h"
#include "game/player_internal.h"
#include "game/profile.h"
#include "game/soldier_tables.h"
#include "game/world.h"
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

constexpr float DEGREE = 3.14159265f / 180.0f;

// A zeroed object without its constructor (its class is not linked).
template <class T> T *Raw()
{
    char *memory = static_cast<char *>(::operator new(sizeof(T) + 16));
    memory += (16 - reinterpret_cast<uintptr_t>(memory) % 16) % 16;
    std::memset(static_cast<void *>(memory), 0, sizeof(T));
    return reinterpret_cast<T *>(memory);
}

template <class F> int VirtualSlot(F f)
{
    union {
        F f;
        struct {
            uintptr_t ptr;
            ptrdiff_t adj;
        } s;
    } u;
    u.f = f;
    return static_cast<int>((u.s.ptr - 1) / sizeof(void *));
}

// ---- the humans
struct S_State {
    C_Item *hands = nullptr;
    S_vector facing = S_vector(0.0f, 0.0f, 1.0f);
    S_vector view = S_vector(0.0f, 0.0f, 1.0f);     // what the server knows of the aim
    int stance = 0;
    int climbing = 0;
    bool unconscious = false, surrendered = false, water = false, swimming = false, putAway = false;
    bool friendly = false;          // of the player's soldier
    bool friendOfPlayers = false;   // the player's soldier is its friend
};
std::map<const C_Human *, S_State> g_states;
std::map<const S_HumanBody *, const C_Human *> g_bodies;
C_Human *g_player;
std::vector<std::string> g_log;
int Count(const char *line)
{
    int n = 0;
    for (const std::string &l : g_log)
        n += l == line;
    return n;
}
const S_State &Of(const S_HumanBody *body) { return g_states[g_bodies[body]]; }

// ---- the walls: boxes, each with a type and flags; one-sided ones stop only what goes along +z
struct S_Wall {
    S_vector min, max;
    uint32_t type, flags;
    bool oneSided;
};
std::vector<S_Wall> g_walls;
S_CollisionVolume g_hit;
C_Actor *g_rayActor;            // what the original's ray along the aim hits
bool g_option;
bool g_cooperative;
S_vector4 g_aim;
bool g_canUseWeapon;
C_game *g_testGame;

float Part(const S_vector &v, int axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }

bool Crosses(const S_Wall &wall, const S_vector &from, const S_vector &dir)
{
    float in = 0.0f, out = 1.0f;
    for (int axis = 0; axis < 3; ++axis) {
        const float at = Part(from, axis), step = Part(dir, axis), low = Part(wall.min, axis), high = Part(wall.max, axis);
        if (std::fabs(step) < 1e-9f) {
            if (at < low || at > high)
                return false;
            continue;
        }
        const float a = (low - at) / step, b = (high - at) / step;
        in = std::fmax(in, std::fmin(a, b));
        out = std::fmin(out, std::fmax(a, b));
    }
    return in <= out;
}

}  // namespace

S_CollisionVolume *C_CollisionWorld::RayTest(const S_vector &from, const S_vector &dir, S_vector *, S_vector *,
                                             uint32_t excludeTypes, uint32_t excludeFlags) const
{
    for (const S_Wall &wall : g_walls) {
        if (!(wall.type & excludeTypes) && !(wall.flags & excludeFlags) && !(wall.oneSided && dir.z < 0.0f) &&
            Crosses(wall, from, dir))
            return &g_hit;
    }
    return nullptr;
}
S_CollisionVolume *C_CollisionWorld::RayTestDynamic(const S_vector &, const S_vector &, S_vector *, S_vector *, uint32_t,
                                                    uint32_t) const
{
    g_log.push_back("the original's ray");
    g_hit.actor = g_rayActor;
    return g_rayActor ? &g_hit : nullptr;
}

const S_vector &C_Human::GetViewDir() const { return g_states[this].view; }
const S_vector &C_Human::GetFacingDir() const { return g_states[this].facing; }
C_Item *C_Human::GetHandsItem() const { return g_states[this].hands; }
int C_Human::GetStance() const { return g_states[this].stance; }
bool C_Human::IsUnconscious() const { return g_states[this].unconscious; }
bool C_Human::IsSurrendered() const { return g_states[this].surrendered; }
bool C_Human::IsInWater() const { return g_states[this].water; }
bool C_Human::IsFriendOf(const C_Actor *other) const
{
    return this == g_player ? g_states[static_cast<const C_Human *>(other)].friendly : g_states[this].friendOfPlayers;
}
int S_HumanBody::GetClimbState() const { return Of(this).climbing; }
bool S_HumanBody::IsWorkState5() const { return Of(this).swimming; }
bool S_HumanBody::GetEquipmentFlag1() const { return Of(this).putAway; }
void S_HumanBody::RemoveCollision(bool) {}
void S_HumanBody::RestoreCollision(bool) {}
void C_Human::ExecuteBodyCommand(const S_BodyCommand &) { g_log.push_back("stab"); }
void C_Human::IssueCommand(const S_HumanCommand &command)
{
    g_log.push_back(command.type == HUMAN_COMMAND_BACKSTAB ? "takedown " + std::to_string(command.param1) : "command");
    m_controller->m_interaction = command.type;
}
void C_Human::SetDisguise(float) { g_log.push_back("disguise"); }
C_Item *C_Human::FindBeltItem(int) const { return nullptr; }
int C_Human::GetStaminaPercent() const { return 100; }
void C_HumanController::RaiseWeapon() { g_log.push_back("raise"); }
void C_HumanController::LowerWeapon() { g_log.push_back("lower"); }
void C_HumanController::UpdateHandsItem() { m_handsItem = m_human->GetHandsItem(); }
void C_PlayerController::SetViewMode(int) {}
bool C_FirstPersonView::CanUseWeapon() const { return g_canUseWeapon; }
S_vector4 C_FirstPersonView::GetAimDir() const { return g_aim; }
S_vector4 C_FirstPersonView::GetAimOrigin() const { return S_vector4(); }
void C_FirstPersonView::OnInventoryEvent(int, int) {}
bool C_game::IsFirstPersonView() const { return true; }
C_CameraModule *C_game::GetCameraModule() { return nullptr; }
C_game *GetGame() { return g_testGame; }
int g_sinceTick;                // of the mission's time
uint32_t GetShotTime() { return g_testGame->m_missionTime + static_cast<uint32_t>(g_sinceTick); }
void C_WeaponItem::PlayShotSound(C_Actor *, I3D_frame *, bool) { g_log.push_back("sound"); }
void C_WeaponItem::PlayEmptySound(C_Actor *) {}
int g_clicks;
void C_WeaponItem::PlayFireModeSound(C_Actor *) { ++g_clicks; }
I3D_frame *C_WeaponItem::GetShotDummy() { return nullptr; }
I3D_frame *C_Item::GetFrame(int) { return nullptr; }
// (Only the other weapons' code calls these.)
bool C_CameraModule::GetCameraDir(int, S_vector4 *) { return false; }
bool C_CameraModule::GetCameraPos(int, S_vector4 *) { return false; }
bool C_Car::IsDestroyed() const { return false; }
int C_GameProfile::GetDifficulty() const { return 0; }
const game_tables::S_Difficulty &game_tables::Difficulty(int)
{
    static const S_Difficulty NONE;
    return NONE;
}
const combat_tables::S_Shots &combat_tables::Shots()
{
    static const S_Shots NONE;
    return NONE;
}
const soldier_tables::S_Soldiers &soldier_tables::Soldiers()
{
    static const S_Soldiers NONE;
    return NONE;
}
bool C_GameProfile::IsCooperativeGame() const { return g_cooperative; }
C_Actor *C_ActorsModule::GetActorById(int id) const
{
    for (C_Actor *actor : m_actors) {
        if (actor && actor->m_netId == id)
            return actor;
    }
    return nullptr;
}
int GetCheatValue(int) { return 0; }
float RandFloat() { return 0.0f; }
void I3D_frame::UpdateWMatrixProc() {}
namespace improved {
bool KnifeTakedown() { return g_option; }
bool g_fireModes = true;
bool FireModes() { return g_fireModes; }
// (The hosted games' own setting; not set: as the one above.)
int g_coopOption = -1;
bool CoopKnifeTakedown() { return g_coopOption < 0 ? g_option : g_coopOption != 0; }
bool CarryBodies() { return false; }
bool CoopDisguise() { return false; }
bool Compass() { return false; }
bool SimulationFixes() { return false; }
bool ClimbVehicles() { return false; }
bool CheckTables() { return false; }
bool ModDownloads() { return false; }
}

namespace {

// ---- the scene
constexpr int KNIFE_GER = 56, KNIFE_GB = 57, EMPTY_HANDS = 65;
int g_behaviour = ITEM_BEHAVIOUR_MELEE;
int Behaviour() { return g_behaviour; }
void *g_defTable[32];

C_WeaponItem *Item(int typeId)
{
    g_defTable[VirtualSlot(&C_ItemDef::GetBehaviour)] = reinterpret_cast<void *>(&Behaviour);
    C_AnimatedItemDef *def = Raw<C_AnimatedItemDef>();
    *reinterpret_cast<void ***>(def) = g_defTable;
    C_WeaponComp *comp = Raw<C_WeaponComp>();
    comp->m_attackDelay = 1000.0f;
    def->m_component = comp;
    new (&def->m_rules) S_ItemRules();
    def->m_rules.takedown = typeId != EMPTY_HANDS;  // (items.toml)
    C_WeaponItem *item = Raw<C_WeaponItem>();
    item->m_kind = ITEM_KIND_WEAPON;
    item->m_typeId = typeId;
    item->m_def = def;
    return item;
}

float g_axes[CONTROL_COUNT], g_buttons[CONTROL_COUNT];

template <class T> C_Human *Soldier(int id, float x, float z, float y = 0.0f)
{
    C_Human *human = Raw<C_Human>();
    human->m_type = ACTOR_HUMAN;
    human->m_netId = id;
    human->m_frame = Raw<I3D_frame>();
    human->m_frame->m_frameFlags = 1;
    human->m_position = {x, y, z, 0.0f};
    human->m_stats[STAT_HEALTH] = 100;
    human->m_role = HUMAN_ROLE_ENEMY;
    T *controller = Raw<T>();
    controller->m_interaction = -1;
    controller->m_human = human;
    controller->m_moveFlags = MOVE_STANDING;
    controller->m_buttons = g_buttons;
    controller->m_axes = g_axes;
    human->m_controller = controller;
    g_states[human] = S_State();
    g_bodies[&human->m_body] = human;
    g_actorsModule.m_actors.push_back(human);
    return human;
}
C_Human *Enemy(int id, float x, float z, float y = 0.0f) { return Soldier<C_HumanController>(id, x, z, y); }

C_PlayerController *Player() { return static_cast<C_PlayerController *>(g_player->m_controller); }
S_State &State(C_Human *human) { return g_states[human]; }

void Aim(float yaw, float pitch = 0.0f)
{
    g_aim = {std::sin(yaw * DEGREE) * std::cos(pitch * DEGREE), std::sin(pitch * DEGREE),
             std::cos(yaw * DEGREE) * std::cos(pitch * DEGREE), 0.0f};
}

// The player at the origin with a knife out, not raised, looking along +z; nobody else.
void Clear()
{
    g_actorsModule.m_actors.clear();
    g_states.clear();
    g_bodies.clear();
    g_walls.clear();
    g_log.clear();
    g_rayActor = nullptr;
    g_option = true;
    g_cooperative = false;
    host_options::ReadRule(1);
    g_canUseWeapon = true;
    g_behaviour = ITEM_BEHAVIOUR_MELEE;
    g_gameRole = GAME_ROLE_LOCAL;
    g_mpSettings = Raw<S_MultiplayerSettings>();
    g_testGame = Raw<C_game>();
    g_testGame->m_firstPersonView = Raw<C_FirstPersonView>();
    g_testGame->m_missionTime = 5000;
    std::memset(g_axes, 0, sizeof g_axes);
    std::memset(g_buttons, 0, sizeof g_buttons);
    g_player = Soldier<C_PlayerController>(1, 0.0f, 0.0f);
    g_player->m_role = HUMAN_ROLE_PLAYER;
    State(g_player).hands = Item(KNIFE_GB);
    Aim(0.0f);
}

C_Human *Found() { return Player()->FindTakedownVictim(); }

// A key pressed for one frame and one tick (which of the two the game runs first differs); what happened, in order.
bool g_tickFirst;
std::string Press(int button)
{
    g_log.clear();
    std::memset(g_buttons, 0, sizeof g_buttons);
    if (button >= 0)
        g_buttons[button] = 1.0f;
    if (g_tickFirst)
        Player()->WeaponControls(16);
    Player()->UpdateWeaponReady(16);
    if (!g_tickFirst)
        Player()->WeaponControls(16);
    std::string all;
    for (const std::string &line : g_log)
        all += (all.empty() ? "" : ", ") + line;
    return all;
}

// ---- where the two stand
void TestPlace()
{
    Clear();
    C_Human *enemy = Enemy(7, 0.0f, 1.0f);
    CHECK(Found() == enemy);
    // The look up or down changes nothing (the original's test fails from about 37 degrees).
    for (float pitch = -80.0f; pitch <= 80.0f; pitch += 5.0f) {
        Aim(0.0f, pitch);
        CHECK(Found() == enemy);
    }
    Aim(0.0f);
    // Reach and height.
    const auto at = [&](float x, float y, float z) {
        enemy->m_position = {x, y, z, 0.0f};
        return Found() == enemy;
    };
    CHECK(at(0.0f, 0.0f, 1.39f));
    CHECK(!at(0.0f, 0.0f, 1.41f));
    CHECK(at(0.0f, 0.59f, 1.0f));
    CHECK(at(0.0f, -0.59f, 1.0f));
    CHECK(!at(0.0f, 0.61f, 1.0f));
    CHECK(!at(0.0f, -0.61f, 1.0f));
    CHECK(!at(0.0f, 3.0f, 0.2f));               // the floor above
    CHECK(!at(0.0f, 0.0f, 0.0f));               // no direction
    CHECK(!at(0.0f, 0.0f, -1.0f));              // at the player's back
    // Round the victim at 1 m, always turned to it: only from behind it, 36 degrees to each side.
    for (int angle = -180; angle < 180; angle += 3) {
        const float turn = static_cast<float>(angle);
        CHECK(at(std::sin(turn * DEGREE), 0.0f, std::cos(turn * DEGREE)) == false || std::abs(angle) <= 36);
        Aim(turn);
        CHECK(at(std::sin(turn * DEGREE), 0.0f, std::cos(turn * DEGREE)) == (std::abs(angle) <= 36));
        Aim(0.0f);
    }
    // Behind it but turned away.
    enemy->m_position = {0.0f, 0.0f, 1.0f, 0.0f};
    for (int angle = -180; angle < 180; angle += 3) {
        Aim(static_cast<float>(angle));
        CHECK((Found() == enemy) == (std::abs(angle) <= 36));
    }
    // Not numbers.
    const float nan = std::nanf("");
    Aim(0.0f);
    CHECK(!at(nan, 0.0f, 1.0f));
    CHECK(!at(0.0f, nan, 1.0f));
    enemy->m_position = {0.0f, 0.0f, 1.0f, 0.0f};
    State(enemy).facing = S_vector(0.0f, 1.0f, 0.0f);
    CHECK(!Found());
    State(enemy).facing = S_vector(nan, 0.0f, nan);
    CHECK(!Found());
}

// ---- which of several
void TestChoice()
{
    Clear();
    C_Human *aside = Enemy(7, 0.4f, 0.9f), *ahead = Enemy(8, 0.0f, 1.3f);
    CHECK(Found() == ahead);                    // the one aimed at, though further
    Aim(24.0f);
    CHECK(Found() == aside);
    Aim(0.0f);
    std::swap(g_actorsModule.m_actors[1], g_actorsModule.m_actors[2]);
    CHECK(Found() == ahead);                    // whatever the list's order
    C_Human *nearer = Enemy(9, 0.0f, 0.8f);
    CHECK(Found() == nearer);                   // in line: the nearer
    nearer->m_stats[STAT_HEALTH] = 0;
    CHECK(Found() == ahead);                    // one that cannot be does not hide the next
    g_actorsModule.m_actors.insert(g_actorsModule.m_actors.begin(), nullptr);
    CHECK(Found() == ahead);                    // (an empty player slot)
    C_Actor *other = Raw<C_Human>();
    other->m_type = ACTOR_CAR;
    g_actorsModule.m_actors.push_back(other);
    CHECK(Found() == ahead);
}

// ---- who
void TestVictim()
{
    const auto with = [](auto change) {
        Clear();
        C_Human *enemy = Enemy(7, 0.0f, 1.0f);
        change(enemy);
        return Found() == enemy;
    };
    CHECK(with([](C_Human *) {}));
    CHECK(!with([](C_Human *h) { h->m_stats[STAT_HEALTH] = 0; }));
    CHECK(with([](C_Human *h) { State(h).stance = HUMAN_STANCE_CROUCH; }));
    CHECK(!with([](C_Human *h) { State(h).stance = HUMAN_STANCE_PRONE; }));
    CHECK(!with([](C_Human *h) { State(h).unconscious = true; }));
    CHECK(!with([](C_Human *h) { State(h).surrendered = true; }));
    CHECK(!with([](C_Human *h) { State(h).water = true; }));
    CHECK(!with([](C_Human *h) { State(h).climbing = 1; }));
    CHECK(!with([](C_Human *h) { h->m_vehicle = h; }));
    CHECK(!with([](C_Human *h) { h->m_frame->m_frameFlags = 0; }));
    CHECK(!with([](C_Human *h) { h->m_controller = nullptr; }));
    // Allies, civilians: the original stabs them. A neutral one the mission set against the players may be.
    CHECK(!with([](C_Human *h) { State(h).friendly = State(h).friendOfPlayers = true; }));
    CHECK(!with([](C_Human *h) {
        State(h).friendly = State(h).friendOfPlayers = true;
        h->m_role = HUMAN_ROLE_NEUTRAL;
    }));
    CHECK(with([](C_Human *h) {
        State(h).friendly = true;
        h->m_role = HUMAN_ROLE_NEUTRAL;
    }));
    CHECK(!with([](C_Human *h) {
        State(h).friendly = true;
        h->m_role = HUMAN_ROLE_NPC_TEAM_5;
    }));
    // In disguise the player is the enemy's friend; the enemy is still the player's enemy.
    CHECK(with([](C_Human *h) { State(h).friendOfPlayers = true; }));
}

// ---- done crouching: a crouching victim's, with the option
void TestLow()
{
    Clear();
    C_Human *enemy = Enemy(7, 0.0f, 1.0f);
    CHECK(!knife_takedown::IsLow(enemy));
    State(enemy).stance = HUMAN_STANCE_PRONE;
    CHECK(!knife_takedown::IsLow(enemy));
    State(enemy).stance = HUMAN_STANCE_CROUCH;
    CHECK(knife_takedown::IsLow(enemy));
    State(g_player).stance = HUMAN_STANCE_CROUCH;       // the attacker's own does not matter
    CHECK(knife_takedown::IsLow(enemy));
    State(enemy).stance = HUMAN_STANCE_STAND;
    CHECK(!knife_takedown::IsLow(enemy));
    State(enemy).stance = HUMAN_STANCE_CROUCH;
    g_option = false;
    CHECK(!knife_takedown::IsLow(enemy));
    g_option = true;
    g_gameRole = GAME_ROLE_SERVER;
    CHECK(!knife_takedown::IsLow(enemy));
    Clear();
}

void TestAttacker()
{
    const auto with = [](auto change) {
        Clear();
        C_Human *enemy = Enemy(7, 0.0f, 1.0f);
        change(Player());
        return Found() == enemy;
    };
    CHECK(with([](C_PlayerController *) {}));
    CHECK(with([](C_PlayerController *c) { c->m_moveFlags = MOVE_CROUCHING; }));
    CHECK(with([](C_PlayerController *c) { c->m_moveFlags = MOVE_STANDING | MOVE_FORWARD | MOVE_PACE_MARCH; }));
    CHECK(!with([](C_PlayerController *c) { c->m_moveFlags = MOVE_LYING; }));
    CHECK(!with([](C_PlayerController *c) { c->m_moveFlags = MOVE_STANDING | MOVE_SWIMMING; }));
    CHECK(!with([](C_PlayerController *c) { c->m_interaction = HUMAN_COMMAND_HEAL; }));
    CHECK(!with([](C_PlayerController *) { g_player->m_stats[STAT_HEALTH] = 0; }));
    CHECK(!with([](C_PlayerController *) { g_player->m_vehicle = g_player; }));
    CHECK(!with([](C_PlayerController *) { g_player->m_carried = g_player; }));
    CHECK(!with([](C_PlayerController *) { State(g_player).unconscious = true; }));
    CHECK(!with([](C_PlayerController *) { State(g_player).climbing = 2; }));
    CHECK(!with([](C_PlayerController *) { State(g_player).swimming = true; }));
    CHECK(!with([](C_PlayerController *) { State(g_player).putAway = true; }));
    // The knife.
    CHECK(with([](C_PlayerController *) { State(g_player).hands = Item(KNIFE_GER); }));
    CHECK(!with([](C_PlayerController *) { State(g_player).hands = Item(EMPTY_HANDS); }));
    CHECK(!with([](C_PlayerController *) { State(g_player).hands = nullptr; }));
    CHECK(!with([](C_PlayerController *) { g_behaviour = ITEM_BEHAVIOUR_RIFLE; }));
    CHECK(!with([](C_PlayerController *) { static_cast<C_WeaponItem *>(State(g_player).hands)->m_time = 5001; }));
    CHECK(!with([](C_PlayerController *) { static_cast<C_WeaponItem *>(State(g_player).hands)->m_attackTime = 5001; }));
    CHECK(!with([](C_PlayerController *) { g_canUseWeapon = false; }));
    CHECK(!with([](C_PlayerController *c) { c->m_viewMode = C_PlayerController::VIEW_BINOCULARS; }));
    // The option, and network games.
    CHECK(!with([](C_PlayerController *) { g_option = false; }));
    CHECK(!with([](C_PlayerController *) { g_gameRole = GAME_ROLE_SERVER; }));
}

// ---- walls
void TestWalls()
{
    const auto blocked = [](float bottom, float top, uint32_t type, uint32_t flags = 0, bool oneSided = false,
                            float depth = 0.5f) {
        Clear();
        Enemy(7, 0.0f, 1.0f);
        g_walls.push_back({S_vector(-1.0f, bottom, depth), S_vector(1.0f, top, depth + 0.02f), type, flags, oneSided});
        return Found() == nullptr;
    };
    CHECK(blocked(0.0f, 3.0f, 0));
    CHECK(blocked(0.0f, 0.8f, 0));                              // a low wall
    CHECK(blocked(0.9f, 2.0f, 0));                              // over a gap
    CHECK(!blocked(0.0f, 0.2f, 0));                             // a step
    CHECK(!blocked(0.0f, 3.0f, 0, 0, false, 1.5f));             // behind the victim
    CHECK(!blocked(0.0f, 3.0f, 0, 0, false, -0.5f));            // behind the player
    CHECK(blocked(0.0f, 3.0f, 0, 0, true));                     // seen from one side only
    CHECK(!blocked(0.0f, 3.0f, 0, COLLISION_FLAG_BULLETS_PASS));   // leaves: soldiers walk through too
    CHECK(blocked(0.0f, 3.0f, 0, 0x800000));                    // what stops the player's soldiers only
    CHECK(blocked(0.0f, 3.0f, COLLISION_TYPE_ACTOR_DOOR));
    CHECK(blocked(0.0f, 3.0f, 0x201));                          // a vehicle
    CHECK(!blocked(0.0f, 3.0f, COLLISION_TYPE_ACTOR_DOOR | COLLISION_TYPE_LIGHT_OBJECT));   // an open door
    CHECK(!blocked(0.0f, 3.0f, 0x101));                         // humans
    CHECK(!blocked(0.0f, 3.0f, 0x102));
    CHECK(!blocked(0.0f, 3.0f, 0x10002));
    CHECK(!blocked(0.0f, 3.0f, COLLISION_TYPE_MINE));
    CHECK(!blocked(0.0f, 3.0f, 0, COLLISION_FLAG_WATER));
    // The other side of a one-sided wall.
    Clear();
    C_Human *enemy = Enemy(7, 0.0f, -1.0f);
    State(enemy).facing = S_vector(0.0f, 0.0f, -1.0f);
    Aim(180.0f);
    CHECK(Found() == enemy);
    g_walls.push_back({S_vector(-1.0f, 0.0f, -0.5f), S_vector(1.0f, 3.0f, -0.48f), 0, 0, true});
    CHECK(!Found());
}

// ---- the keys
void TestKeys()
{
    const char *const TAKEDOWN = "disguise, takedown 7, sound";
    for (const int button : {static_cast<int>(BUTTON_FIRE), static_cast<int>(BUTTON_7)}) {
        // The knife still lowered: at the first press, without raising it.
        Clear();
        Enemy(7, 0.0f, 1.0f);
        CHECK(Press(-1).empty());
        CHECK(Press(button) == TAKEDOWN);
        const C_WeaponItem *knife = static_cast<C_WeaponItem *>(State(g_player).hands);
        CHECK(knife->m_attackTime == 6000);
        // While it goes on, before the body has put the knife away and after: no second one, and the knife not raised.
        CHECK(Count("takedown 7") == 1);
        CHECK(Press(button).empty());
        State(g_player).putAway = true;
        CHECK(Press(BUTTON_FIRE).empty());
        CHECK(Press(BUTTON_7).empty());
        // Over: the next one.
        State(g_player).putAway = false;
        Player()->m_interaction = -1;
        CHECK(Press(BUTTON_7).empty());             // (the stab's own time)
        g_testGame->m_missionTime = 6000;
        CHECK(Press(button) == TAKEDOWN);
        // Raised.
        Clear();
        Enemy(7, 0.0f, 1.0f);
        Player()->m_weaponRaised = Player()->m_unknownAC = true;
        CHECK(Press(button) == TAKEDOWN);
    }
    // Nobody there: the fire key raises the knife, then stabs as before (no ray); the second key does nothing at all.
    Clear();
    C_Human *enemy = Enemy(7, 0.0f, 1.0f);
    State(enemy).facing = S_vector(0.0f, 0.0f, -1.0f);
    g_rayActor = enemy;
    CHECK(Press(BUTTON_7).empty());
    CHECK(Press(BUTTON_FIRE) == "raise");
    Player()->m_weaponRaised = Player()->m_unknownAC = true;
    CHECK(Press(BUTTON_7).empty());
    CHECK(static_cast<C_WeaponItem *>(State(g_player).hands)->m_attackTime == 0);
    CHECK(Press(BUTTON_FIRE) == "stab, sound");
    CHECK(static_cast<C_WeaponItem *>(State(g_player).hands)->m_attackTime == 6000);
    // Empty hands behind an enemy: a punch.
    Clear();
    Enemy(7, 0.0f, 1.0f);
    State(g_player).hands = Item(EMPTY_HANDS);
    Player()->m_weaponRaised = Player()->m_unknownAC = true;
    CHECK(Press(BUTTON_7).empty());
    CHECK(Press(BUTTON_FIRE) == "stab, sound");
}

// Without the option the original's: the ray along the aim, the pitch in the angle, the knife raised first.
void TestOriginal()
{
    Clear();
    g_option = false;
    g_rayActor = Enemy(7, 0.0f, 1.0f);
    CHECK(Press(BUTTON_7).empty());
    CHECK(Press(BUTTON_FIRE) == "raise");
    Player()->m_weaponRaised = Player()->m_unknownAC = true;
    CHECK(Press(BUTTON_7).empty());
    CHECK(Press(BUTTON_FIRE) == "the original's ray, disguise, takedown 7, sound");
    Clear();
    g_option = false;
    g_rayActor = Enemy(7, 0.0f, 1.0f);
    Player()->m_weaponRaised = Player()->m_unknownAC = true;
    Aim(0.0f, -45.0f);
    CHECK(Press(BUTTON_FIRE) == "the original's ray, stab, sound");
    // In a network game never the ray, nor by place outside co-op.
    g_testGame->m_missionTime = 9000;
    g_gameRole = GAME_ROLE_SERVER;
    Aim(0.0f);
    CHECK(Press(BUTTON_FIRE) == "stab, sound");
    g_option = true;
    CHECK(Player()->FindTakedownVictim() == nullptr);
}

// ---- co-op: whose option counts, and what the rules carry
constexpr uint32_t CLIENT = GAME_ROLE_CLIENT_TEST, SERVER = GAME_ROLE_SERVER, LISTENING = GAME_ROLE_SERVER | GAME_ROLE_CLIENT_TEST;

void TestRule()
{
    Clear();
    // Sent: the rule's own value, unless a co-op host has the option.
    g_option = false;
    for (const int value : {0, 1, 7, -1}) {
        CHECK(host_options::WriteRule(value, true) == value);
        CHECK(host_options::WriteRule(value, false) == value);
    }
    g_option = true;
    CHECK(host_options::WriteRule(1, false) == 1);
    const int sent = host_options::WriteRule(1, true);
    CHECK(sent != 0 && sent != 1 && sent > 0 && sent < 0x8000);     // (read as 16 bits, signed)
    // Read: a client goes by the host's, whatever its own; the rule keeps its value.
    g_cooperative = true;
    g_gameRole = CLIENT;
    for (const bool own : {false, true}) {
        g_option = own;
        CHECK(host_options::ReadRule(sent) == 1);
        CHECK(knife_takedown::IsOn());
        g_cooperative = false;
        CHECK(!knife_takedown::IsOn());
        g_cooperative = true;
        for (const int value : {0, 1, 7, -1}) {
            CHECK(host_options::ReadRule(sent) == 1);
            CHECK(host_options::ReadRule(value) == value);
            CHECK(!knife_takedown::IsOn());
        }
    }
    // Another option of the host's is not this one, and hides neither it nor the rule's value.
    for (int bits = 0; bits < 0x100; ++bits) {
        CHECK(host_options::ReadRule(0x4B00 | bits) == 1);
        CHECK(knife_takedown::IsOn() == ((bits & host_options::KNIFE_TAKEDOWN) != 0));
    }
    // A value near the mark is not one.
    for (const int value : {0x4A01, 0x4C01, 0x0B01, 0x01, 0x4B01 - 0x10000}) {
        CHECK(host_options::ReadRule(value) == value);
        CHECK(!knife_takedown::IsOn());
    }
    // The server by its own; single player too, whatever the last session's host had.
    host_options::ReadRule(sent);
    for (const uint32_t role : {SERVER, LISTENING, static_cast<uint32_t>(GAME_ROLE_LOCAL)}) {
        g_gameRole = role;
        g_option = true;
        CHECK(knife_takedown::IsOn());
        g_option = false;
        CHECK(!knife_takedown::IsOn());
    }
    // Single player and the games it hosts each by their own setting.
    for (const bool single : {false, true}) {
        for (const int hosted : {0, 1}) {
            g_option = single;
            improved::g_coopOption = hosted;
            g_gameRole = GAME_ROLE_LOCAL;
            CHECK(knife_takedown::IsOn() == single);
            CHECK((host_options::WriteRule(1, true) != 1) == (hosted != 0));
            for (const uint32_t role : {SERVER, LISTENING}) {
                g_gameRole = role;
                CHECK(knife_takedown::IsOn() == (hosted != 0));
            }
        }
    }
    improved::g_coopOption = -1;
    g_option = true;
    g_gameRole = SERVER;
    g_cooperative = false;
    CHECK(!knife_takedown::IsOn());
    Clear();
}

// ---- co-op: the keys of a client and of a listening host
void TestCoopKeys()
{
    for (const uint32_t role : {CLIENT, LISTENING}) {
        // (The server makes the noise; a client hears its own knife at once.)
        const std::string takedown = role == CLIENT ? "disguise, takedown 7, sound" : "disguise, takedown 7";
        for (const int button : {static_cast<int>(BUTTON_FIRE), static_cast<int>(BUTTON_7)}) {
            Clear();
            g_cooperative = true;
            g_gameRole = role;
            host_options::ReadRule(host_options::WriteRule(1, true));
            g_option = role != CLIENT;
            Enemy(7, 0.0f, 1.0f);
            CHECK(Press(button) == takedown);
            CHECK(Press(button).empty());
            Player()->m_interaction = -1;
            CHECK(Press(BUTTON_7).empty());
            g_testGame->m_missionTime = 6000;
            CHECK(Press(button) == takedown);
            // The host without it: raised, then an ordinary stab.
            Clear();
            g_cooperative = true;
            g_gameRole = role;
            g_option = role == CLIENT;
            Enemy(7, 0.0f, 1.0f);
            CHECK(Press(button) == (button == BUTTON_FIRE ? "raise" : ""));
            Player()->m_weaponRaised = Player()->m_unknownAC = true;
            CHECK(Press(button) == (button == BUTTON_FIRE ? "stab, sound" : ""));
        }
    }
    // Not while the player's spawn protection lasts.
    Clear();
    g_cooperative = true;
    g_gameRole = LISTENING;
    g_mpSettings->spawnProtection = 5;
    Enemy(7, 0.0f, 1.0f);
    g_player->m_aliveTime = 4999;
    CHECK(!Found());
    g_player->m_aliveTime = 5000;
    CHECK(Found());
    g_gameRole = GAME_ROLE_LOCAL;
    g_player->m_aliveTime = 0;
    CHECK(Found());
    // Never a player's soldier.
    Clear();
    C_Human *other = Enemy(7, 0.0f, 1.0f);
    CHECK(Found() == other);
    other->m_role = HUMAN_ROLE_PLAYER;
    CHECK(!Found());
}

// ---- co-op: what the server allows
void TestAllows()
{
    const auto with = [](auto change, int id = 7) {
        Clear();
        g_cooperative = true;
        g_gameRole = SERVER;
        C_Human *enemy = Enemy(7, 0.0f, 1.0f);
        change(enemy);
        int low = 5;
        const bool allowed = knife_takedown::Allows(g_player, id, low);
        CHECK(allowed ? low == (State(enemy).stance == HUMAN_STANCE_CROUCH) : low == 5);
        return allowed;
    };
    CHECK(with([](C_Human *) {}));
    CHECK(with([](C_Human *h) { State(h).stance = HUMAN_STANCE_CROUCH; }));
    CHECK(!with([](C_Human *h) { State(h).stance = HUMAN_STANCE_PRONE; }));
    CHECK(!with([](C_Human *) { g_option = false; }));
    CHECK(!with([](C_Human *) { g_cooperative = false; }));
    // Who: nobody of that number, no human, itself, a player's soldier, an ally, a dead one.
    CHECK(!with([](C_Human *) {}, 9));
    CHECK(!with([](C_Human *) {}, -1));
    CHECK(!with([](C_Human *) {}, 1));
    CHECK(!with([](C_Human *h) { h->m_type = ACTOR_DOOR; }));
    CHECK(!with([](C_Human *h) { h->m_role = HUMAN_ROLE_PLAYER; }));
    CHECK(!with([](C_Human *h) { State(h).friendly = State(h).friendOfPlayers = true; }));
    CHECK(!with([](C_Human *h) { h->m_stats[STAT_HEALTH] = 0; }));
    // The attacker: a knife in the hands, free, on its feet.
    CHECK(!with([](C_Human *) { State(g_player).hands = nullptr; }));
    CHECK(!with([](C_Human *) { State(g_player).hands = Item(EMPTY_HANDS); }));
    CHECK(!with([](C_Human *) { Player()->m_interaction = HUMAN_COMMAND_HEAL; }));
    CHECK(!with([](C_Human *) { Player()->m_moveFlags = MOVE_LYING; }));
    CHECK(!with([](C_Human *) { g_player->m_stats[STAT_HEALTH] = 0; }));
    // Not under its spawn protection.
    const auto aliveFor = [&](int time) {
        return with([=](C_Human *) {
            g_mpSettings->spawnProtection = 5;
            g_player->m_aliveTime = time;
        });
    };
    CHECK(!aliveFor(4999) && aliveFor(5000));
    // Where, with the allowance: further, higher and more aside than the keys ask, but not at will.
    const auto at = [&](float x, float z, float y = 0.0f) {
        return with([=](C_Human *h) { h->m_position = {x, y, z, 0.0f}; });
    };
    CHECK(at(0.0f, 2.1f));
    CHECK(!at(0.0f, 2.3f));
    CHECK(!at(0.0f, 40.0f));
    CHECK(at(0.0f, 1.0f, 0.9f) && at(0.0f, 1.0f, -0.9f));
    CHECK(!at(0.0f, 1.0f, 1.1f) && !at(0.0f, 1.0f, -1.1f));
    const auto turned = [&](float facing, float view) {
        return with([=](C_Human *h) {
            State(h).facing = State(h).view = S_vector(std::sin(facing * DEGREE), 0.0f, std::cos(facing * DEGREE));
            State(g_player).view = S_vector(std::sin(view * DEGREE), 0.0f, std::cos(view * DEGREE));
        });
    };
    CHECK(turned(55.0f, 0.0f) && turned(-55.0f, 0.0f) && turned(0.0f, 55.0f) && turned(0.0f, -55.0f));
    CHECK(!turned(65.0f, 0.0f) && !turned(-65.0f, 0.0f) && !turned(0.0f, 65.0f) && !turned(0.0f, -65.0f));
    CHECK(!turned(180.0f, 0.0f) && !turned(0.0f, 180.0f));
    // Its back as the clients see it (where it looks) or as the server has it.
    CHECK(with([](C_Human *h) { State(h).facing = S_vector(0.0f, 0.0f, -1.0f); }));
    CHECK(with([](C_Human *h) { State(h).view = S_vector(0.0f, 0.0f, -1.0f); }));
    // The keys: a client goes by where the victim looks, the others by its facing.
    const auto found = [](uint32_t role, float facing, float view) {
        Clear();
        g_cooperative = true;
        g_gameRole = role;
        host_options::ReadRule(host_options::WriteRule(1, true));
        C_Human *enemy = Enemy(7, 0.0f, 1.0f);
        State(enemy).facing = S_vector(0.0f, 0.0f, facing);
        State(enemy).view = S_vector(0.0f, 0.0f, view);
        return knife_takedown::FindVictim(g_player, S_vector(0.0f, 0.0f, 1.0f)) == enemy;
    };
    CHECK(found(CLIENT, -1.0f, 1.0f) && !found(CLIENT, 1.0f, -1.0f));
    for (const uint32_t role : {static_cast<uint32_t>(LISTENING), static_cast<uint32_t>(SERVER), static_cast<uint32_t>(GAME_ROLE_LOCAL)})
        CHECK(!found(role, -1.0f, 1.0f) && found(role, 1.0f, -1.0f));
    CHECK(!with([](C_Human *) { g_walls.push_back({S_vector(-1.0f, 0.0f, 0.5f), S_vector(1.0f, 3.0f, 0.52f), 0, 0, false}); }));
    // A low wall is the client's to see; one up to the chest, or a beam there, is not passed.
    const auto wall = [&](float low, float high) {
        return with([=](C_Human *) { g_walls.push_back({S_vector(-1.0f, low, 0.5f), S_vector(1.0f, high, 0.52f), 0, 0, false}); });
    };
    CHECK(wall(0.0f, 0.9f) && !wall(0.0f, 1.3f) && !wall(1.0f, 3.0f));
    // Someone else at it already; at another man, or at something else with this one: no matter.
    const auto another = [&](int command, bool same) {
        return with([=](C_Human *h) {
            C_Human *mate = Soldier<C_PlayerController>(2, 0.5f, 0.2f);
            mate->m_role = HUMAN_ROLE_PLAYER;
            mate->m_controller->m_interaction = command;
            mate->m_controller->m_interactionTarget = same ? h : mate;
        });
    };
    CHECK(!another(HUMAN_COMMAND_BACKSTAB, true));
    CHECK(another(HUMAN_COMMAND_BACKSTAB, false));
    CHECK(another(HUMAN_COMMAND_HEAL, true));
    Clear();
}

// ---- the rate of fire: how many shots in 10 s of the trigger held
int g_shots;
struct S_Fakes {
    float GetAmount() { return 30.0f; }
    C_Item *GetItem() { return State(g_player).hands; }
    int Fire(C_Actor *, const S_vector &, const S_vector &, uint32_t) { return ++g_shots; }
    void RequestAction(int, const S_vector4 *, const S_vector4 *, float, int, int) {}
    float GetAimBonus() { return 0.0f; }
    float GetAimedDispersion() { return 0.0f; }
};
template <class F> void *Address(F f)
{
    void *address;
    std::memcpy(&address, &f, sizeof address);
    return address;
}

// (With a fire mode the fire key goes down once and is held, and the mode's own delay is `modeDelay`.)
int ShotsIn10s(uint32_t role, float delay, int frame, bool held = true, int mode = FIRE_MODE_NONE, float modeDelay = 0.0f)
{
    Clear();
    g_gameRole = role;
    g_behaviour = held ? ITEM_BEHAVIOUR_SMG : ITEM_BEHAVIOUR_RIFLE;
    C_WeaponItem *gun = Item(KNIFE_GB);
    auto *comp = static_cast<C_WeaponComp *>(static_cast<C_AnimatedItemDef *>(gun->m_def)->m_component);
    comp->m_kind = ICK_FIREARM;
    comp->m_attackDelay = delay;
    S_ItemRules &rules = static_cast<C_AnimatedItemDef *>(gun->m_def)->m_rules;
    rules.automatic = held;
    if (mode != FIRE_MODE_NONE) {
        rules.fireModes[0] = FIRE_MODE_AUTOMATIC;
        rules.fireModes[1] = mode;
        rules.slowDelay = mode == FIRE_MODE_SLOW ? modeDelay : 1.0f;
        rules.singleDelay = mode == FIRE_MODE_SINGLE ? modeDelay : 1.0f;
        gun->m_fireModePlace = 1;
    }
    static void *itemTable[64], *controllerTable[128], *compTable[32], *handsTable[32];
    compTable[VirtualSlot(&C_WeaponComp::GetAimedDispersion)] = Address(&S_Fakes::GetAimedDispersion);
    *reinterpret_cast<void ***>(comp) = compTable;
    itemTable[VirtualSlot(&C_Item::GetAmount)] = Address(&S_Fakes::GetAmount);
    itemTable[VirtualSlot(&C_Item::Fire)] = Address(&S_Fakes::Fire);
    *reinterpret_cast<void ***>(gun) = itemTable;
    controllerTable[VirtualSlot(&C_HumanController::RequestAction)] = Address(&S_Fakes::RequestAction);
    controllerTable[VirtualSlot(&C_HumanController::GetAimBonus)] = Address(&S_Fakes::GetAimBonus);
    *reinterpret_cast<void ***>(Player()) = controllerTable;
    handsTable[VirtualSlot(&C_ItemContainer::GetItem)] = Address(&S_Fakes::GetItem);
    static void **hands = handsTable;
    static C_ItemContainer *containers[16];
    containers[ITEM_CONTAINER_HANDS] = reinterpret_cast<C_ItemContainer *>(&hands);
    g_player->m_containers = containers;
    State(g_player).hands = gun;
    Player()->m_weaponRaised = Player()->m_unknownAC = true;
    g_buttons[BUTTON_FIRE] = 1.0f;
    g_axes[AXIS_FIRE] = held ? 1.0f : 0.0f;
    const bool server = (role & GAME_ROLE_SERVER) != 0;
    const uint32_t start = g_testGame->m_missionTime;
    g_sinceTick = 0;
    g_shots = 0;
    // The frames as C_PlayerController::Tick and TickLocal have them.
    for (int now = 0; now < 10000; now += frame) {
        g_log.clear();
        Player()->m_handsItem = gun;
        if (!server) {
            g_testGame->m_missionTime = start + static_cast<uint32_t>(now);
            Player()->WeaponControls(frame);
        } else {
            const uint32_t tick = start + static_cast<uint32_t>(now / 100 * 100);
            const bool ticked = now == 0 || tick != g_testGame->m_missionTime;
            g_testGame->m_missionTime = tick;
            g_sinceTick = now % 100;
            if (Player()->FiresInFrames() || ticked)
                Player()->WeaponControls(frame);
        }
        if (mode != FIRE_MODE_NONE)
            g_buttons[BUTTON_FIRE] = 0.0f;
    }
    g_sinceTick = 0;
    return g_shots;
}

void TestRate()
{
    const auto about = [](int shots, double expected) { return std::fabs(shots - expected) <= 2.0; };
    for (const uint32_t role : {static_cast<uint32_t>(GAME_ROLE_LOCAL), CLIENT, LISTENING}) {
        for (const int frame : {2, 7, 16, 33}) {
            CHECK(about(ShotsIn10s(role, 75.0f, frame), 10000 / 75.0));     // 800 rounds a minute
            CHECK(about(ShotsIn10s(role, 50.0f, frame), 10000 / 50.0));     // 1200
            CHECK(about(ShotsIn10s(role, 133.0f, frame), 10000 / 133.0));   // 450
            CHECK(about(ShotsIn10s(role, 25.0f, frame), 10000 / 25.0));     // two in a frame of 33 ms
            CHECK(ShotsIn10s(role, 75.0f, frame, false) >= 130);            // (a key held down here for the test's sake)
        }
    }
    // A multiple of 100 as in the original: on the ticks of a server, by the frames of a client.
    for (const int frame : {2, 7, 16, 33}) {
        CHECK(about(ShotsIn10s(GAME_ROLE_LOCAL, 100.0f, frame), 100));
        CHECK(about(ShotsIn10s(GAME_ROLE_LOCAL, 200.0f, frame), 50));
        CHECK(about(ShotsIn10s(CLIENT, 100.0f, frame), 10000.0 / ((100 + frame - 1) / frame * frame)));
    }
}

void TestFireModes()
{
    const auto about = [](int shots, double expected) { return std::fabs(shots - expected) <= 2.0; };
    for (const uint32_t role : {static_cast<uint32_t>(GAME_ROLE_LOCAL), CLIENT, LISTENING}) {
        for (const int frame : {2, 7, 16, 33}) {
            // The BAR: 350 rounds a minute, between the ticks though its attack_delay is not.
            CHECK(about(ShotsIn10s(role, 100.0f, frame, true, FIRE_MODE_SLOW, 171.0f), 10000 / 171.0));
            // Slower, never faster.
            CHECK(about(ShotsIn10s(role, 133.0f, frame, true, FIRE_MODE_SLOW, 50.0f), 10000 / 133.0));
            // One for the press, however long it is held.
            CHECK(ShotsIn10s(role, 100.0f, frame, true, FIRE_MODE_SINGLE, 200.0f) == 1);
            CHECK(ShotsIn10s(role, 75.0f, frame, true, FIRE_MODE_SINGLE, 0.0f) == 1);
            // A weapon that is not automatic does not become it.
            CHECK(ShotsIn10s(role, 200.0f, frame, false, FIRE_MODE_SLOW, 0.0f) == 1);
        }
    }
    // With the option off as the item says.
    improved::g_fireModes = false;
    CHECK(about(ShotsIn10s(GAME_ROLE_LOCAL, 100.0f, 16, true, FIRE_MODE_SINGLE, 200.0f), 100));
    improved::g_fireModes = true;

    // The key: round the modes and back; nothing without a choice, at a vehicle's wheel, or with the option off.
    ShotsIn10s(GAME_ROLE_LOCAL, 100.0f, 33, true, FIRE_MODE_SINGLE, 200.0f);
    C_WeaponItem *gun = static_cast<C_WeaponItem *>(State(g_player).hands);
    S_ItemRules &rules = static_cast<C_AnimatedItemDef *>(gun->m_def)->m_rules;
    CHECK(GetFireMode(gun) == FIRE_MODE_SINGLE && GetPlayerShotDelay(gun) == 200);
    g_clicks = 0;
    Player()->SwitchFireMode();
    CHECK(GetFireMode(gun) == FIRE_MODE_AUTOMATIC && GetPlayerShotDelay(gun) == 100 && g_clicks == 1);
    Player()->SwitchFireMode();
    CHECK(GetFireMode(gun) == FIRE_MODE_SINGLE && g_clicks == 2);
    improved::g_fireModes = false;
    Player()->SwitchFireMode();
    CHECK(gun->m_fireModePlace == 1 && GetFireMode(gun) == FIRE_MODE_NONE && g_clicks == 2);
    improved::g_fireModes = true;
    rules.fireModes[1] = FIRE_MODE_NONE;
    Player()->SwitchFireMode();
    CHECK(gun->m_fireModePlace == 1 && GetFireMode(gun) == FIRE_MODE_AUTOMATIC && g_clicks == 2);
    g_behaviour = ITEM_BEHAVIOUR_MELEE;
    rules.fireModes[1] = FIRE_MODE_SINGLE;
    Player()->SwitchFireMode();
    CHECK(gun->m_fireModePlace == 1 && g_clicks == 2);
    State(g_player).hands = nullptr;
    Player()->SwitchFireMode();
    CHECK(g_clicks == 2);
}

}  // namespace

int main()
{
    new (&g_actorsModule.m_actors) std::vector<C_Actor *>();
    TestPlace();
    TestChoice();
    TestVictim();
    TestLow();
    TestAttacker();
    TestWalls();
    TestKeys();
    TestOriginal();
    TestRule();
    TestCoopKeys();
    TestAllows();
    TestRate();
    TestFireModes();
    g_tickFirst = true;
    TestKeys();
    TestOriginal();
    TestCoopKeys();
    std::printf("knife_takedown: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
