// Dogs in network games (game/melee_tracker*.cpp as they are: the server's AI, the client's copy) between two machines
// (two_machines.inc). MinGW; build_melee_tracker_net.bat; run melee_tracker_net_test.exe ("melee_tracker_net: N checks,
// 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#define protected public
#define private public
#include "common/chunk.h"
#include "game/actor_net.h"
#include "game/actors_module.h"
#include "game/app.h"
#include "game/camera_module.h"
#include "game/car.h"
#include "game/checkpoints.h"
#include "game/collision.h"
#include "game/controller_messages.h"
#include "game/game.h"
#include "game/geffects.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/human_movement.h"
#include "game/items.h"
#include "game/items_module.h"
#include "game/melee_tracker.h"
#include "game/pending.h"
#include "game/resource_cache.h"
#include "game/shots.h"
#include "game/sight.h"
#include "game/anim_table.h"
#include "game/soldier_tables.h"
#include "game/sound_module.h"
#include "game/team.h"
#include "ls3d/i3d.h"
#include "ls3d/igraph.h"
#include "ls3d/rw_data.h"
#include "net/bitstream.h"
#include "net/net_object.h"
#include "net/net_track.h"
#include "script/script.h"
#undef private
#undef protected

#include "two_machines.inc"

#if defined(__i386__)
#define THISCALL __attribute__((thiscall))
#else
#define THISCALL
#endif

namespace {

constexpr int ANIMS = 0x17;
constexpr int PLAYER_SLOT = 3;
constexpr uint32_t GROUND_MATERIAL = 2;
constexpr int FOOTSTEP_GROUP = 7;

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

// ---- animations: 1 s each, the walks and runs with a step every 200 ms, the lunges biting after 300 ms
struct S_FakeAnim {
    void **vt;
    int refs, playMode;
    const char *file;
    int id;
};
S_FakeAnim g_anims[ANIMS];
void *g_animVt[16];
uint32_t __stdcall F_AnimRelease(S_FakeAnim *) { return 1; }
int __stdcall F_AnimEnd(S_FakeAnim *) { return 1000; }

// ---- the dogs' models
struct S_Stage {
    S_FakeAnim *anim = nullptr;
    int time = 0;
    bool active = false;
    float weight = 0.0f;
};
struct S_FakeModel {
    S_Stage stages[8];
};
std::map<const void *, S_FakeModel> g_models;
std::map<const void *, I3D_CALLBACK *> g_callbacks;

void __stdcall F_SetCallback(I3D_frame *self, I3D_CALLBACK *callback, uint32_t) { g_callbacks[self] = callback; }
void __stdcall F_SetAnimation(I3D_frame *self, S_FakeAnim *anim, int stage, float weight, int)
{
    g_models[self].stages[stage] = {anim, 0, anim != nullptr, weight};
}
S_FakeAnim *__stdcall F_GetAnimation(I3D_frame *self, int stage) { return g_models[self].stages[stage].anim; }
void __stdcall F_StopAnimation(I3D_frame *self, int stage) { g_models[self].stages[stage].active = false; }
void __stdcall F_SetAnimWeight(I3D_frame *self, int stage, float weight) { g_models[self].stages[stage].weight = weight; }
float __stdcall F_GetAnimWeight(I3D_frame *self, int stage) { return g_models[self].stages[stage].weight; }
bool __stdcall F_IsAnimActive(I3D_frame *self, int stage) { return g_models[self].stages[stage].active; }
void __stdcall F_AdvanceStages(I3D_frame *self, const int *times)
{
    I3D_frame *note = FindIn(self, "a");
    for (int i = 0; i < 8; ++i) {
        S_Stage &stage = g_models[self].stages[i];
        if (!stage.anim || !stage.active)
            continue;
        const int before = stage.time;
        stage.time += times[i];
        const int id = stage.anim->id;
        const char *key = nullptr;
        if (id < 5 && before / 200 != stage.time / 200)
            key = "s";
        if ((id == 5 || id == 6) && before < 300 && stage.time >= 300)
            key = "a1";
        if (key && note && g_callbacks[note])
            g_callbacks[note](note, 1, reinterpret_cast<uintptr_t>(key), 0);
        if (stage.anim->playMode == I3DANIM_PLAY_ONCE && stage.time >= 1000)
            stage.active = false;
    }
}
void __stdcall F_SetJointOverrides(I3D_frame *, void *) {}

// The head look's.
struct S_FakeOverride {
    void **vt;
    int set, cleared;
};
struct S_FakeOverrideSet {
    void **vt;
    uint8_t pad[LS3D_OFFSET(0x8, 0x10) - sizeof(void *)];
    S_FakeOverride **items;
    uint8_t pad2[LS3D_OFFSET(0x10, 0x1C) - LS3D_OFFSET(0x8, 0x10) - sizeof(void *)];
    int count;
    S_FakeOverride *item;
};
void *g_overrideVt[8], *g_overrideSetVt[4];
int g_overrideSets;
void __stdcall F_OverrideClear(S_FakeOverride *self) { ++self->cleared; }
void __stdcall F_OverrideSetDir(S_FakeOverride *self, const S_vector &, float) { ++self->set; }
S_FakeOverride *__stdcall F_CreateOverride(void *) { return new S_FakeOverride{g_overrideVt, 0, 0}; }
S_FakeOverrideSet *__stdcall F_CreateOverrideSet(void *)
{
    auto *set = new S_FakeOverrideSet{};
    set->vt = g_overrideSetVt;
    ++g_overrideSets;
    return set;
}
uint32_t __stdcall F_SetRelease(S_FakeOverrideSet *self)
{
    delete self;
    --g_overrideSets;
    return 0;
}
void __stdcall F_SetAdd(S_FakeOverrideSet *self, S_FakeOverride *item, const char *)
{
    self->item = item;
    self->items = &self->item;
    self->count = 1;
}
void __stdcall F_SetRemove(S_FakeOverrideSet *self, S_FakeOverride *item)
{
    CHECK(self->item == item);
    self->count = 0;
    delete item;
}
I3D_frame *__stdcall F_GetSector(void *, const S_vector &) { return g_sector; }

// ---- the world
std::map<const S_Machine *, std::set<const S_CollisionVolume *>> g_volumes;
struct S_Sound {
    const S_Machine *machine;
    int chapter, group;
};
std::vector<S_Sound> g_soundLog;
int Sounds(const S_Machine &machine, int chapter, int group)
{
    int count = 0;
    for (const S_Sound &s : g_soundLog)
        count += s.machine == &machine && s.chapter == chapter && s.group == group;
    return count;
}
constexpr int CHAPTER_DOG = 0xB, BARK = 4, YELP = 2;

// ---- the player
C_Human *g_player;                                      // (the server's)
bool g_playerLeft;                                       // their soldier waits to be deleted
int g_bites;
void THISCALL F_HumanHit(C_Actor *, E_HitType type, float amount, const S_vector &, const S_vector &, C_Actor *, T_ActorArg)
{
    ++g_bites;
    CHECK(type == HIT_MELEE_TRACKER_BITE);
    CHECK_NEAR(amount, 50.0, 0.001);
    CHECK(g_gameRole & GAME_ROLE_SERVER);
}
void F_NotFaked()
{
    std::printf("FAIL: a method of the soldier's that is not faked\n");
    std::exit(1);
}
C_Human *Player(const S_vector &at)
{
    static void *vt[128];
    for (void *&slot : vt)
        slot = reinterpret_cast<void *>(F_NotFaked);
    vt[VirtualSlot(&C_Actor::Hit)] = reinterpret_cast<void *>(F_HumanHit);
    char *memory = static_cast<char *>(::operator new(sizeof(C_Human) + 16));
    memory += (16 - reinterpret_cast<uintptr_t>(memory) % 16) % 16;
    std::memset(static_cast<void *>(memory), 0, sizeof(C_Human));
    C_Human *human = reinterpret_cast<C_Human *>(memory);
    *reinterpret_cast<void ***>(human) = vt;
    human->m_type = ACTOR_HUMAN;
    human->m_netId = PLAYER_SLOT;
    human->m_role = HUMAN_ROLE_PLAYER;
    human->m_stats[STAT_HEALTH] = 100;
    human->m_position = {at.x, at.y, at.z, 1.0f};
    human->m_frame = NewFrame(FRAME_MODEL, "player", at, Identity(), Box(S_vector(0.3f, 1, 0.3f)), "", g_sector);
    return human;
}

// ---- the effects: only FadeInModel is called
void THISCALL F_FadeInModel(void *, I3D_frame *, int, bool) {}
void *g_effectsVt[64];
void *g_effects = g_effectsVt;

// A dog at the origin, facing +z.
struct S_Dog {
    I3D_frame *root;
    C_MeleeTracker *actor;
    S_Machine *machine;

    explicit S_Dog(S_Machine &on) : machine(&on)
    {
        root = NewFrame(FRAME_MODEL, "dog", S_vector(0, 0, 0), Identity(), Box(S_vector(0.3f, 0.5f, 0.7f)), "", g_sector);
        for (const char *bone = "bcdefghijklmnopqrstuvwxy"; *bone; ++bone)
            NewFrame(FRAME_DUMMY, std::string(1, *bone), S_vector(0, 0.5f, 0.3f), Identity(), Box(S_vector(0.1f, 0.1f, 0.1f)), "", root);
        for (const char *name : {"a", "anim2"})
            NewFrame(FRAME_DUMMY, name, S_vector(0, 0, 0), Identity(), Box(S_vector(0.1f, 0.1f, 0.1f)), "", root);
        float z = 0.3f;
        for (const char *name : {"col dummy1", "col dummy2", "col dummy"}) {
            NewFrame(FRAME_DUMMY, name, S_vector(0, 0.4f, z), Identity(), Box(S_vector(0.2f, 0.2f, 0.2f)), "", root);
            z -= 0.3f;
        }
        g_models[root] = S_FakeModel();
        On(on);
        actor = new C_MeleeTracker();
        actor->SetFrame(root);
        actor->SetNetId(ACTOR_ID);
        S_FrameData data = {};
        data.actor = actor;
        SetFrameData(root, data);
        // (The table as loaded: LoadAnimTable reads the game's file.)
        for (int i = 0; i < ANIMS; ++i) {
            g_anims[i] = {g_animVt, 1, 0, "", i};
            const float speed = i == 0 || i == 2 ? 5.0f : i == 1 || i == 3 || i == 4 ? 1.5f : 0.0f;
            g_meleeTrackerAnims[i] = {reinterpret_cast<I3D_animation_set *>(&g_anims[i]), 200, speed};
        }
    }
    void Start()
    {
        On(*machine);
        if (g_gameRole & GAME_ROLE_SERVER)
            actor->StartMission(true);
        if (g_gameRole & GAME_ROLE_CLIENT)
            actor->StartMission(false);
        if (g_gameRole & GAME_ROLE_SERVER)
            actor->SetOptimizedController(true);        // (it runs on a flat ground: rays only)
    }
    void Frame(int ms)
    {
        On(*machine);
        actor->Update(ms);
    }
    void Tick(int ms)
    {
        On(*machine);
        actor->Tick(ms);
    }
    S_vector Pos() const { return root->GetWorldPos(); }
    int Animation() const { return actor->m_movement.m_364; }
    size_t Volumes() const { return g_volumes[machine].size(); }
    ~S_Dog()
    {
        On(*machine);
        actor->StopMission((g_gameRole & GAME_ROLE_SERVER) != 0);
        delete actor;
    }
};

void Fresh()
{
    g_server.role = GAME_ROLE_SERVER;
    g_server.slot = -1;
    Connect(g_server);
    Connect(g_client);
    Connect(g_late);
    g_volumes.clear();
    g_soundLog.clear();
    g_player = nullptr;
    g_bites = 0;
    std::srand(1);
}

uint32_t g_now = 1000;

struct S_Seen {                                         // what a run came to
    float apart = 0.0f;                                 // the dogs, at most
    std::set<int> serverAnims, clientAnims;
};

// `ms` of the game: the client at 50 frames a second with ticks of 100 ms, the server's ticks of 100 ms (a dedicated server's:
// its frame in the tick), its messages and places at once.
S_Seen Run(S_Dog &server, S_Dog &client, int ms)
{
    S_Seen seen;
    for (int t = 0; t < ms; t += 100) {
        for (int i = 0; i < 5; ++i) {
            g_now += 20;
            SetGameTime(g_now);
            client.Frame(20);
        }
        client.Tick(100);
        server.Tick(100);
        server.Frame(100);
        Deliver(*server.machine, *client.machine, client.actor);
        server.machine->sent.clear();
        SendPlaces(*client.machine, *server.machine);
        SendPlaces(*server.machine, *client.machine);
        seen.serverAnims.insert(server.Animation());
        seen.clientAnims.insert(client.Animation());
        seen.apart = std::fmax(seen.apart, (server.Pos() - client.Pos()).Magnitude());
        CHECK(client.Animation() == server.Animation());
    }
    CHECK(client.machine->sent.empty());
    return seen;
}

void TestNeverBound()
{
    // A client's dog in a 1.12 network game, and one whose mission did not start: nothing, and no crash.
    Fresh();
    S_Dog dog(g_client);
    On(g_client);
    dog.Tick(100);
    dog.Frame(20);
    dog.actor->RestartMission(true);
    dog.actor->StopMission(false);
    CHECK(dog.Volumes() == 0);
}

void TestClientSetUp()
{
    Fresh();
    S_Dog client(g_client);
    client.Start();
    CHECK(client.actor->m_ai && client.actor->m_ai->GetMode() == 7);
    CHECK(client.Volumes() == 5);                       // solid
    CHECK(client.actor->m_place.IsOn());
    CHECK(client.actor->m_sightObserverId == -1 && client.actor->m_sightId == -1 && client.actor->m_soundListener == -1);
    CHECK(client.actor->IsAlive());
    // A listen server sets up one time.
    g_server.role = GAME_ROLE_SERVER | GAME_ROLE_CLIENT;
    g_server.slot = 0;
    const int sets = g_overrideSets;
    S_Dog host(g_server);
    host.Start();
    CHECK(host.Volumes() == 5);
    CHECK(g_overrideSets == sets + 1);
    CHECK(host.actor->m_ai->GetMode() == 4);
}

void TestAttack()
{
    // The server's dog hears a player, runs to them and bites; the client's does the same and bites nobody.
    Fresh();
    S_Dog server(g_server), client(g_client);
    server.Start();
    client.Start();
    S_Seen idle = Run(server, client, 1000);
    CHECK(server.Pos().Magnitude() < 0.01f);
    g_player = Player(S_vector(1.0f, 0, 3.5f));
    const S_Seen seen = Run(server, client, 8000);
    CHECK(g_bites > 0);
    CHECK(seen.serverAnims.count(5) || seen.serverAnims.count(6));
    CHECK(seen.serverAnims == seen.clientAnims);
    CHECK((server.Pos() - S_vector(0, 0, 0)).Magnitude() > 1.0f);
    CHECK(seen.apart < 1.6f);
    CHECK_NEAR(client.root->GetWorldDir().x, server.root->GetWorldDir().x, 0.15);
    CHECK_NEAR(client.root->GetWorldDir().z, server.root->GetWorldDir().z, 0.15);
    // The collision goes with it.
    const S_CollisionVolume *volume = client.actor->m_movement.m_volumeB[1];
    CHECK_NEAR(volume->center.x, client.Pos().x, 0.4);
    CHECK_NEAR(volume->center.z, client.Pos().z, 0.4);
}

void TestVoice()
{
    Fresh();
    S_Dog server(g_server), client(g_client);
    server.Start();
    client.Start();
    Run(server, client, 500);
    On(g_server);
    server.actor->SendVoice(false);
    server.actor->SendVoice(true);
    CHECK(Sounds(g_client, CHAPTER_DOG, BARK) == 0);
    CHECK(Deliver(g_server, g_client, client.actor) == 2);
    CHECK(Sounds(g_client, CHAPTER_DOG, BARK) == 1);
    CHECK(Sounds(g_client, CHAPTER_DOG, YELP) == 1);
    // Told to bark (the movement's mode 4 out of a lying dog's animations).
    g_soundLog.clear();
    g_server.sent.clear();
    On(g_server);
    C_MeleeTrackerMovement &body = server.actor->m_movement;
    body.m_364 = 2;
    body.m_modePriority = 0;
    body.SetMode(4, 1);
    body.BuildSequence();
    CHECK(Sounds(g_server, CHAPTER_DOG, BARK) == 1);
    Deliver(g_server, g_client, client.actor);
    CHECK(Sounds(g_client, CHAPTER_DOG, BARK) == 1);
    // An animation out of the table: nothing.
    C_NetMessage bad;
    bad.WriteBits(0, 2);
    bad.WriteBits(0x1F, 5);
    bad.ResetPosition();
    On(g_client);
    const int was = client.Animation();
    client.actor->OnMessage(&bad);
    CHECK(client.Animation() == was);
}

void Shoot(S_Dog &server, float amount)
{
    On(g_server);
    const S_vector at = server.Pos(), dir(0, 0, 1);
    server.actor->Hit(HIT_BULLET, amount, at + S_vector(0, 0.5f, 0.3f), dir, g_player, 0);
}

void TestWoundAndDeath()
{
    Fresh();
    S_Dog server(g_server), client(g_client);
    server.Start();
    client.Start();
    Run(server, client, 1000);
    // A client's own shots do nothing.
    On(g_client);
    client.actor->Hit(HIT_BULLET, -1.0f, S_vector(0, 0, 0), S_vector(0, 0, 1), nullptr, 0);
    CHECK(client.actor->IsAlive());
    const int full = server.actor->m_stats.health;
    Shoot(server, 40.0f);
    CHECK(server.actor->m_stats.health < full && server.actor->IsAlive());
    Run(server, client, 1500);
    CHECK(client.actor->m_stats.health == server.actor->m_stats.health);
    g_soundLog.clear();
    Shoot(server, -1.0f);
    const S_Seen seen = Run(server, client, 4000);
    CHECK(!client.actor->IsAlive());
    CHECK(MeleeTrackerAnimClass(client.Animation()) == 5);
    CHECK(server.Volumes() == 3 && client.Volumes() == 3);   // (nobody is stopped by the body)
    CHECK(Sounds(g_client, CHAPTER_DOG, YELP) == 1);
    CHECK(Sounds(g_server, CHAPTER_DOG, YELP) == 1);
    CHECK(seen.apart < 0.2f);
    CHECK((client.Pos() - server.Pos()).Magnitude() < 0.02f);   // (it slid a metre)
    // Shot again: nothing more.
    Shoot(server, -1.0f);
    CHECK(g_server.sent.empty());

    // Who joins now sees it lie, without a sound.
    g_soundLog.clear();
    S_Dog late(g_late);
    late.Start();
    CHECK(Join(g_server, server.actor, g_late, late.actor) == 38);
    CHECK(!late.actor->IsAlive());
    CHECK(late.Animation() == server.Animation());
    CHECK(late.Volumes() == 3);
    bool lying = false;
    for (const S_Stage &stage : g_models[late.root].stages)
        lying = lying || (stage.anim && stage.anim->id == server.Animation() && stage.time >= 1000 && stage.weight == 1.0f);
    CHECK(lying);
    for (int i = 0; i < 50; ++i) {
        late.Frame(20);
        if (i % 5 == 4)
            late.Tick(100);
    }
    CHECK(MeleeTrackerAnimClass(late.Animation()) == 5);
    CHECK(Sounds(g_late, CHAPTER_DOG, YELP) == 0);
}

// (Port) Ground that hurts dogs, by its material's rules: on the server alone, as long as it lasts; -1 kills.
void TestDamagingGround()
{
    Fresh();
    S_Dog server(g_server), client(g_client);
    server.Start();
    client.Start();
    Run(server, client, 1000);
    float &damage = g_materialRules[GROUND_MATERIAL].dogGroundDamage;
    const int full = server.actor->m_stats.health;
    damage = 0.05f;
    Run(server, client, 500);
    const int hurt = server.actor->m_stats.health;
    CHECK(hurt < full && server.actor->IsAlive() && client.actor->m_stats.health == hurt);
    damage = 0.0f;
    Run(server, client, 500);
    CHECK(server.actor->m_stats.health == hurt);
    damage = -1.0f;
    Run(server, client, 500);
    CHECK(!server.actor->IsAlive() && !client.actor->IsAlive());
    damage = 0.0f;
}

void TestLateJoinerAlive()
{
    Fresh();
    S_Dog server(g_server), client(g_client);
    server.Start();
    client.Start();
    g_player = Player(S_vector(1.0f, 0, 3.5f));
    Run(server, client, 4000);
    Shoot(server, 20.0f);
    Run(server, client, 300);
    S_Dog late(g_late);
    late.Start();
    Join(g_server, server.actor, g_late, late.actor);
    CHECK(late.actor->m_stats.health == server.actor->m_stats.health);
    CHECK(late.Animation() == server.Animation());
    CHECK(Sounds(g_late, 0, FOOTSTEP_GROUP) == 0);      // (the steps up to now are not heard)
    // (From where the mission has it to its place, whole once a second; as a car, it goes there when that is less than 3 m.)
    Run(server, late, 4000);
    CHECK((late.Pos() - server.Pos()).Magnitude() < 0.3f);
    CHECK_NEAR(late.root->GetWorldDir().x, server.root->GetWorldDir().x, 0.05);
}

void TestOptimized()
{
    // Taken out of the simulation by a script, and put back.
    Fresh();
    S_Dog server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.actor->SetOptimized(true);
    CHECK(g_server.sent.size() == 1);
    server.actor->SetOptimized(true);
    CHECK(g_server.sent.size() == 1);
    Run(server, client, 500);
    CHECK(client.actor->m_optimized && !client.root->IsOn() && client.Volumes() == 0);
    {
        S_Dog late(g_late);
        late.Start();
        Join(g_server, server.actor, g_late, late.actor);
        CHECK(late.actor->m_optimized && !late.root->IsOn() && late.Volumes() == 0);
    }
    // (The late dog's end released the table.)
    for (int i = 0; i < ANIMS; ++i)
        g_meleeTrackerAnims[i] = {reinterpret_cast<I3D_animation_set *>(&g_anims[i]), 200, i == 0 || i == 2 ? 5.0f : 0.0f};
    On(g_server);
    server.actor->SetOptimized(false);
    Run(server, client, 500);
    CHECK(!client.actor->m_optimized && client.root->IsOn() && client.Volumes() == 5);
}

void TestRestart()
{
    Fresh();
    S_Dog server(g_server), client(g_client);
    server.Start();
    client.Start();
    g_player = Player(S_vector(1.0f, 0, 3.5f));
    Run(server, client, 5000);
    CHECK(server.Pos().Magnitude() > 1.0f);
    Shoot(server, -1.0f);
    Run(server, client, 1500);
    CHECK(!client.actor->IsAlive());
    g_player = nullptr;
    On(g_server);
    server.actor->RestartMission(true);
    server.actor->SetOptimizedController(true);
    On(g_client);
    client.actor->RestartMission(true);
    for (const S_Dog *dog : {&server, &client}) {
        CHECK(dog->actor->IsAlive());
        CHECK_NEAR(dog->Pos().Magnitude(), 0.0, 0.001);
        CHECK(dog->Volumes() == 5);
    }
    CHECK(client.actor->m_ai->GetMode() == 7);
    CHECK(g_client.replication->GetObjects().size() == 1);
    const S_Seen seen = Run(server, client, 2000);
    CHECK(seen.apart < 0.05f);
    CHECK_NEAR(client.root->GetWorldDir().z, 1.0, 0.01);
}

void TestForget()
{
    // The player leaves while hunted: their soldier is deleted, and nothing of the dog's still names it.
    Fresh();
    S_Dog server(g_server), client(g_client);
    server.Start();
    client.Start();
    g_player = Player(S_vector(1.0f, 0, 3.5f));
    Run(server, client, 4000);
    C_MeleeTracker &dog = *server.actor;
    CHECK(dog.m_ai->GetTarget() == g_player);
    CHECK(dog.m_playersEnd - dog.m_playersBegin == 1);
    CHECK(dog.m_sightingsEnd != dog.m_sightingsBegin);
    C_Human *gone = g_player;
    g_player = nullptr;
    On(g_server);
    dog.ForgetHuman(gone);
    CHECK(dog.m_ai->GetTarget() == nullptr);
    CHECK(dog.m_playersEnd == dog.m_playersBegin);
    CHECK(dog.m_sightingsEnd == dog.m_sightingsBegin);
    std::memset(static_cast<void *>(gone), 0xEE, sizeof(C_Human));   // (freed: a read of it would crash)
    g_bites = 0;
    Run(server, client, 4000);
    CHECK(g_bites == 0);
    // On a client: nothing to forget, no crash.
    On(g_client);
    C_Human *other = Player(S_vector(0, 0, 0));
    client.actor->ForgetHuman(other);
}

void TestPlayerLeaves()
{
    // They leave while hunted: their soldier stands where it was until it is deleted, but the dog does not hear it again.
    Fresh();
    S_Dog server(g_server), client(g_client);
    server.Start();
    client.Start();
    g_player = Player(S_vector(1.0f, 0, 3.5f));
    Run(server, client, 4000);
    CHECK(server.actor->m_ai->GetTarget() == g_player);
    g_playerLeft = true;
    On(g_server);
    server.actor->ForgetHuman(g_player);
    g_bites = 0;
    Run(server, client, 5000);
    CHECK(g_bites == 0);
    CHECK(server.actor->m_ai->GetTarget() == nullptr);
    CHECK(server.actor->m_playersEnd == server.actor->m_playersBegin);
    g_playerLeft = false;
}

void TestLocalGame()
{
    Fresh();
    g_server.role = GAME_ROLE_LOCAL;
    g_server.slot = 0;
    S_Dog dog(g_server);
    dog.Start();
    CHECK(!dog.actor->m_place.IsOn());
    CHECK(dog.Volumes() == 5);
    g_player = Player(S_vector(1.0f, 0, 3.5f));
    for (int t = 0; t < 8000; t += 100) {
        for (int i = 0; i < 5; ++i)
            dog.Frame(20);
        dog.Tick(100);
    }
    CHECK(g_bites > 0);
    Shoot(dog, -1.0f);
    dog.Tick(100);
    CHECK(!dog.actor->IsAlive());
    CHECK(g_server.sent.empty());
    CHECK(g_server.replication->GetObjects().empty());
    C_NetMessage state;
    dog.actor->WriteState(&state);
    CHECK(state.BitPosition() == 0);
}

}  // namespace

// (animations.toml's)
const anim_table::S_Animations &anim_table::Get()
{
    static const S_Animations table = [] {
        S_Animations animations;
        animations.dogDeaths.standing.list = {2, 3, 4};
        animations.dogDeaths.lying.list = {0, 1};
        return animations;
    }();
    return table;
}
void anim_table::ChangeDogs(uint8_t *) {}

// (ai.toml's)
const soldier_tables::S_Ai &soldier_tables::Ai()
{
    static const S_Ai table = [] {
        S_Ai ai;
        ai.dog.attackWait = 1200;
        ai.dog.lungeRange = 4.5f;
        ai.dog.biteRange = 1.3f;
        ai.dog.biteRangeRunning = 2.1f;
        ai.dog.biteReach = 2.1f;
        ai.dog.nearRange = 1.4f;
        ai.dog.defensiveRange = 4.2f;
        ai.dog.bark = {100.0f, 1800.0f};
        ai.dog.noticeBark = {800.0f, 300.0f};
        ai.dog.idleBark = {1000.0f, 25000.0f};
        ai.dog.memory = 2500;
        ai.dog.runDistance = 5.0f;
        ai.dogSight = {0.6981317f, 0.8f, 0.6f, 1.05f, 1.2f, 1.4f};
        ai.dogHearing = {10.0f, 12.0f, 14.0f, 16.0f, 15.0f, 3.0f, 2.0f, 1.0f, 10, 11, 20};
        return ai;
    }();
    return table;
}

// ---- fakes
uint32_t g_gameRole = GAME_ROLE_LOCAL;
int g_localPlayerSlot;
S_NetPlayer *g_netPlayerTable;
int g_netPlayerCount;
float g_moveIterations = 10.0f;
uint32_t g_materialCount = 3;
alignas(16) uint8_t g_materialBytes[3 * sizeof(S_MaterialDef)];
S_MaterialDef *g_materials = reinterpret_cast<S_MaterialDef *>(g_materialBytes);
S_MaterialRules g_materialRules[MAX_MATERIALS + 1];
std::vector<C_Car *> g_cars;

bool __fastcall ReadControlState(C_NetMessage *, float *, float *, float *, void *, uint32_t *) { return false; }
bool __fastcall WriteControlState(C_NetMessage *, const float *, const float *, const float *, const void *, uint32_t) { return false; }
int ActorToId(const C_Actor *actor) { return actor ? actor->GetNetId() : -1; }
S_HumanEvent *AllocHumanEvent() { return static_cast<S_HumanEvent *>(std::calloc(1, sizeof(S_HumanEvent))); }
void RotateAboutY(S_vector &v, float angle)
{
    S_quat rot;
    rot.Make(S_vector(0.0f, 1.0f, 0.0f), angle);
    v *= rot.RotationMatrix();
}
void RotateAboutX(S_vector4 &v, float angle)
{
    const float sine = std::sin(angle), cosine = std::cos(angle);
    v = {v.x, v.y * cosine + v.z * sine, v.z * cosine - v.y * sine, v.w};
}
float AngleBetween2D(const float *a, const float *b)
{
    constexpr float PI = 3.1415927f;
    float angle = static_cast<float>(std::atan2(b[1], b[0]) - std::atan2(a[1], a[0]));
    if (angle < -PI)
        angle += 2.0f * PI;
    if (angle > PI)
        angle -= 2.0f * PI;
    return angle;
}
float __stdcall MixerBlendProgress(float elapsed, float step, float duration) { return (elapsed - 0.5f * step) / duration; }

// (The slot of a player who left is empty; GetHuman finds their soldier for 20 s more.)
C_Actor *C_ActorsModule::GetActor(int index) const { return g_playerLeft ? nullptr : GetHuman(index); }
C_Actor *C_ActorsModule::GetHuman(int id) const
{
    return id == PLAYER_SLOT && (g_gameRole & GAME_ROLE_SERVER) ? g_player : nullptr;
}
bool C_CameraModule::GetUnknown78() { return false; }
void C_CameraModule::SetViewDir(const S_vector4 &) {}
void C_Car::GetFootprint(I3D_frame **, float *, float *) const {}
bool C_Car::IsCheckpointMarked(int) const { return false; }
bool C_CheckpointNetwork::FindMeleeTrackerPath(int, int, std::vector<uint16_t> *) { return false; }
int C_CheckpointNetwork::FindNearest(S_vector, float, float) const { return -1; }
S_Checkpoint *C_CheckpointNetwork::Get(int) { return nullptr; }

C_CollisionWorld::~C_CollisionWorld() {}
void C_CollisionWorld::AddVolume(S_CollisionVolume *volume)
{
    CHECK(g_volumes[g_machine].insert(volume).second);
}
void C_CollisionWorld::RemoveVolume(S_CollisionVolume *volume) { g_volumes[g_machine].erase(volume); }
void C_CollisionWorld::MoveVolume(S_CollisionVolume *volume) { CHECK(g_volumes[g_machine].count(volume)); }
void C_CollisionWorld::SetIgnoredVolume(S_CollisionVolume *, int) {}
void C_CollisionWorld::SetIgnoredVolumes(S_CollisionVolume **, uint32_t, int) {}
S_CollisionVolume *C_CollisionWorld::MoveSpheresStepping(S_MoveContacts &) const { return nullptr; }
S_CollisionVolume *CollisionRayTest(const S_vector &from, const S_vector &dir, S_vector *hit, S_vector *normal, uint32_t, uint32_t)
{
    static S_CollisionVolume ground;
    ground.flags = GROUND_MATERIAL << 24;
    if (from.y < 0.0f || from.y + dir.y > 0.0f || dir.y == 0.0f)
        return nullptr;
    const float t = -from.y / dir.y;
    if (hit)
        *hit = S_vector(from.x + dir.x * t, 0.0f, from.z + dir.z * t);
    if (normal)
        *normal = S_vector(0, 1, 0);
    return &ground;
}
S_CollisionVolume *CollisionSphereTest(const S_vector &, const S_vector &, float, S_vector *, S_vector *, uint32_t, uint32_t) { return nullptr; }

int C_Controls::GetValues(float **, bool) { return 0; }
int C_Human::GetMoveSpeedClass() const { return 5; }
int C_Human::GetStance() const { return 0; }
void C_Human::RaiseEvent(S_HumanEvent *) {}
void C_HumanLocomotion::ScaleStanceVolumes(bool) {}
template <> HRESULT C_ResourceCache<I3D_animation_set>::Get(const char *, I3D_animation_set **, T_CacheErrorProc, void *) { return -1; }
template <> HRESULT C_ResourceCache<I3D_model>::OpenInto(I3D_model *, const char *, uint32_t, void *, void *, int) { return I3D_OK; }
void C_Script::Advance() {}
void C_Script::OnAlarm() {}

int C_SightModule::AddObserver(I3D_frame *, uint32_t) { CHECK(g_gameRole & GAME_ROLE_SERVER); return 1; }
int C_SightModule::AddTarget(I3D_frame *, uint32_t) { CHECK(g_gameRole & GAME_ROLE_SERVER); return 2; }
bool C_SightModule::RemoveObserver(int) { return true; }
bool C_SightModule::RemoveTarget(int) { return true; }
void C_SightModule::SetTargetState(int, int) {}
C_SightTarget *C_SightModule::GetTarget(int) const { return nullptr; }

C_SoundModule *GetSoundModule() { return nullptr; }
int C_SoundModule::AddListener(I3D_frame *, T_SoundHeardProc) { return 1; }
bool C_SoundModule::RemoveListener(int) { return true; }
int C_SoundModule::Play(const S_SoundRequest &request)
{
    g_soundLog.push_back({g_machine, request.chapter, request.group});
    return static_cast<int>(g_soundLog.size());
}
void C_SoundModule::Stop(int *slot) { *slot = -1; }
void C_Team::AddSeenMeleeTracker(C_MeleeTracker *) {}
C_CameraModule *C_game::GetCameraModule() { return nullptr; }
void C_game::Print(const char *, ...) {}
C_BitStream *CreateActorMessageEx(int id, bool reliable) { return CreateActorMessage(id, reliable); }
void DrawDebugLine(const float *, const float *, uint32_t, uint32_t) {}
C_GEffectsModule *GetGEffects() { return reinterpret_cast<C_GEffectsModule *>(&g_effects); }
IGraph *GetIGraph() { return nullptr; }
void MeleeTrackerBarkTurn(C_MeleeTracker *) {}
uint64_t MicrosecondsNow() { return static_cast<uint64_t>(g_now) * 1000; }
int ShowMessage(const char *, const char *, unsigned int) { return 0; }
namespace host_options {
bool SimulationFixes() { return true; }
}

int main()
{
    InstallTwoMachines();
    g_frameVt[0x28 / 4] = reinterpret_cast<void *>(F_SetCallback);
    const auto model = [](int offset, void *f) { g_frameVt[I3D_SLOT_INDEX(offset, 0x5C)] = f; };
    model(0x84, reinterpret_cast<void *>(F_SetAnimation));
    model(0x88, reinterpret_cast<void *>(F_GetAnimation));
    model(0x8C, reinterpret_cast<void *>(F_StopAnimation));
    model(0x94, reinterpret_cast<void *>(F_SetAnimWeight));
    model(0x98, reinterpret_cast<void *>(F_GetAnimWeight));
    model(0xAC, reinterpret_cast<void *>(F_IsAnimActive));
    model(0xB0, reinterpret_cast<void *>(F_AdvanceStages));
    model(0xB4, reinterpret_cast<void *>(F_SetJointOverrides));
    g_sceneVt[I3D_SLOT_INDEX(0xE0, 0x5C)] = reinterpret_cast<void *>(F_GetSector);
    g_driverVt[0x74 / 4] = reinterpret_cast<void *>(F_CreateOverride);
    g_driverVt[0x78 / 4] = reinterpret_cast<void *>(F_CreateOverrideSet);
    g_overrideVt[0x08 / 4] = reinterpret_cast<void *>(F_OverrideClear);
    g_overrideVt[0x1C / 4] = reinterpret_cast<void *>(F_OverrideSetDir);
    g_overrideSetVt[0] = reinterpret_cast<void *>(F_SetRelease);
    g_overrideSetVt[1] = reinterpret_cast<void *>(F_SetAdd);
    g_overrideSetVt[2] = reinterpret_cast<void *>(F_SetRemove);
    g_animVt[0] = reinterpret_cast<void *>(F_AnimRelease);
    g_animVt[2] = reinterpret_cast<void *>(F_AnimEnd);
    for (void *&slot : g_effectsVt)
        slot = reinterpret_cast<void *>(F_NotFaked);
    g_effectsVt[VirtualSlot(&C_GEffectsModule::FadeInModel)] = reinterpret_cast<void *>(F_FadeInModel);
    g_materials[GROUND_MATERIAL].dogFootstepSound = FOOTSTEP_GROUP;
    TestNeverBound();
    TestClientSetUp();
    TestAttack();
    TestVoice();
    TestWoundAndDeath();
    TestDamagingGround();
    TestLateJoinerAlive();
    TestOptimized();
    TestRestart();
    TestForget();
    TestPlayerLeaves();
    TestLocalGame();
    std::printf("melee_tracker_net: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
