// Trains in network games (game/train.cpp and game/track.cpp as they are) between two machines (two_machines.inc). MinGW;
// build_train_net.bat; run train_net_test.exe ("train_net: N checks, 0 failures").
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
#include "game/checkpoints.h"
#include "game/collision.h"
#include "game/frame_volume.h"
#include "game/game.h"
#include "game/items.h"
#include "game/items_module.h"
#include "game/pending.h"
#include "game/resource_cache.h"
#include "game/sound_module.h"
#include "game/track.h"
#include "game/train.h"
#include "ls3d/i3d.h"
#include "ls3d/igraph.h"
#include "ls3d/rw_data.h"
#include "net/bitstream.h"
#include "net/net_object.h"
#include "net/net_track.h"
#undef private
#undef protected

#include "two_machines.inc"
#include "fake_sounds.inc"

namespace {

constexpr const char *TRACK = "line";
std::map<const S_Machine *, std::vector<I3D_frame *>> g_wagons;   // each machine's own

I3D_frame *__stdcall F_SceneFindFrame(void *, const char *name, uint32_t)
{
    for (I3D_frame *wagon : g_wagons[g_machine]) {
        if (_stricmp(wagon->GetShortName(), name) == 0)
            return wagon;
    }
    return nullptr;
}

// A man on the line at x = 100 (if there): what the server's train does to him.
struct S_Man : C_Actor {
    S_Man() : C_Actor(ACTOR_HUMAN) {}
    void Hit(E_HitType type, float, const S_vector &, const S_vector &, C_Actor *, T_ActorArg) override
    {
        ++hits;
        CHECK(type == HIT_THROWN_OBJECT);
        CHECK(g_gameRole & GAME_ROLE_SERVER);
    }
    void CopyFrom(const C_Actor *) override {}
    void StartMission(bool) override {}
    void StopMission(bool) override {}
    void RestartMission(bool) override {}
    int hits = 0;
};
S_Man *g_man;
S_CollisionVolume g_manVolume;
constexpr float MAN_X = 100.0f;

// A locomotive and a wagon at the origin.
struct S_TrainOn {
    C_Train *actor;
    S_Machine *machine;
    I3D_frame *front;

    explicit S_TrainOn(S_Machine &on) : machine(&on)
    {
        On(on);
        std::vector<I3D_frame *> &wagons = g_wagons[&on];
        wagons.clear();
        for (const char *name : {"loco", "wagon"}) {
            I3D_frame *frame = NewFrame(FRAME_MODEL, name, S_vector(0, 0, 0), Identity(), Box(S_vector(1, 2, 5)), "", g_sector);
            NewFrame(FRAME_VISUAL, "BODY", S_vector(0, 0, 0), Identity(), Box(S_vector(1, 2, 5)), "", frame);
            NewFrame(FRAME_VISUAL, "WHL00", S_vector(1, 0, 0), Identity(), Box(S_vector(0.1f, 0.5f, 0.5f)), "", frame);
            wagons.push_back(frame);
        }
        front = wagons[0];
        actor = new C_Train();
        actor->SetFrame(front);
        auto *wagon = new C_Train::S_Wagon();
        wagon->name = "wagon";
        actor->m_wagons.push_back(wagon);
        actor->SetNetId(ACTOR_ID);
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
    void Run(int ms)
    {
        On(*machine);
        actor->Update(ms);
    }
    S_vector Pos() const { return actor->m_wagons[0]->body->GetWorldPos(); }
    S_vector Rear() const { return actor->m_wagons[1]->body->GetWorldPos(); }
    ~S_TrainOn()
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
    g_played.clear();
    g_man = nullptr;
}

int Pass(S_TrainOn &server, S_TrainOn &client)
{
    const int count = Deliver(*server.machine, *client.machine, client.actor);
    server.machine->sent.clear();
    return count;
}

// `ms` of the game: the client's frames of `frame` ms, the server's ticks of 100 ms (its messages at once). Returns how far apart
// the two trains came at most.
float Run(S_TrainOn &server, S_TrainOn &client, int ms, int frame = 16)
{
    float apart = 0.0f;
    int clientTime = 0;
    for (int t = 100; t <= ms; t += 100) {
        for (; clientTime + frame <= t; clientTime += frame)
            client.Run(frame);
        server.Run(100);
        Pass(server, client);
        apart = std::fmax(apart, (server.Pos() - client.Pos()).Magnitude());
    }
    return apart;
}

void TestRun()
{
    for (const int frame : {4, 16, 83}) {
        Fresh();
        S_TrainOn server(g_server), client(g_client);
        server.Start();
        client.Start();
        Run(server, client, 1000);
        CHECK_NEAR(client.Pos().x, 0.0, 0.001);         // (nothing until the script says so)
        On(g_server);
        server.actor->SetTrack(true, TRACK);
        CHECK(Pass(server, client) == 1);
        CHECK(client.actor->m_running);
        CHECK_NEAR(client.Pos().x, server.Pos().x, 0.001);
        const float from = server.Pos().x;
        const float apart = Run(server, client, 30000, frame);
        CHECK(server.Pos().x > from + 200.0f);
        CHECK(apart < 3.0f);                            // (a tick's way is 1 m)
        CHECK_NEAR(client.Rear().x, server.Rear().x, 3.0);
        CHECK(client.Rear().x < client.Pos().x - 10.0f);
        // Stopped: at the same place.
        On(g_server);
        server.actor->SetTrack(false, nullptr);
        Pass(server, client);
        CHECK(!client.actor->m_running);
        CHECK_NEAR(client.Pos().x, server.Pos().x, 0.05);
        CHECK_NEAR(client.Rear().x, server.Rear().x, 0.05);
        CHECK(Run(server, client, 2000, frame) < 0.05f);
    }
}

void TestKeepsUp()
{
    Fresh();
    S_TrainOn server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.actor->SetTrack(true, TRACK);
    Pass(server, client);
    Run(server, client, 3000);
    // 5 m behind: made up for by running faster, not by a jump.
    for (int i = 0; i < 5; ++i) {
        server.Run(100);
        Pass(server, client);
    }
    CHECK((server.Pos() - client.Pos()).Magnitude() > 3.0f);
    float largest = 0.0f;
    for (int t = 0; t < 8000; t += 100) {
        const float before = client.Pos().x;
        client.Run(100);
        largest = std::fmax(largest, client.Pos().x - before);
        server.Run(100);
        Pass(server, client);
    }
    CHECK(largest < 1.2f);
    CHECK((server.Pos() - client.Pos()).Magnitude() < 1.5f);
    // 30 m behind: put where it is.
    for (int i = 0; i < 30; ++i)
        server.Run(100);
    g_server.sent.clear();
    CHECK((server.Pos() - client.Pos()).Magnitude() > 25.0f);
    for (int i = 0; i < 11; ++i) {
        server.Run(100);
        client.Run(100);
        Pass(server, client);
    }
    CHECK((server.Pos() - client.Pos()).Magnitude() < 2.0f);
}

void TestWhistle()
{
    Fresh();
    S_TrainOn server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.actor->Start();
    CHECK(Played(g_client, "l_whisnr.wav") == 0);
    CHECK(Pass(server, client) == 1);
    CHECK(Played(g_client, "l_whisnr.wav") == 1);
    // (A client's own scripts send nothing.)
    On(g_client);
    client.actor->Start();
    CHECK(g_client.sent.empty());
}

void TestRunOver()
{
    Fresh();
    S_TrainOn server(g_server), client(g_client);
    server.Start();
    client.Start();
    S_Man man;
    g_man = &man;
    On(g_server);
    server.actor->SetTrack(true, TRACK);
    Pass(server, client);
    Run(server, client, 15000);
    CHECK(client.Pos().x > MAN_X + 10.0f);
    CHECK(man.hits > 0);                                // (each by the server: S_Man::Hit)
    g_man = nullptr;
}

void TestLateJoiner()
{
    Fresh();
    S_TrainOn server(g_server), client(g_client);
    server.Start();
    client.Start();
    {
        S_TrainOn late(g_late);                         // before it ever ran
        late.Start();
        CHECK(Join(g_server, server.actor, g_late, late.actor) == 1);
        CHECK_NEAR(late.Pos().x, 0.0, 0.001);
        CHECK(!late.actor->m_running);
    }
    On(g_server);
    server.actor->SetTrack(true, TRACK);
    Pass(server, client);
    Run(server, client, 12000);
    {
        S_TrainOn late(g_late);                         // on its way
        late.Start();
        CHECK(Join(g_server, server.actor, g_late, late.actor) > 100);
        CHECK(late.actor->m_running);
        CHECK_NEAR(late.Pos().x, server.Pos().x, 0.05);
        CHECK_NEAR(late.Rear().x, server.Rear().x, 0.05);
        CHECK(g_late.sent.empty());
        CHECK(Run(server, late, 5000) < 3.0f);
    }
    On(g_server);
    server.actor->SetTrack(false, nullptr);
    g_server.sent.clear();
    {
        S_TrainOn late(g_late);                         // and stopped on the line
        late.Start();
        Join(g_server, server.actor, g_late, late.actor);
        CHECK(!late.actor->m_running);
        CHECK_NEAR(late.Pos().x, server.Pos().x, 0.05);
        CHECK_NEAR(late.Rear().x, server.Rear().x, 0.05);
    }
}

void TestUnknownTrack()
{
    // A track the client does not have, or none: no crash, it stays.
    Fresh();
    S_TrainOn server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.actor->SetTrack(true, "no such track");
    Pass(server, client);
    Run(server, client, 2000);
    CHECK_NEAR(client.Pos().x, 0.0, 0.001);
    S_TrainOn late(g_late);
    late.Start();
    Join(g_server, server.actor, g_late, late.actor);
    CHECK_NEAR(late.Pos().x, 0.0, 0.001);
}

void TestRestart()
{
    Fresh();
    S_TrainOn server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.actor->SetTrack(true, TRACK);
    Pass(server, client);
    Run(server, client, 5000);
    On(g_server);
    server.actor->RestartMission(true);
    On(g_client);
    client.actor->RestartMission(true);
    CHECK_NEAR(server.Pos().x, 0.0, 0.001);
    CHECK_NEAR(client.Pos().x, 0.0, 0.001);
    CHECK(!client.actor->m_running && client.actor->m_started && client.actor->IsActive());
    CHECK(Run(server, client, 2000) < 0.001f);
    CHECK(Join(g_server, server.actor, g_client, client.actor) == 1);
    On(g_server);
    server.actor->SetTrack(true, TRACK);
    Pass(server, client);
    CHECK(Run(server, client, 5000) < 3.0f);
    CHECK(client.Pos().x > 50.0f);
}

void TestHosts()
{
    // A listen server is told nothing by itself; single player sends nothing.
    for (const uint32_t role : {static_cast<uint32_t>(GAME_ROLE_SERVER | GAME_ROLE_CLIENT), static_cast<uint32_t>(GAME_ROLE_LOCAL)}) {
        Fresh();
        g_server.role = role;
        g_server.slot = 0;
        S_TrainOn host(g_server);
        host.Start();
        On(g_server);
        host.actor->SetTrack(true, TRACK);
        host.actor->Start();
        for (int i = 0; i < 300; ++i)
            host.Run(16);
        CHECK(host.Pos().x > 50.0f);
        CHECK(Played(g_server, "l_whisnr.wav") == 1);
        if (role == static_cast<uint32_t>(GAME_ROLE_LOCAL)) {
            CHECK(g_server.sent.empty());
            C_NetMessage state;
            host.actor->WriteState(&state);
            CHECK(state.BitPosition() == 0);
        } else {
            const S_vector at = host.Pos();
            CHECK(g_server.sent.size() > 4);
            const std::vector<S_SentMessage> sent = g_server.sent;
            Deliver(g_server, g_server, host.actor);
            CHECK(g_server.sent.size() == sent.size());
            CHECK_NEAR(host.Pos().x, at.x, 0.0001);
            CHECK(Played(g_server, "l_whisnr.wav") == 1);
        }
    }
}

}  // namespace

// ---- fakes
uint32_t g_gameRole = GAME_ROLE_LOCAL;
int g_localPlayerSlot;
S_NetPlayer *g_netPlayerTable;
int g_netPlayerCount;

C_Module::C_Module(int id, const char *) : m_id(id) {}
C_Module::~C_Module() {}
S_Checkpoint *C_CheckpointNetwork::Get(int) { return nullptr; }
int C_CheckpointNetwork::FindNearest(S_vector, float, float) const { return -1; }
S_CheckpointLink *S_Checkpoint::GetLink(int) { return nullptr; }

void C_CollisionWorld::AddVolume(S_CollisionVolume *) {}
void C_CollisionWorld::RemoveVolume(S_CollisionVolume *) {}
void C_CollisionWorld::MoveVolume(S_CollisionVolume *) {}
C_CollisionWorld::~C_CollisionWorld() {}
S_CollisionVolume *CollisionSphereTest(const S_vector &from, const S_vector &dir, float, S_vector *, S_vector *, uint32_t, uint32_t)
{
    if (!g_man || (from.x - MAN_X) * (from.x + dir.x - MAN_X) > 0.0f)
        return nullptr;
    static I3D_frame *frame = NewFrame(FRAME_MODEL, "man", S_vector(MAN_X, 0, 0), Identity(), Box(S_vector(0.3f, 1, 0.3f)));
    S_FrameData data = {};
    data.actor = g_man;
    SetFrameData(frame, data);
    g_manVolume.flags = 0x40;
    g_manVolume.frame = frame;
    return &g_manVolume;
}

C_SoundModule *GetSoundModule() { return nullptr; }
S_SoundFrame *C_SoundModule::RegisterSoundFrame(I3D_sound *sound, bool)
{
    auto *frame = static_cast<S_SoundFrame *>(std::calloc(1, sizeof(S_SoundFrame)));
    frame->sound = sound;
    return frame;
}
void S_SoundFrame::SetSectorFactor(float factor) { sectorFactor = factor; }

// A server alone has the mission's tracks too, for its trains; the other frames on tracks stay the clients' business.
void TestTracksLoaded()
{
    Fresh();
    I3D_frame *frame = NewFrame(FRAME_MODEL, "boat", S_vector(1, 2, 3), Identity(), Box(S_vector(1, 1, 1)));
    On(g_server);
    CHECK(g_trackModule.FindTrack(TRACK) != nullptr);
    CHECK(g_trackModule.CreatePlayer(TRACK, frame, nullptr) == nullptr);
    CHECK(g_trackModule.m_players.empty());
    g_lastDtaOpenFlag = -1;
    g_trackModule.LoadMissionData(true);
    CHECK(g_lastDtaOpenFlag != -1);                     // (tracks.dat asked for)
    g_trackModule.m_tracks.push_back(new C_Track(TRACK));
    g_trackModule.FreeMissionData(true);
    CHECK(g_trackModule.m_tracks.empty());
    // With a client's side here, that one's pass loads them, once.
    g_gameRole = GAME_ROLE_LOCAL;
    g_lastDtaOpenFlag = -1;
    g_trackModule.LoadMissionData(true);
    CHECK(g_lastDtaOpenFlag == -1);
    g_trackModule.LoadMissionData(false);
    CHECK(g_lastDtaOpenFlag != -1);
}

int main()
{
    InstallTwoMachines();
    InstallFakeSounds();
    g_sceneVt[I3D_SLOT_INDEX(0x7C, 0x5C)] = reinterpret_cast<void *>(F_SceneFindFrame);
    *reinterpret_cast<I3D_frame **>(g_sceneBytes + LS3D_OFFSET(0x15C, 0x1B8)) =   // (GetActiveCamera)
        NewFrame(FRAME_CAMERA, "camera", S_vector(5, 2, 0), Identity(), Box(S_vector(0.1f, 0.1f, 0.1f)));
    // A line of 800 m along x with a bend, 10 m/s.
    auto *track = new C_Track(TRACK);
    for (int i = 0; i <= 40; ++i)
        track->AddKey(S_vector(static_cast<float>(i) * 20.0f, 0, i > 10 ? static_cast<float>(i - 10) * 2.0f : 0.0f), Identity(), 10.0f);
    g_trackModule.m_tracks.push_back(track);
    TestRun();
    TestKeepsUp();
    TestWhistle();
    TestRunOver();
    TestLateJoiner();
    TestUnknownTrack();
    TestRestart();
    TestHosts();
    TestTracksLoaded();                                 // (the last one: it frees the tracks)
    std::printf("train_net: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
