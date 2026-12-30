// Smoke that cannot be seen through (game/smoke.cpp), and the soldiers' and dogs' sight with it (game/sight.cpp): made-up
// soldiers, frames and effects, the humans' methods faked. MinGW; build.bat; run smoke_test.exe ("smoke: N checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#define _strdup strdup
#endif

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <new>
#include <string>
#include <vector>

#define protected public
#define private public
#include "common/chunk.h"
#include "game/actor.h"
#include "game/collision.h"
#include "game/game.h"
#include "game/game_tables.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/melee_tracker.h"
#include "game/sight.h"
#include "game/smoke.h"
#include "ls3d/i3d.h"
#include "ls3d/rw_data.h"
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

// A zeroed object without its constructor (its class is not linked).
template <class T> T *Raw()
{
    char *memory = static_cast<char *>(::operator new(sizeof(T) + 16));
    memory += (16 - reinterpret_cast<uintptr_t>(memory) % 16) % 16;
    std::memset(static_cast<void *>(memory), 0, sizeof(T));
    return reinterpret_cast<T *>(memory);
}

// ---- the frames and the scene

uint32_t __stdcall F_Release(I3D_frame *frame) { return --frame->m_refCount; }
constexpr int EngineSlot(int off) { return I3D_SLOT_INDEX(off, 0x5C); }
std::vector<I3D_frame *> g_parts;                       // the body parts, everybody's
void __stdcall F_EnumFrames(I3D_frame *, I3D_ENUMPROC *callback, void *context, uint32_t, const char *)
{
    for (I3D_frame *part : g_parts)
        callback(part, context);
}

I3D_frame *Frame(const char *name, const S_vector &pos)
{
    static void *s_table[64];
    s_table[EngineSlot(0x00)] = reinterpret_cast<void *>(F_Release);
    s_table[EngineSlot(0x44)] = reinterpret_cast<void *>(F_EnumFrames);
    I3D_frame *frame = Raw<I3D_frame>();
    *reinterpret_cast<void ***>(frame) = s_table;
    frame->m_name = _strdup(name);
    frame->m_refCount = 1;
    frame->m_frameFlags = FRMFLAGS_WMATRIX_VALID;
    frame->m_worldMatrix(3) = pos;
    return frame;
}
void Move(I3D_frame *frame, const S_vector &pos) { frame->m_worldMatrix(3) = pos; }

struct S_FakeScene {
    void **table;
};
I3D_frame *g_named;                                     // the scene's one frame that is looked for
I3D_frame *__stdcall F_FindFrame(S_FakeScene *, const char *name, uint32_t)
{
    return g_named && std::strcmp(g_named->GetName(), name) == 0 ? g_named : nullptr;
}

alignas(16) unsigned char g_gameStorage[sizeof(C_game)];
uint32_t &Now() { return GetGame()->m_missionTime; }

std::map<int, game_tables::S_Smoke> g_smoke;
std::string g_file;
size_t g_at;

struct S_Seen {
    int found = 0, lost = 0;
};
std::map<const C_Actor *, S_Seen> g_events;
std::vector<const C_Actor *> g_ownTeam;
bool g_wall;

}  // namespace

// ---- the game's methods

C_game *GetGame() { return reinterpret_cast<C_game *>(g_gameStorage); }
void C_game::Print(const char *, ...) {}
const game_tables::S_Smoke *game_tables::Smoke(int effect)
{
    const auto one = g_smoke.find(effect);
    return one == g_smoke.end() ? nullptr : &one->second;
}
bool host_options::SimulationFixes() { return false; }
void I3D_frame::UpdateWMatrixProc() {}
void S_HumanBody::RemoveCollision(bool) {}
void S_HumanBody::RestoreCollision(bool) {}
bool C_Human::IsFriendOf(const C_Actor *other) const
{
    const auto isOwn = [](const C_Actor *one) { return std::find(g_ownTeam.begin(), g_ownTeam.end(), one) != g_ownTeam.end(); };
    return isOwn(this) == isOwn(other);
}
void C_Human::TestSightOfHuman(C_Human *, int *, float *visibility) { *visibility = 100.0f; }
void C_Human::TestSightOfMeleeTracker(C_Actor *, int *, float *visibility) { *visibility = 100.0f; }
void C_Human::OnSightEvent(int lost, int) { ++(lost ? g_events[this].lost : g_events[this].found); }
void C_MeleeTracker::TestSight(C_Actor *, int *status, float *visibility) { *status = 99, *visibility = 100.0f; }
void C_MeleeTracker::OnSightEvent(int lost, int) { ++(lost ? g_events[this].lost : g_events[this].found); }
// (A dog sees whom its ray meets.)
C_Actor *g_met;
S_CollisionVolume *C_CollisionWorld::RayTest(const S_vector &, const S_vector &, S_vector *, S_vector *, uint32_t, uint32_t) const
{
    static S_CollisionVolume hit;
    hit.flags = COLLISION_FLAG_DYNAMIC;
    hit.actor = g_met;
    return g_wall || g_met ? &hit : nullptr;
}
void C_CollisionWorld::SetIgnoredVolume(S_CollisionVolume *, int) {}
void C_CollisionWorld::SetIgnoredVolumes(S_CollisionVolume **, uint32_t, int) {}

int RW_DATA_CALL dtaOpen(const char *, bool) { g_at = 0; return 1; }
int RW_DATA_CALL dtaOpenWrite(const char *, int) { g_file.clear(); g_at = 0; return 1; }
bool RW_DATA_CALL dtaClose(int) { return true; }
int RW_DATA_CALL dtaSeek(int, int offset, int from)
{
    g_at = static_cast<size_t>(offset + (from == 0 ? 0 : from == 1 ? static_cast<int>(g_at) : static_cast<int>(g_file.size())));
    return static_cast<int>(g_at);
}
int RW_DATA_CALL dtaRead(int, void *data, int size)
{
    const int count = std::min(size, static_cast<int>(g_file.size()) - static_cast<int>(g_at));
    std::memcpy(data, g_file.data() + g_at, static_cast<size_t>(count));
    g_at += static_cast<size_t>(count);
    return count;
}
int RW_DATA_CALL dtaWrite(int, const void *data, int size)
{
    if (g_at + static_cast<size_t>(size) > g_file.size())
        g_file.resize(g_at + static_cast<size_t>(size));
    std::memcpy(&g_file[g_at], data, static_cast<size_t>(size));
    g_at += static_cast<size_t>(size);
    return size;
}

namespace {

constexpr int GRENADE = 7, ENDLESS = 8, THIN = 9, NO_SMOKE = 10;

void Reset()
{
    smoke::Clear();
    static void *s_sceneTable[128];
    static S_FakeScene s_scene = {s_sceneTable};
    s_sceneTable[EngineSlot(LS3D_ENGINE(0x7C, 0x78))] = reinterpret_cast<void *>(F_FindFrame);
    GetGame()->m_scene = reinterpret_cast<I3D_scene *>(&s_scene);
    Now() = 1000;
    g_named = nullptr;
    g_wall = false;
    g_met = nullptr;
    g_events.clear();
    g_smoke.clear();
    game_tables::S_Smoke one;
    one.radius = 4.0f;
    one.grow = 1000;
    one.hold = 10000;
    one.fade = 2000;
    one.seeThrough = 2.0f;
    g_smoke[GRENADE] = one;
    one.hold = -1;
    g_smoke[ENDLESS] = one;
    one.hold = 10000;
    one.seeThrough = 10.0f;
    g_smoke[THIN] = one;
}

// Whether two people 40 m apart, the origin in the middle between them, cannot see each other; `aside`: that far beside it.
bool Hidden(float aside = 0.0f) { return smoke::Blocks(S_vector(aside, 0.0f, -20.0f), S_vector(aside, 0.0f, 20.0f)); }

void TestLife()
{
    Reset();
    CHECK(!Hidden());
    smoke::Start(NO_SMOKE, S_vector(0.0f, 0.0f, 0.0f));
    Now() += 2000;
    CHECK(!Hidden());
    Now() = 1000;
    smoke::Start(GRENADE, S_vector(0.0f, 0.0f, 0.0f));
    CHECK(!Hidden());                                   // it has to grow: 1 m of 2 are enough
    Now() = 1200;
    CHECK(!Hidden());
    Now() = 1300;
    CHECK(Hidden());
    Now() = 2000;
    CHECK(Hidden() && Hidden(3.8f) && !Hidden(3.95f) && !Hidden(5.0f));
    Now() = 12000;
    CHECK(Hidden());
    // It fades: 8 m of it hide while a quarter of it is left.
    Now() = 13400;
    CHECK(Hidden());
    Now() = 13600;
    CHECK(!Hidden());
    Now() = 14000;
    CHECK(!Hidden());
    // It is over, not only invisible: the clock set back does not bring it again.
    Now() = 5000;
    CHECK(!Hidden());
    // A client's clock a little before the start.
    Reset();
    smoke::Start(GRENADE, S_vector(0.0f, 0.0f, 0.0f));
    Now() = 900;
    CHECK(!Hidden());
    Now() = 3000;
    CHECK(Hidden());
}

void TestWhere()
{
    Reset();
    smoke::Start(GRENADE, S_vector(0.0f, 0.0f, 0.0f));
    Now() += 1000;
    const S_vector middle(0.0f, 0.0f, 0.0f);
    // In it: one sees 2 m far. Before and behind it: everything on that side.
    CHECK(!smoke::Blocks(middle, S_vector(0.0f, 0.0f, 1.9f)) && smoke::Blocks(middle, S_vector(0.0f, 0.0f, 2.1f)));
    CHECK(smoke::Blocks(S_vector(0.0f, 0.0f, 20.0f), middle));
    CHECK(!smoke::Blocks(S_vector(0.0f, 0.0f, -20.0f), S_vector(0.0f, 0.0f, -4.5f)));
    CHECK(!smoke::Blocks(S_vector(0.0f, 0.0f, 4.5f), S_vector(0.0f, 0.0f, 20.0f)));
    CHECK(!smoke::Blocks(middle, middle));
    // Over it, and with its centre higher.
    CHECK(!smoke::Blocks(S_vector(0.0f, 5.0f, -20.0f), S_vector(0.0f, 5.0f, 20.0f)));
    g_smoke[GRENADE].height = 3.0f;
    CHECK(smoke::Blocks(S_vector(0.0f, 5.0f, -20.0f), S_vector(0.0f, 5.0f, 20.0f)));
    // Two thin ones, 8 m each, hide together.
    Reset();
    smoke::Start(THIN, S_vector(0.0f, 0.0f, -10.0f));
    Now() += 1000;
    CHECK(!Hidden());
    smoke::Start(THIN, S_vector(0.0f, 0.0f, 10.0f));
    Now() += 1000;
    CHECK(Hidden());
}

void TestScripts()
{
    Reset();
    I3D_frame *frame = Frame("vehicle", S_vector(0.0f, 0.0f, 0.0f));
    // It moves along with its frame.
    smoke::Start(GRENADE, frame);
    Now() += 1000;
    CHECK(Hidden() && frame->GetRefCount() == 2);
    Move(frame, S_vector(50.0f, 0.0f, 0.0f));
    CHECK(!Hidden() && Hidden(50.0f));
    smoke::Clear();
    CHECK(!Hidden(50.0f) && frame->GetRefCount() == 1);
    smoke::Start(GRENADE, static_cast<I3D_frame *>(nullptr));
    CHECK(smoke::StartIndexed(NO_SMOKE, frame, 5) == 5 && smoke::StartIndexed(NO_SMOKE, frame, -1) == -1 && frame->GetRefCount() == 1);
    // Its reference goes with it when its time is over.
    smoke::Start(GRENADE, frame);
    Now() += 20000;
    CHECK(!Hidden(50.0f) && frame->GetRefCount() == 1);
    // One without an end, until the script ends it: it stays where it is and fades.
    Reset();
    Move(frame, S_vector(0.0f, 0.0f, 0.0f));
    CHECK(smoke::StartIndexed(ENDLESS, frame, 5) == 5);
    Now() += 3000000;
    CHECK(Hidden());
    smoke::Finish(6);
    smoke::Finish(-1);
    CHECK(Hidden());
    smoke::Finish(5);
    CHECK(Hidden() && frame->GetRefCount() == 1);
    Move(frame, S_vector(50.0f, 0.0f, 0.0f));
    Now() += 1000;
    smoke::Finish(5);                                   // (not anew)
    CHECK(Hidden() && !Hidden(50.0f));
    Now() += 900;
    CHECK(!Hidden());
    // Ended while it grows: it grows no more.
    Reset();
    Move(frame, S_vector(0.0f, 0.0f, 0.0f));
    smoke::StartIndexed(ENDLESS, frame, 5);
    Now() += 500;
    smoke::Finish(5);
    Now() += 500;
    CHECK(Hidden() && !Hidden(2.5f));
    // Gone at once.
    Reset();
    smoke::StartIndexed(ENDLESS, frame, 5);
    smoke::StartIndexed(ENDLESS, frame, 6);
    Now() += 1000;
    smoke::Destroy(5);
    smoke::Destroy(5);
    CHECK(Hidden() && frame->GetRefCount() == 2);
    smoke::Destroy(6);
    CHECK(!Hidden() && frame->GetRefCount() == 1);
    // An effect that has not started has no smoke; on the dedicated server, which never has effects, the smoke has a handle.
    const int first = smoke::StartIndexed(ENDLESS, frame, -1), second = smoke::StartIndexed(ENDLESS, frame, -1);
    Now() += 1000;
#ifdef HD2_DEDICATED
    CHECK(first < -1 && second < -1 && first != second && Hidden());
    smoke::Finish(first);
    Now() += 5000;
    CHECK(Hidden());
    smoke::Destroy(second);
#else
    CHECK(first == -1 && second == -1);
#endif
    CHECK(!Hidden());
}

void Save()
{
    C_chunk chunk;
    chunk.Open("save", true);
    chunk.Begin(5);
    g_sightModule.SaveGame(chunk);
    chunk.Close();
}
void Load()
{
    C_chunk chunk;
    uint16_t id = 0;
    chunk.Open("save", false);
    chunk.Descend(id);
    g_sightModule.LoadGame(chunk);
    chunk.Close();
}

void TestSavedGames()
{
    // Without smoke the module's chunk is the original's, an empty one; reading one takes away what there is.
    Reset();
    Save();
    CHECK(g_file.size() == 6);
    smoke::Start(GRENADE, S_vector(0.0f, 0.0f, 0.0f));
    Now() += 1000;
    Load();
    CHECK(!Hidden());
    // One place, one frame with a handle, one ended by a script.
    Reset();
    I3D_frame *frame = Frame("barrel", S_vector(50.0f, 0.0f, 0.0f));
    I3D_frame *other = Frame("elsewhere", S_vector(-50.0f, 0.0f, 0.0f));
    g_named = frame;
    smoke::Start(GRENADE, S_vector(0.0f, 0.0f, 0.0f));
    smoke::StartIndexed(ENDLESS, frame, 5);
    smoke::StartIndexed(ENDLESS, other, 6);
    Now() += 1000;
    smoke::Finish(6);
    Now() += 1000;
    Save();
    smoke::Clear();
    CHECK(!Hidden() && !Hidden(50.0f));
    Load();
    CHECK(Hidden() && Hidden(50.0f) && Hidden(-50.0f));
    CHECK(frame->GetRefCount() == 2 && other->GetRefCount() == 1);
    Move(frame, S_vector(100.0f, 0.0f, 0.0f));
    CHECK(Hidden(100.0f) && !Hidden(50.0f));
    Now() += 1000;
    CHECK(!Hidden(-50.0f));
    Now() += 20000;
    CHECK(!Hidden() && Hidden(100.0f));
    smoke::Destroy(5);
    CHECK(!Hidden(100.0f) && frame->GetRefCount() == 1);
    // A frame that is not there: where it was. An effect that has no smoke any more: none.
    g_named = nullptr;
    Now() = 3000;
    Load();
    CHECK(Hidden() && Hidden(50.0f));
    g_smoke.erase(ENDLESS);
    Load();
    CHECK(Hidden() && !Hidden(50.0f));
}

C_Human *Human(E_HumanRole role, const S_vector &pos)
{
    C_Human *human = Raw<C_Human>();
    human->m_type = ACTOR_HUMAN;
    human->m_role = role;
    human->m_stats[STAT_HEALTH] = 100;
    human->m_frame = human->m_bodyFrame = Frame("human", pos);
    human->m_frame->m_data = Raw<S_FrameData>();
    human->m_frame->m_data->actor = human;
    return human;
}

void Seconds(int seconds)
{
    for (int i = 0; i < seconds * 10; ++i) {
        Now() += 100;
        g_sightModule.Tick(100);
    }
}

void TestSight()
{
    Reset();
    for (const char *part : {"d", "z", "i", "m", "q", "c", "f", "k", "o"})
        g_parts.push_back(Frame(part, S_vector(0.0f, 0.0f, 20.0f)));
    C_Human *guard = Human(HUMAN_ROLE_ENEMY, S_vector(0.0f, 0.0f, -20.0f)), *player = Human(HUMAN_ROLE_PLAYER, S_vector(0.0f, 0.0f, 20.0f));
    C_MeleeTracker *dog = Raw<C_MeleeTracker>();
    dog->m_type = ACTOR_MELEE_TRACKER;
    dog->m_frame = Frame("dog", S_vector(0.0f, 0.0f, -20.0f));
    dog->m_frame->m_data = Raw<S_FrameData>();
    dog->m_frame->m_data->actor = dog;
    g_ownTeam = {player};
    g_sightModule.RestartMission(true);
    const int guardId = g_sightModule.AddObserver(guard->m_frame, SIGHT_ALL), guardTarget = g_sightModule.AddTarget(guard->m_frame, SIGHT_ALL);
    g_sightModule.AddObserver(player->m_frame, SIGHT_ALL);
    const int playerTarget = g_sightModule.AddTarget(player->m_frame, SIGHT_ALL);
    CHECK(guardId >= 0 && guardTarget >= 0 && playerTarget >= 0);
    const auto seen = [&] { return g_sightModule.CanSee(guardId, playerTarget, nullptr, nullptr); };
    g_events.clear();
    Seconds(15);
    CHECK(seen() == 5 && g_events[guard].found == 1 && g_events[guard].lost == 0 && g_events[player].found == 1);
    // Smoke: all of him is out of view within two seconds, for both.
    smoke::Start(GRENADE, S_vector(0.0f, 0.0f, 0.0f));
    Seconds(3);
    CHECK(seen() == 0 && g_events[guard].lost == 1 && g_events[player].lost == 1);
    uint32_t parts = 1;
    g_sightModule.GetVisibleParts(guardId, playerTarget, &parts);
    CHECK(parts == 0 && !g_sightModule.TestNow(guardId, playerTarget));
    // It blows away.
    Seconds(20);
    CHECK(seen() == 5 && g_events[guard].found == 2 && g_events[guard].lost == 1);
    // Asked at once.
    g_sightModule.SetObserverState(guardId, SIGHT_OBSERVER_OFF);
    g_sightModule.SetObserverState(guardId, SIGHT_OBSERVER_ON);
    CHECK(g_sightModule.TestNow(guardId, playerTarget));

    // A dog, that has seen every part of him.
    const int dogId = g_sightModule.AddObserver(dog->m_frame, SIGHT_ALL);
    g_sightModule.AddTarget(dog->m_frame, SIGHT_ALL);
    g_met = player;
    g_events.clear();
    Seconds(15);
    CHECK(dogId >= 0 && g_events[dog].found == 1 && g_events[dog].lost == 0);
    smoke::Start(GRENADE, S_vector(0.0f, 0.0f, 0.0f));
    Seconds(3);
    CHECK(g_events[dog].lost == 1);
    Seconds(20);
    CHECK(g_events[dog].found == 2 && g_events[dog].lost == 1);

    // The mission's end and restart take the smoke away, on a client too.
    const auto start = [] {
        smoke::Start(GRENADE, S_vector(0.0f, 0.0f, 0.0f));
        Now() += 1000;
        return Hidden();
    };
    CHECK(start());
    g_sightModule.StopMission(false);
    CHECK(!Hidden() && start());
    g_sightModule.LoadMissionData(false);
    CHECK(!Hidden() && start());
    g_sightModule.FreeMissionData(false);
    CHECK(!Hidden() && start());
    g_sightModule.RestartMission(true);
    CHECK(!Hidden());
}

}  // namespace

int main()
{
    TestLife();
    TestWhere();
    TestScripts();
    TestSavedGames();
    TestSight();
    std::printf("smoke: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
