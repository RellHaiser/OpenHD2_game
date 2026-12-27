// Attacking planes in network games (game/air_attack.cpp as it is) between two machines (two_machines.inc). MinGW;
// build_air_attack_net.bat; run air_attack_net_test.exe ("air_attack_net: N checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cmath>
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
#include "game/air_attack.h"
#include "game/camera_module.h"
#include "game/collision.h"
#include "game/combat_tables.h"
#include "game/frame_volume.h"
#include "game/game.h"
#include "game/game_tables.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/items.h"
#include "game/items_module.h"
#include "game/materials.h"
#include "game/particles.h"
#include "game/pending.h"
#include "game/resource_cache.h"
#include "game/sight.h"
#include "ls3d/i3d.h"
#include "ls3d/igraph.h"
#include "ls3d/rw_data.h"
#include "net/bitstream.h"
#include "net/net_object.h"
#include "net/net_track.h"
#include "script/script.h"
#include "script/script_module.h"
#undef private
#undef protected

#include "two_machines.inc"
#include "fake_sounds.inc"

namespace {

constexpr int MAN_ID = 7;
constexpr const char *TARGET_NAME = "cil";
constexpr uint32_t SAND = 42u << 24;                    // (its shots land there: strafeShots)
constexpr int SMOKE = 0x10, STRIKE = 4;                 // effects

// Each machine's own man and target frame, both at (0, 0, 30).
struct S_Man : C_Actor {
    S_Man() : C_Actor(ACTOR_HUMAN) {}
    void Hit(E_HitType type, float amount, const S_vector &, const S_vector &, C_Actor *, T_ActorArg) override
    {
        ++hits;
        CHECK(type == HIT_BULLET);
        CHECK_NEAR(amount, 70.0, 0.001);
    }
    void CopyFrom(const C_Actor *) override {}
    void StartMission(bool) override {}
    void StopMission(bool) override {}
    void RestartMission(bool) override {}
    int hits = 0;
};
struct S_World {
    S_Man *man = nullptr;
    S_CollisionVolume volume;                           // the man's
    I3D_frame *target = nullptr;
};
std::map<const S_Machine *, S_World> g_worlds;
std::map<const S_Machine *, int> g_volumes;

struct S_Particle {
    const S_Machine *machine;
    int effect;
    bool over;
};
std::vector<S_Particle> g_particles;
int Particles(const S_Machine &machine, int effect, bool running = false)
{
    int count = 0;
    for (const S_Particle &p : g_particles)
        count += p.machine == &machine && p.effect == effect && !(running && p.over);
    return count;
}

I3D_frame *__stdcall F_SceneFindFrame(void *, const char *name, uint32_t)
{
    return _stricmp(name, TARGET_NAME) == 0 ? g_worlds[g_machine].target : nullptr;
}

void MakeMan(S_Machine &on)
{
    S_World &world = g_worlds[&on];
    world.man = new S_Man();
    I3D_frame *frame = NewFrame(FRAME_MODEL, "man", S_vector(0, 0, 30), Identity(), Box(S_vector(0.3f, 1, 0.3f)), "", g_sector);
    world.man->SetFrame(frame);
    world.man->SetNetId(MAN_ID);
    S_FrameData data = {};
    data.actor = world.man;
    SetFrameData(frame, data);
    world.volume.flags = 0x40;
    world.volume.frame = frame;
    world.volume.actor = world.man;
}

struct S_Plane {
    I3D_frame *frame;
    C_AirAttack *actor;
    S_Machine *machine;

    explicit S_Plane(S_Machine &on) : machine(&on)
    {
        On(on);
        if (!g_worlds[&on].man)
            MakeMan(on);
        g_worlds[&on].target = NewFrame(FRAME_DUMMY, TARGET_NAME, S_vector(0, 0, 30), Identity(), Box(S_vector(1, 1, 1)), "", g_sector);
        frame = NewFrame(FRAME_MODEL, "plane", S_vector(100, 40, 0), Identity(), Box(S_vector(5, 2, 4)), "", g_sector);
        for (const char *name : {"bluur", "bilboard_l00", "bilboard_r00", "listy"})
            NewFrame(FRAME_VISUAL, name, S_vector(1, 0, 1), Identity(), Box(S_vector(0.1f, 0.1f, 0.1f)), "", frame);
        actor = new C_AirAttack();
        actor->SetFrame(frame);
        actor->SetNetId(ACTOR_ID);
        S_FrameData data = {};
        data.actor = actor;
        SetFrameData(frame, data);
    }
    void Start()
    {
        On(*machine);
        if (g_gameRole & GAME_ROLE_SERVER)
            actor->StartMission(true);
        if (g_gameRole & GAME_ROLE_CLIENT)
            actor->StartMission(false);
        CHECK(actor->m_started);
    }
    void Frame(int ms)
    {
        On(*machine);
        actor->Update(ms);
    }
    void Target(bool stop, I3D_frame *target)
    {
        On(*machine);
        actor->SetTarget(stop, target);
    }
    I3D_frame *ManFrame() const { return g_worlds[machine].man->GetFrame(); }
    int ManHits() const { return g_worlds[machine].man->hits; }
    S_vector Pos() const { return frame->GetWorldPos(); }
    ~S_Plane()
    {
        On(*machine);
        actor->StopMission((g_gameRole & GAME_ROLE_SERVER) != 0);
        CHECK(g_volumes[machine] == 0);
        CHECK(Particles(*machine, SMOKE, true) == 0);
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
    g_played.clear();
    g_particles.clear();
    g_worlds.clear();
    std::srand(1);
}

struct S_Seen {
    float apart = 0.0f, farthest = 0.0f;                // the two planes; the server's from the middle
    std::set<int> states;
    bool sight = false;
    float turn = 0.0f, roll = 0.0f;                     // the most the directions and the rolls differ
};

// `ms` of the game: the client at 50 frames a second, the server (dedicated) at 10.
S_Seen Run(S_Plane &server, S_Plane &client, int ms)
{
    S_Seen seen;
    for (int t = 0; t < ms; t += 100) {
        server.Frame(100);
        Deliver(*server.machine, *client.machine, client.actor);
        server.machine->sent.clear();
        SendPlaces(*client.machine, *server.machine);
        SendPlaces(*server.machine, *client.machine);
        const S_vector at = server.Pos(), dir = server.frame->GetWorldDir();
        for (int i = 0; i < 5; ++i) {
            client.Frame(20);
            // (Between the server's last place and its next, 10 m on.)
            seen.apart = std::fmax(seen.apart, (client.Pos() - at).Magnitude());
        }
        seen.farthest = std::fmax(seen.farthest, std::hypot(at.x, at.z));
        seen.turn = std::fmax(seen.turn, (client.frame->GetWorldDir() - dir).Magnitude());
        seen.roll = std::fmax(seen.roll, std::fabs(client.actor->m_roll - server.actor->m_roll));
        seen.states.insert(client.actor->m_state);
        seen.sight = seen.sight || client.actor->m_targetInSight;
        CHECK(client.actor->m_state == server.actor->m_state && client.actor->m_idle == server.actor->m_idle);
        CHECK(client.actor->m_targetInSight == server.actor->m_targetInSight);
    }
    CHECK(client.machine->sent.empty());
    return seen;
}

void TestCircles()
{
    Fresh();
    S_Plane server(g_server), client(g_client);
    server.Start();
    client.Start();
    CHECK(client.actor->m_place.IsOn());
    const S_Seen seen = Run(server, client, 10000);
    CHECK(seen.apart < 20.0f);
    CHECK(seen.turn < 0.3f);
    CHECK((server.Pos() - S_vector(100, 40, 0)).Magnitude() > 1.0f);
    CHECK(client.actor->m_motorSound);                  // (heard)
    CHECK(!seen.sight);
}

// Two runs at the target: seen, fired at and passed on both machines.
void TestRun(bool byName)
{
    Fresh();
    S_Plane server(g_server), client(g_client);
    server.Start();
    client.Start();
    Run(server, client, 500);
    server.Target(false, byName ? g_worlds[&g_server].target : server.ManFrame());
    const S_Seen seen = Run(server, client, 40000);
    CHECK(seen.states.count(C_AirAttack::AIR_ATTACK_LEAVING) && seen.states.count(C_AirAttack::AIR_ATTACK_APPROACHING) &&
          seen.states.count(C_AirAttack::AIR_ATTACK_PASSING));
    CHECK(seen.farthest > 350.0f);                      // (far past the level's bounds of 200 m)
    CHECK(seen.apart < 25.0f);
    CHECK(seen.turn < 0.3f);
    CHECK(seen.roll < 1.0f || seen.roll > 5.0f);        // (once round while it rolls)
    CHECK(client.actor->m_target == (byName ? g_worlds[&g_client].target : client.ManFrame()));
    if (byName)
        return;
    CHECK(seen.sight);
    CHECK(server.ManHits() > 0);
    CHECK(client.ManHits() == 0);                       // the server's shots alone hurt
    CHECK(Particles(g_client, STRIKE) > 5);             // but they are seen here
    CHECK(client.actor->m_gunSound || Played(g_client, "kul_d1.wav") + Played(g_client, "kul_d2.wav") > 0);
}

// One message a second lost, whichever it is (on a large map it is the one with every object's whole values): the next one
// has the place right again.
void TestLostMessages()
{
    for (int lost = 0; lost < 10; ++lost) {
        Fresh();
        S_Plane server(g_server), client(g_client);
        server.Start();
        client.Start();
        Run(server, client, 1000);
        float most = 0.0f;
        for (int i = 0; i < 50; ++i) {
            server.Frame(100);
            if (i % 10 == lost) {                       // (written, and read by nobody)
                C_NetMessage packet;
                On(g_server);
                g_netReplication->Write(&packet, 0, false);
                continue;
            }
            SendPlaces(g_server, g_client);
            On(g_client);
            const S_vector4 read = client.actor->m_place.Property()->GetTrack().GetNetValue();
            const S_vector at = server.Pos();
            most = std::fmax(most, (S_vector(read.x, read.y, read.z) - at).Magnitude());
        }
        CHECK(most < 0.1f);
        g_server.sent.clear();
    }
}

void TestShotDown()
{
    Fresh();
    S_Plane server(g_server), client(g_client);
    server.Start();
    client.Start();
    Run(server, client, 500);
    server.Target(false, server.ManFrame());
    Run(server, client, 3000);
    // A client's shots do nothing.
    On(g_client);
    client.actor->Hit(HIT_BULLET, 1000.0f, S_vector(), S_vector(), nullptr, 0);
    CHECK(client.actor->m_health == 100.0f);
    On(g_server);
    server.actor->Hit(HIT_BULLET, 60.0f, S_vector(), S_vector(), nullptr, 0);
    CHECK(server.actor->m_health == 40.0f);
    server.actor->Hit(HIT_BULLET, 60.0f, S_vector(), S_vector(), nullptr, 0);
    CHECK(server.actor->m_state == C_AirAttack::AIR_ATTACK_SHOT_DOWN);
    Run(server, client, 300);
    CHECK(client.actor->m_health == 0.0f);
    CHECK(Particles(g_client, SMOKE, true) == 1);
    CHECK(Particles(g_client, SMOKE) == 1);
    {
        // Who joins now sees it smoke.
        S_Plane late(g_late);
        late.Start();
        Join(g_server, server.actor, g_late, late.actor);
        CHECK(Particles(g_late, SMOKE, true) == 1);
        CHECK(late.actor->m_state == C_AirAttack::AIR_ATTACK_SHOT_DOWN);
    }
    // 500 m away it is gone.
    Run(server, client, 12000);
    CHECK(server.actor->m_gone && client.actor->m_gone);
    CHECK(Particles(g_client, SMOKE, true) == 0);
    {
        S_Plane late(g_late);
        late.Start();
        Join(g_server, server.actor, g_late, late.actor);
        CHECK(late.actor->m_gone && Particles(g_late, SMOKE, true) == 0);
    }
    // The next round's flies again.
    On(g_server);
    server.actor->RestartMission(true);
    On(g_client);
    client.actor->RestartMission(true);
    for (const S_Plane *plane : {&server, &client}) {
        CHECK(plane->actor->m_state == C_AirAttack::AIR_ATTACK_LEAVING);
        CHECK(plane->actor->m_idle && !plane->actor->m_gone && plane->actor->m_health == 100.0f);
        CHECK_NEAR((plane->Pos() - S_vector(100, 40, 0)).Magnitude(), 0.0, 0.01);
    }
    CHECK(g_client.replication->GetObjects().size() == 1);
    const S_Seen seen = Run(server, client, 3000);
    CHECK(seen.apart < 20.0f);
    CHECK((server.Pos() - S_vector(100, 40, 0)).Magnitude() > 1.0f);
}

// A table's own values (planes.toml). What another machine sees keeps to what a place is sent in: 110 m/s.
void TestTable()
{
    combat_tables::S_AttackPlanes &table = const_cast<combat_tables::S_AttackPlanes &>(combat_tables::Planes());
    const combat_tables::S_AttackPlanes original = table;
    table.flight.speed = 300.0f;
    table.flight.height = 150.0f;
    table.plane.health = 7.0f;
    Fresh();
    S_Plane server(g_server), client(g_client);
    server.Start();
    client.Start();
    CHECK(server.actor->m_speed == 110.0f && client.actor->m_speed == 110.0f && server.actor->m_health == 7.0f);
    CHECK(server.actor->m_clearance == 150.0f && server.actor->m_ceiling == 150.0f);
    const S_Seen seen = Run(server, client, 10000);
    CHECK(seen.apart < 20.0f);
    CHECK(server.Pos().y > 100.0f);                     // (above the ceiling of the original)
    // Alone it flies as fast as the table says.
    On(g_server);
    g_gameRole = GAME_ROLE_LOCAL;
    server.actor->SetTarget(true, nullptr);
    CHECK(server.actor->m_speed == 300.0f);
    On(g_server);
    table = original;
}

void TestHidden()
{
    // A script hides it until its attack.
    Fresh();
    S_Plane server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.frame->SetOn(false);
    Run(server, client, 1000);
    CHECK(!client.frame->IsOn());
    CHECK_NEAR((server.Pos() - S_vector(100, 40, 0)).Magnitude(), 0.0, 0.01);
    S_Plane late(g_late);
    late.Start();
    Join(g_server, server.actor, g_late, late.actor);
    CHECK(!late.frame->IsOn());
    On(g_server);
    server.frame->SetOn(true);
    server.actor->SetTarget(false, server.ManFrame());
    const S_Seen seen = Run(server, client, 2000);
    CHECK(client.frame->IsOn());
    CHECK(seen.apart < 20.0f);
}

void TestLateJoiner()
{
    Fresh();
    S_Plane server(g_server), client(g_client);
    server.Start();
    client.Start();
    server.Target(false, server.ManFrame());
    Run(server, client, 9000);
    S_Plane late(g_late);
    late.Start();
    // (Its soldier of the target is not there yet.)
    S_Man *man = g_worlds[&g_late].man;
    I3D_frame *frame = man->GetFrame();
    g_worlds[&g_late].man = nullptr;
    Join(g_server, server.actor, g_late, late.actor);
    CHECK(late.actor->m_target == nullptr);
    CHECK(late.actor->m_state == server.actor->m_state && !late.actor->m_idle);
    g_worlds[&g_late].man = man;
    Run(server, late, 1200);
    CHECK(late.actor->m_target == frame);
    CHECK((late.Pos() - server.Pos()).Magnitude() < 20.0f);
}

void TestForget()
{
    Fresh();
    S_Plane server(g_server), client(g_client);
    server.Start();
    client.Start();
    server.Target(false, server.ManFrame());
    Run(server, client, 3000);
    // Another's leaving is nothing to it.
    S_Man other;
    other.m_frame = NewFrame(FRAME_MODEL, "other", S_vector(0, 0, 0), Identity(), Box(S_vector(1, 1, 1)), "", g_sector);
    On(g_server);
    server.actor->ForgetHuman(&other);
    CHECK(server.actor->m_target == server.ManFrame());
    // The client's soldier goes first; then the server's.
    On(g_client);
    client.actor->ForgetHuman(g_worlds[&g_client].man);
    CHECK(client.actor->m_target == nullptr);
    g_worlds[&g_client].man = nullptr;
    On(g_server);
    server.actor->ForgetHuman(g_worlds[&g_server].man);
    g_worlds[&g_server].man = nullptr;
    CHECK(server.actor->m_target == nullptr && server.actor->m_idle);
    Run(server, client, 5000);
    CHECK(client.actor->m_idle && client.actor->m_target == nullptr);
}

void TestHosts()
{
    for (const uint32_t role : {static_cast<uint32_t>(GAME_ROLE_SERVER | GAME_ROLE_CLIENT), static_cast<uint32_t>(GAME_ROLE_LOCAL)}) {
        Fresh();
        g_server.role = role;
        g_server.slot = 0;
        S_Plane host(g_server);
        host.Start();
        CHECK(g_volumes[&g_server] == 1);
        host.Target(false, host.ManFrame());
        for (int i = 0; i < 2000; ++i)
            host.Frame(16);
        CHECK(host.ManHits() > 0);
        if (role == static_cast<uint32_t>(GAME_ROLE_LOCAL)) {
            CHECK(g_server.sent.empty());
            CHECK(g_server.replication->GetObjects().empty());
            C_NetMessage state;
            host.actor->WriteState(&state);
            CHECK(state.BitPosition() == 0);
        } else {
            CHECK(g_server.sent.size() > 3);
            // Its own messages change nothing.
            const int state = host.actor->m_state;
            Deliver(g_server, g_server, host.actor);
            CHECK(host.actor->m_state == state);
        }
    }
}

}  // namespace

// ---- fakes
uint32_t g_gameRole = GAME_ROLE_LOCAL;
S_MaterialRules g_materialRules[MAX_MATERIALS + 1];
const game_tables::S_Effects &game_tables::Effects()
{
    static const S_Effects effects = [] {
        S_Effects original;
        original.planeSmoke = SMOKE;
        original.planeShot = STRIKE;
        return original;
    }();
    return effects;
}
// (planes.toml's: the original's.)
const combat_tables::S_AttackPlanes &combat_tables::Planes()
{
    static S_AttackPlanes planes = [] {
        S_AttackPlanes original;
        original.plane = {100.0f, 70.0f, 150.0f};
        original.flight = {100.0f, 0.75f, 0.4f, 30.0f, 35.0f, 25.0f, 50.0f, 80.0f, 400.0f, 500.0f};
        original.guns = {25, 200.0f, {75.0f, 50.0f}, 0.15f, 3.0f};
        original.look = {4, 100, 400.0f, 10.0f, 60.0f, 3000, 3000, 37.0f};
        return original;
    }();
    return planes;
}
int g_localPlayerSlot;
S_NetPlayer *g_netPlayerTable;
int g_netPlayerCount;

float RandomFloat(float max) { return max * static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX); }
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
C_Actor *C_ActorsModule::GetActor(int id) const { return id == MAN_ID ? g_worlds[g_machine].man : nullptr; }
I3D_sector *C_Actor::GetSector() const { return reinterpret_cast<I3D_sector *>(g_sector); }

C_CollisionWorld::~C_CollisionWorld() {}
void C_CollisionWorld::AddVolume(S_CollisionVolume *) { ++g_volumes[g_machine]; }
void C_CollisionWorld::RemoveVolume(S_CollisionVolume *) { --g_volumes[g_machine]; }
void C_CollisionWorld::MoveVolume(S_CollisionVolume *) {}
void C_CollisionWorld::SetIgnoredVolume(S_CollisionVolume *, int) {}
S_CollisionVolume *C_CollisionWorld::RayTestDynamic(const S_vector &, const S_vector &, S_vector *, S_vector *, uint32_t, uint32_t) const
{
    S_World &world = g_worlds[g_machine];
    return world.man ? &world.volume : nullptr;
}
// Sand at y = 0, everywhere; with the actors asked for, the man where the ray ends at him.
S_CollisionVolume *CollisionRayTest(const S_vector &from, const S_vector &dir, S_vector *hit, S_vector *normal, uint32_t excludeTypes, uint32_t)
{
    static S_CollisionVolume ground;
    ground.flags = SAND;
    if (normal)
        *normal = S_vector(0, 1, 0);
    S_World &world = g_worlds[g_machine];
    if (excludeTypes == 0 && world.man && (from + dir - world.man->GetFrame()->GetWorldPos()).Magnitude() < 0.5f) {
        if (hit)
            *hit = from + dir;
        return &world.volume;
    }
    if (from.y < 0.0f || from.y + dir.y > 0.0f || dir.y == 0.0f)
        return nullptr;
    const float t = -from.y / dir.y;
    if (hit)
        *hit = S_vector(from.x + dir.x * t, 0.0f, from.z + dir.z * t);
    return &ground;
}

int C_ParticlesModule::Create(int effect, const S_matrix &, I3D_frame *, bool, bool)
{
    g_particles.push_back({g_machine, effect, false});
    return static_cast<int>(g_particles.size()) - 1;
}
int C_ParticlesModule::CreateAt(int effect, const S_vector &, const S_vector &, I3D_frame *, bool, bool)
{
    g_particles.push_back({g_machine, effect, false});
    return static_cast<int>(g_particles.size()) - 1;
}
void C_ParticlesModule::Destroy(int handle) { g_particles[handle].over = true; }
void C_ParticlesModule::Finish(int handle) { g_particles[handle].over = true; }
void C_Script::OnDeath() {}
C_CameraModule *C_game::GetCameraModule() { return reinterpret_cast<C_CameraModule *>(1); }
bool C_CameraModule::GetCameraPos(int, S_vector4 *pos)
{
    *pos = {0.0f, 1.0f, 30.0f, 1.0f};
    return true;
}
namespace host_options {
bool SimulationFixes() { return true; }
}

int main()
{
    g_materialRules[SAND >> 24].strafeShots = true;
    InstallTwoMachines();
    InstallFakeSounds();
    g_sceneVt[I3D_SLOT_INDEX(0x7C, 0x5C)] = reinterpret_cast<void *>(F_SceneFindFrame);
    TestCircles();
    TestRun(false);
    TestRun(true);
    TestLostMessages();
    TestShotDown();
    TestTable();
    TestHidden();
    TestLateJoiner();
    TestForget();
    TestHosts();
    std::printf("air_attack_net: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
