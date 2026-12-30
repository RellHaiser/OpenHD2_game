// The compass in network games (game/net_compass.cpp): made-up soldiers, walls and a radar, the humans' methods faked.
// MinGW; build.bat; run net_compass_test.exe ("net_compass: N checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <new>
#include <vector>

#define protected public
#define private public
#include "game/actors_module.h"
#include "game/collision.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/human_controller.h"
#include "game/human_internal.h"
#include "game/improved_options.h"
#include "game/interface.h"
#include "game/net_compass.h"
#include "game/profile.h"
#include "game/smoke.h"
#include "game/soldier_tables.h"
#include "game/sound_module.h"
#include "game/sound_table.h"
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
constexpr float FAR_VIEW = 400.0f;

// A zeroed object without its constructor (its class is not linked).
template <class T> T *Raw()
{
    char *memory = static_cast<char *>(::operator new(sizeof(T) + 16));
    memory += (16 - reinterpret_cast<uintptr_t>(memory) % 16) % 16;
    std::memset(static_cast<void *>(memory), 0, sizeof(T));
    return reinterpret_cast<T *>(memory);
}

struct S_State {
    bool unconscious = false, surrendered = false, friendly = false;
    S_vector view = S_vector(0.0f, 0.0f, 1.0f);
    float visibility = 100.0f;
};
std::map<const C_Human *, S_State> g_states;
bool g_option, g_cooperative;
int g_difficulty, g_rays;
float g_wall;               // a wall across at this z, up to g_wallTop
float g_wallTop;
C_Actor *g_wallActor;       // it is this vehicle's
S_CollisionVolume g_hit;
std::vector<C_Human *> g_blips;
alignas(16) unsigned char g_radar[sizeof(C_Radar)];

}  // namespace

// ---- the game's methods
bool C_Human::IsUnconscious() const { return g_states[this].unconscious; }
bool C_Human::IsSurrendered() const { return g_states[this].surrendered; }
bool C_Human::IsFriendOf(const C_Actor *other) const { return g_states[static_cast<const C_Human *>(other)].friendly; }
const S_vector &C_Human::GetViewDir() const { return g_states[this].view; }
float C_Human::GetVisibility() const { return g_states[this].visibility; }
bool C_GameProfile::IsCooperativeGame() const { return g_cooperative; }
int C_GameProfile::GetDifficulty() const { return g_difficulty; }
// (difficulty.toml's)
const game_tables::S_Difficulty &game_tables::Difficulty(int level)
{
    static S_Difficulty rules;
    rules.radar = level != 4;
    return rules;
}
// (ai.toml's)
const soldier_tables::S_Ai &soldier_tables::Ai()
{
    static S_Ai rules;
    rules.sight.playerRange = 1.4f;
    rules.sight.playerCosine = 0.5f;
    rules.hearing.deafenedTime = 250;
    rules.hearing.deafenedShare = 0.7f;
    return rules;
}
void C_Radar::ShowOnly(const std::vector<C_Human *> &humans) { g_blips = humans; }
S_CollisionVolume *C_CollisionWorld::RayTest(const S_vector &from, const S_vector &dir, S_vector *, S_vector *, uint32_t,
                                             uint32_t) const
{
    ++g_rays;
    if (dir.z == 0.0f)
        return nullptr;
    const float at = (g_wall - from.z) / dir.z;
    if (at < 0.0f || at > 1.0f || from.y + dir.y * at > g_wallTop)
        return nullptr;
    g_hit.actor = g_wallActor;
    g_hit.flags = g_wallActor ? COLLISION_FLAG_DYNAMIC : 0;
    return &g_hit;
}
// (smoke_test.cpp has the smoke itself; here it is across at this z.)
float g_smokeAt;
bool smoke::Blocks(const S_vector &from, const S_vector &to) { return (from.z < g_smokeAt) != (to.z < g_smokeAt); }
float RandFloat() { return 1.0f; }
void I3D_frame::UpdateWMatrixProc() {}
namespace improved {
bool KnifeTakedown() { return false; }
bool CoopKnifeTakedown() { return false; }
bool CarryBodies() { return false; }
bool CoopDisguise() { return false; }
bool Compass() { return g_option; }
bool SimulationFixes() { return false; }
bool ClimbVehicles() { return false; }
bool CheckTables() { return false; }
bool ModDownloads() { return false; }
}

namespace {

std::vector<C_Actor *> &Actors() { return g_actorsModule.m_actors; }

C_Human *Human(E_HumanRole role, int id, float x, float z)
{
    C_Human *human = Raw<C_Human>();
    human->m_type = ACTOR_HUMAN;
    human->m_netId = id;
    human->m_frame = human->m_bodyFrame = Raw<I3D_frame>();
    human->m_frame->m_frameFlags = 1;
    human->m_frame->m_worldMatrix.m[3][0] = x;
    human->m_frame->m_worldMatrix.m[3][1] = 1.0f;
    human->m_frame->m_worldMatrix.m[3][2] = z;
    human->m_stats[STAT_HEALTH] = 100;
    human->m_role = role;
    human->m_controller = Raw<C_HumanController>();
    human->m_controller->m_quietTime = 10000;
    Actors().push_back(human);
    return human;
}

C_Human *g_player, *g_mate, *g_guard;
net_compass::C_Spotter g_spotter;

// The player looks along +z at a guard 20 m away; a mate far behind looks away. A co-op client whose host has the compass.
void Clear(uint32_t role = CLIENT, bool cooperative = true)
{
    g_states.clear();
    Actors().clear();
    g_blips.clear();
    g_spotter.Clear();
    g_cooperative = cooperative;
    g_difficulty = 3;
    g_option = true;
    g_wall = -1000.0f;
    g_wallTop = 100.0f;
    g_wallActor = nullptr;
    g_smokeAt = -1000.0f;
    g_gameRole = SERVER;
    const int sent = host_options::WriteRule(1, cooperative);
    g_gameRole = role;
    host_options::ReadRule(sent);
    g_option = role != CLIENT;
    g_player = Human(HUMAN_ROLE_PLAYER, 0, 0.0f, 0.0f);
    g_mate = Human(HUMAN_ROLE_PLAYER, 1, 0.0f, -300.0f);
    g_states[g_mate].view = S_vector(0.0f, 0.0f, -1.0f);
    g_states[g_mate].friendly = true;
    g_guard = Human(HUMAN_ROLE_ENEMY, 40, 0.0f, 20.0f);
}

void Frames(int n = 10, bool carried = true)
{
    while (n-- > 0)
        g_spotter.Update(reinterpret_cast<C_Radar &>(g_radar), g_player, carried, FAR_VIEW);
}
bool Shown(const C_Human *human) { return std::count(g_blips.begin(), g_blips.end(), human) == 1; }

void TestOption()
{
    Clear();
    CHECK(net_compass::IsOn() && net_compass::IsFull());
    Clear(LISTENING);
    CHECK(net_compass::IsOn() && net_compass::IsFull());
    // The other games: the needle alone.
    Clear(CLIENT, false);
    CHECK(net_compass::IsOn() && !net_compass::IsFull());
    Frames();
    CHECK(g_blips.empty());
    Clear();
    host_options::ReadRule(1);
    CHECK(!net_compass::IsOn() && !net_compass::IsFull());
    // Single player has its own.
    Clear();
    g_option = true;
    g_gameRole = GAME_ROLE_LOCAL;
    CHECK(!net_compass::IsOn() && !net_compass::IsFull());
}

void TestRadar()
{
    Clear();
    Frames();
    CHECK(g_blips.size() == 2 && Shown(g_mate) && Shown(g_guard));
    // The player's own model is off in the first person view.
    Clear();
    g_player->m_frame->m_frameFlags = 0;
    Frames();
    CHECK(Shown(g_mate) && Shown(g_guard));
    // Behind the player: gone; what the mate sees counts too.
    g_states[g_player].view = S_vector(0.0f, 0.0f, -1.0f);
    Frames();
    CHECK(Shown(g_mate) && !Shown(g_guard));
    g_mate->m_frame->m_worldMatrix.m[3][2] = 40.0f;
    Frames();
    CHECK(Shown(g_guard));
    // Not what a dead mate saw, nor the dead mate.
    g_mate->m_stats[STAT_HEALTH] = 0;
    Frames(1);
    CHECK(!Shown(g_guard) && !Shown(g_mate));
    // A wall; one lower than the head; the enemy's own vehicle.
    Clear();
    g_wall = 10.0f;
    Frames();
    CHECK(!Shown(g_guard));
    g_wallTop = 1.1f;
    Frames();
    CHECK(Shown(g_guard));
    g_wallTop = 100.0f;
    Frames();
    CHECK(!Shown(g_guard));
    g_guard->m_vehicle = g_wallActor = g_mate;
    Frames();
    CHECK(Shown(g_guard));
    // Smoke between them, and behind him.
    Clear();
    Frames();
    g_smokeAt = 10.0f;
    Frames();
    CHECK(!Shown(g_guard));
    g_smokeAt = 30.0f;
    Frames();
    CHECK(Shown(g_guard));
    // How far: 1.4 times his visibility, and no further than the view.
    const auto at = [](float z, float visibility, float view) {
        Clear();
        g_guard->m_frame->m_worldMatrix.m[3][2] = z;
        g_states[g_guard].visibility = visibility;
        return net_compass::IsInView(g_player, g_guard, view);
    };
    CHECK(at(139.0f, 100.0f, FAR_VIEW));
    CHECK(!at(141.0f, 100.0f, FAR_VIEW));
    CHECK(!at(71.0f, 50.0f, FAR_VIEW));
    CHECK(!at(61.0f, 100.0f, 60.0f));
    // 60 degrees to each side.
    Clear();
    g_guard->m_frame->m_worldMatrix.m[3][0] = 33.0f;
    CHECK(net_compass::IsInView(g_player, g_guard, FAR_VIEW));
    g_guard->m_frame->m_worldMatrix.m[3][0] = 36.0f;
    CHECK(!net_compass::IsInView(g_player, g_guard, FAR_VIEW));
    // Who is not shown.
    Clear();
    Frames();
    g_states[g_guard].surrendered = true;
    Frames(1);
    CHECK(!Shown(g_guard));
    g_states[g_guard] = S_State();
    g_guard->m_role = HUMAN_ROLE_NEUTRAL;
    Frames();
    CHECK(!Shown(g_guard));
    g_guard->m_role = HUMAN_ROLE_ENEMY;
    g_guard->m_frame->m_frameFlags = 0;
    Frames();
    CHECK(!Shown(g_guard));
    // Without a compass, on the hardest difficulty, without a soldier: nobody.
    Clear();
    Frames();
    Frames(1, false);
    CHECK(g_blips.empty());
    Frames();
    CHECK(Shown(g_guard));
    g_difficulty = 4;
    Frames(1);
    CHECK(g_blips.empty());
    Clear();
    g_player = nullptr;
    Frames();
    CHECK(g_blips.empty());
}

void TestMany()
{
    // Six players and 60 enemies: few rays a frame, and everyone is found.
    Clear();
    for (int i = 2; i < 6; ++i)
        Human(HUMAN_ROLE_PLAYER, i, static_cast<float>(i), 0.0f);
    std::vector<C_Human *> guards;
    for (int i = 0; i < 60; ++i)
        guards.push_back(Human(HUMAN_ROLE_ENEMY, 100 + i, 0.0f, 30.0f + static_cast<float>(i)));
    int most = 0;
    for (int i = 0; i < 120; ++i) {
        g_rays = 0;
        Frames(1);
        most = std::max(most, g_rays);
    }
    CHECK(most > 0 && most <= net_compass::RAYS_A_FRAME);
    CHECK(std::all_of(guards.begin(), guards.end(), Shown));
    // All gone at once.
    Actors().resize(2);
    Frames(1);
    CHECK(g_blips.size() == 1 && Shown(g_mate));
}

void TestMarks()
{
    Clear();
    g_player->m_frame->m_frameFlags = 0;                // (the first person view)
    const auto marks = [](C_Actor *source, int chapter, float intensity = 0.1f) {
        S_HeardSound sound = {};
        sound.source = source;
        sound.chapter = chapter;
        sound.intensity = intensity;
        return net_compass::Marks(g_player, sound);
    };
    CHECK(marks(g_guard, SOUND_CHAPTER_PUPPET_MOVEMENT));
    CHECK(marks(g_guard, SOUND_CHAPTER_WEAPON_SHOOTING));
    CHECK(marks(g_guard, SOUND_CHAPTER_EXPLOSION));
    CHECK(marks(nullptr, SOUND_CHAPTER_EXPLOSION));
    for (const int chapter : {SOUND_CHAPTER_SPEECH, SOUND_CHAPTER_BULLET_HIT, SOUND_CHAPTER_INTERFACE})
        CHECK(!marks(g_guard, chapter));
    // His own and his mates'.
    for (const int chapter : {SOUND_CHAPTER_PUPPET_MOVEMENT, SOUND_CHAPTER_WEAPON_SHOOTING, SOUND_CHAPTER_EXPLOSION})
        CHECK(!marks(g_mate, chapter) && !marks(g_player, chapter));
    // Something else's (it has no side to ask for).
    g_mate->m_type = ACTOR_CAR;
    CHECK(marks(g_mate, SOUND_CHAPTER_EXPLOSION));
    // In a car no steps are heard.
    g_player->m_vehicle = g_mate;
    CHECK(!marks(g_guard, SOUND_CHAPTER_PUPPET_MOVEMENT) && marks(g_guard, SOUND_CHAPTER_WEAPON_SHOOTING));
    // Just after a shot of his own only the loud ones.
    g_player->m_vehicle = nullptr;
    g_player->m_controller->m_quietTime = 250;
    CHECK(!marks(g_guard, SOUND_CHAPTER_WEAPON_SHOOTING, 0.6f) && marks(g_guard, SOUND_CHAPTER_WEAPON_SHOOTING, 0.8f));
    g_player->m_controller->m_quietTime = 251;
    CHECK(marks(g_guard, SOUND_CHAPTER_WEAPON_SHOOTING, 0.6f));
    g_player->m_stats[STAT_HEALTH] = 0;
    CHECK(!marks(g_guard, SOUND_CHAPTER_WEAPON_SHOOTING, 1.0f));
}

}  // namespace

int main()
{
    new (&g_actorsModule.m_actors) std::vector<C_Actor *>();
    TestOption();
    TestRadar();
    TestMany();
    TestMarks();
    std::printf("net_compass: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
