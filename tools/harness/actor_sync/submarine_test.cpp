// Submersibles in network games (game/submarine.cpp as it is) between two machines (two_machines.inc). MinGW; build_submarine.bat;
// run submarine_test.exe ("submarine: N checks, 0 failures").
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
#include "game/camera_module.h"
#include "game/collision.h"
#include "game/frame_volume.h"
#include "game/game.h"
#include "game/human.h"
#include "game/items.h"
#include "game/items_module.h"
#include "game/pending.h"
#include "game/profile.h"
#include "game/sound_module.h"
#include "game/submarine.h"
#include "ls3d/i3d.h"
#include "ls3d/rw_data.h"
#include "net/bitstream.h"
#include "net/net_object.h"
#include "net/net_track.h"
#undef private
#undef protected

#include "two_machines.inc"

namespace {

alignas(16) uint8_t g_settingsBytes[sizeof(S_MultiplayerSettings)];
S_MultiplayerSettings &g_settings = *reinterpret_cast<S_MultiplayerSettings *>(g_settingsBytes);
bool g_wall;                                            // the hull meets something
int g_soundsMade;

// A submersible at the origin, heading +x; its frames as the model's.
struct S_Boat {
    I3D_frame *root;
    C_Submarine *actor;
    S_Machine *machine;

    explicit S_Boat(S_Machine &on) : machine(&on)
    {
        root = NewFrame(FRAME_MODEL, "sub", S_vector(0, 0, 0), YawQuat(-1.5707964f), Box(S_vector(1, 1, 3)), "", g_sector);
        I3D_frame *body = NewFrame(FRAME_VISUAL, "BODY", S_vector(0, 0, 0), Identity(), Box(S_vector(1, 1, 3)), "", root);
        NewFrame(FRAME_DUMMY, "SEAT00", S_vector(0, 1, 1), Identity(), Box(S_vector(0.1f, 0.1f, 0.1f)), "SEAT0", body);
        NewFrame(FRAME_DUMMY, "SEAT01", S_vector(0, 1, -1), Identity(), Box(S_vector(0.1f, 0.1f, 0.1f)), "SEAT0", body);
        NewFrame(FRAME_VISUAL, "sroub", S_vector(0, 0, -3), Identity(), Box(S_vector(0.2f, 0.2f, 0.2f)), "", root);
        I3D_frame *hull = NewFrame(FRAME_DUMMY, "BODYCOLB00", S_vector(0, 0, 0), Identity(), Box(S_vector(1, 1, 3)), "", root);
        NewFrame(FRAME_DUMMY, "hull0", S_vector(0, 0, 0), Identity(), Box(S_vector(1, 1, 3)), "", hull);
        NewFrame(FRAME_DUMMY, "hull1", S_vector(0, 0, 2), Identity(), Box(S_vector(1, 1, 1)), "", hull);
        On(on);
        actor = new C_Submarine();
        actor->SetFrame(root);
        actor->SetNetId(ACTOR_ID);
        actor->m_maxWaterLevel = 2.0f;
    }
    void Start()
    {
        On(*machine);
        if (g_gameRole & GAME_ROLE_SERVER)
            actor->StartMission(true);
        if (g_gameRole & GAME_ROLE_CLIENT)
            actor->StartMission(false);
    }
    // A frame of the client's, or a tick of a server's without a client side.
    void Run(int ms)
    {
        On(*machine);
        if (g_gameRole & GAME_ROLE_CLIENT) {
            actor->Update(ms);
        } else {
            actor->Tick(ms);
        }
    }
    S_vector Pos() const { return root->GetWorldPos(); }
    S_vector Dir() const { return root->GetWorldDir(); }
    ~S_Boat()
    {
        On(*machine);
        if (g_gameRole & GAME_ROLE_SERVER)
            actor->StopMission(true);
        if (g_gameRole & GAME_ROLE_CLIENT)
            actor->StopMission(false);
        delete actor;
    }
};

// A soldier: a player in slot `slot`, or the server's own (-1).
C_Human *Soldier(int slot, int team = 0)
{
    char *memory = static_cast<char *>(::operator new(sizeof(C_Human) + 16));
    memory += (16 - reinterpret_cast<uintptr_t>(memory) % 16) % 16;
    std::memset(static_cast<void *>(memory), 0, sizeof(C_Human));
    C_Human *human = reinterpret_cast<C_Human *>(memory);
    human->m_type = ACTOR_HUMAN;
    human->m_netId = slot >= 0 ? slot : 40;
    human->m_role = slot >= 0 ? HUMAN_ROLE_PLAYER : HUMAN_ROLE_ENEMY;
    human->m_stats[STAT_HEALTH] = 100;
    human->m_inPlay = true;
    human->m_group = team;                              // (GetTeam below)
    human->m_frame = NewFrame(FRAME_MODEL, "human", S_vector(0, 0, 0), Identity(), Box(S_vector(0.3f, 1, 0.3f)), "", g_sector);
    return human;
}

// `ms` of the game: the client at 50 frames a second, the server's ticks of 100 ms, a packet each way a tick.
void Run(S_Boat &server, S_Boat &client, int ms)
{
    static uint32_t now = 1000;
    for (int t = 0; t < ms; t += 20) {
        now += 20;
        SetGameTime(now);
        client.Run(20);
        if (t % 100 == 80) {
            server.Run(100);
            SendPlaces(*client.machine, *server.machine);
            SendPlaces(*server.machine, *client.machine);
        }
    }
}

void Fresh(bool allowed = true)
{
    g_server.role = GAME_ROLE_SERVER;
    g_server.slot = -1;
    Connect(g_server);
    Connect(g_client);
    Connect(g_late);
    g_wall = false;
    g_settings.allowVehicles = allowed;
}

void TestClientSetUp()
{
    Fresh();
    g_soundsMade = 0;
    S_Boat client(g_client);
    client.Start();
    CHECK(client.actor->m_volumes.size() == 2);         // solid, so that the action menu finds it
    CHECK(client.actor->m_camera != nullptr);
    CHECK(g_soundsMade == 5);
    CHECK(client.actor->m_place.IsOn());
    CHECK(!client.actor->IsSeatBlocked(0));
    // A listen server sets up one time.
    g_server.role = GAME_ROLE_SERVER | GAME_ROLE_CLIENT;
    g_server.slot = 0;
    g_soundsMade = 0;
    S_Boat host(g_server);
    host.Start();
    CHECK(host.actor->m_volumes.size() == 2);
    CHECK(g_soundsMade == 5);
}

void TestPilotOnClient()
{
    Fresh();
    S_Boat server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.actor->SetSeatOccupant(0, Soldier(1));
    On(g_client);
    client.actor->SetSeatOccupant(0, Soldier(1));
    client.actor->SetControls(1.0f, 0.0f, -1.0f);
    Run(server, client, 4000);
    // 1 m/s² for 4 s forward, and down at 1 m/s² to 1 m/s.
    CHECK_NEAR(client.actor->GetSpeed(), 4.0, 0.05);
    CHECK_NEAR(client.Pos().x, 8.0, 0.2);
    CHECK_NEAR(client.Pos().y, -3.5, 0.2);
    CHECK_NEAR(server.Pos().x, client.Pos().x, 0.6);
    CHECK_NEAR(server.Pos().y, client.Pos().y, 0.2);
    CHECK_NEAR(server.actor->GetSpeed(), 4.0, 0.3);
    CHECK_NEAR(server.actor->m_climb, -1.0, 0.1);
    // Turned.
    client.actor->SetControls(1.0f, 1.0f, 0.0f);
    Run(server, client, 5000);
    CHECK(std::fabs(client.Dir().z) > 0.2f);
    CHECK_NEAR(server.Dir().z, client.Dir().z, 0.06);
    // The pilot gets out: the server takes it over, and it runs down.
    On(g_client);
    client.actor->LeaveSeat(0);
    On(g_server);
    server.actor->LeaveSeat(0);
    const float speed = server.actor->GetSpeed();
    CHECK(speed > 4.0f);
    Run(server, client, 1000);
    CHECK_NEAR(server.actor->GetSpeed(), speed - 1.0f, 0.3);
    Run(server, client, 8000);
    CHECK(server.actor->GetSpeed() == 0.0f);
    CHECK_NEAR(client.actor->GetSpeed(), 0.0, 0.001);
    CHECK_NEAR(client.Pos().x, server.Pos().x, 0.03);
    CHECK_NEAR(client.Pos().y, server.Pos().y, 0.03);
    CHECK_NEAR(client.Pos().z, server.Pos().z, 0.03);
}

// The pilot lets it run down and gets out: the machine that moved it goes to the server's place too, though neither moves.
void TestPilotStopsAndLeaves()
{
    Fresh();
    S_Boat server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.actor->SetSeatOccupant(0, Soldier(1));
    On(g_client);
    client.actor->SetSeatOccupant(0, Soldier(1));
    client.actor->SetControls(1.0f, 0.0f, 0.0f);
    Run(server, client, 4000);
    client.actor->SetControls(0.0f, 0.0f, 0.0f);
    Run(server, client, 6000);
    CHECK(client.actor->GetSpeed() == 0.0f);
    // The server's copy as far behind as a slow link leaves it.
    On(g_server);
    S_vector4 behind = server.actor->GetPosition4();
    behind.x -= 0.5f;
    server.actor->LeaveSeat(0);
    server.actor->SetPosition4(behind);
    server.actor->GetFrame()->SetPos(S_vector(behind.x, behind.y, behind.z));
    server.actor->GetFrame()->Update();
    On(g_client);
    client.actor->LeaveSeat(0);
    CHECK(std::fabs(client.Pos().x - server.Pos().x) > 0.4f);
    Run(server, client, 2000);
    CHECK_NEAR(client.Pos().x, server.Pos().x, 0.03);
}

void TestServersSoldierPilots()
{
    // The server's own soldiers are its: the client follows, its copy's controls do nothing.
    Fresh();
    S_Boat server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.actor->SetSeatOccupant(0, Soldier(-1));
    server.actor->SetControls(-1.0f, 0.0f, 0.0f);
    On(g_client);
    client.actor->SetSeatOccupant(0, Soldier(-1));
    client.actor->SetControls(1.0f, 0.0f, 1.0f);
    Run(server, client, 3000);
    CHECK(server.Pos().x < -4.0f);
    CHECK_NEAR(client.Pos().x, server.Pos().x, 0.5);
    CHECK(client.actor->GetSpeed() < -2.0f);            // (backwards: the sign too)
}

void TestLateJoiner()
{
    Fresh();
    S_Boat server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_client);
    client.actor->SetSeatOccupant(0, Soldier(1));
    client.actor->SetControls(1.0f, 0.0f, 0.0f);
    On(g_server);
    server.actor->SetSeatOccupant(0, Soldier(1));
    Run(server, client, 5000);
    client.actor->SetControls(0.0f, 0.0f, 0.0f);
    Run(server, client, 7000);                          // (it stands still)
    CHECK(server.Pos().x > 10.0f);
    S_Boat late(g_late);
    late.Start();
    CHECK(Join(g_server, server.actor, g_late, late.actor) == 0);
    CHECK_NEAR(late.Pos().x, 0.0, 0.01);
    for (int t = 0; t < 1200; t += 100) {               // the whole place comes once a second
        server.Run(100);
        SendPlaces(g_server, g_late);
        late.Run(100);
    }
    CHECK_NEAR(late.Pos().x, server.Pos().x, 0.05);
    CHECK_NEAR(late.Dir().x, 1.0, 0.01);
}

void TestStandingForLateJoiner()
{
    // The message with the other objects' whole values is lost each second, as on a large map: a joining player is told where
    // a standing actor is all the same.
    for (int id = ACTOR_ID; id < ACTOR_ID + 9; ++id) {
        Fresh();
        On(g_server);
        C_NetObject *other = g_netReplication->FindObject(7, true);
        other->SetSendMask(NET_SEND_PROPERTIES);
        C_ActorPlace server, late;
        const S_vector4 there = {5, 1, 5, 0}, dir = {0, 0, 1, 0};
        server.Start(id, there, dir, {});
        On(g_late);
        late.Start(id, {0, 0, 0, 0}, dir, {});
        int lost = 0;
        for (int i = 0; i < 40; ++i) {
            On(g_server);
            server.Send(there, dir, 0.0f, S_vector(0, 0, 0), 100);
            other->Tick(0.1f);
            if (other->m_writtenTo == 0) {
                C_NetMessage packet;
                g_netReplication->Write(&packet, 0, false);
                ++lost;
            } else if (i >= 11) {                       // (it joins after the first ones)
                SendPlaces(g_server, g_late);
            }
            On(g_late);
            late.Receive(100);
        }
        CHECK(lost >= 3);
        CHECK_NEAR(late.GetPosition().x, 5.0, 0.02);
        On(g_late);
        late.Stop();
        On(g_server);
        server.Stop();
    }
}

void TestBlockedAndSurface()
{
    // Against a wall, and up at the surface, it goes nowhere: the others do not run ahead.
    Fresh();
    S_Boat server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.actor->SetSeatOccupant(0, Soldier(1));
    On(g_client);
    client.actor->SetSeatOccupant(0, Soldier(1));
    g_wall = true;
    client.actor->SetControls(1.0f, 0.0f, 0.0f);
    Run(server, client, 3000);
    CHECK_NEAR(client.Pos().x, 0.0, 0.01);
    CHECK_NEAR(server.Pos().x, 0.0, 0.03);
    g_wall = false;
    client.actor->SetControls(0.0f, 0.0f, 1.0f);
    client.actor->SetSpeed(0.0f);
    Run(server, client, 6000);
    CHECK_NEAR(client.Pos().y, 2.0, 0.001);
    CHECK_NEAR(server.Pos().y, 2.0, 0.03);
}

void TestRestart()
{
    Fresh();
    S_Boat server(g_server), client(g_client);
    server.Start();
    client.Start();
    On(g_server);
    server.actor->SetControls(1.0f, 0.0f, 0.0f);
    Run(server, client, 3000);
    CHECK(client.Pos().x > 3.0f);
    On(g_server);
    server.actor->RestartMission(true);
    On(g_client);
    client.actor->RestartMission(true);
    CHECK_NEAR(server.Pos().x, 0.0, 0.001);
    CHECK_NEAR(client.Pos().x, 0.0, 0.001);
    CHECK(client.actor->m_volumes.size() == 2);
    CHECK(server.actor->m_volumes.size() == 2);
    CHECK(g_client.replication->GetObjects().size() == 1);
    Run(server, client, 1500);
    CHECK_NEAR(client.Pos().x, 0.0, 0.03);
    CHECK(client.actor->IsActive());
}

void TestVehiclesNotAllowed()
{
    Fresh(false);
    S_Boat server(g_server), client(g_client);
    server.Start();
    client.Start();
    for (S_Boat *boat : {&server, &client}) {
        On(*boat->machine);
        CHECK(!boat->root->IsOn());
        CHECK(boat->actor->m_volumes.empty());
        CHECK(boat->actor->IsSeatBlocked(0) && boat->actor->IsSeatBlocked(1));
    }
    Run(server, client, 500);
    CHECK(!client.root->IsOn());
    On(g_client);
    client.actor->StopMission(false);
    CHECK(client.root->IsOn());
}

void TestEnemiesAboard()
{
    Fresh();
    S_Boat client(g_client);
    client.Start();
    C_Human *enemy = Soldier(3, 1), *self = Soldier(1, 0), *friendly = Soldier(4, 0);
    CHECK(!client.actor->HasEnemyAboard(self));
    client.actor->SetSeatOccupant(1, friendly);
    CHECK(!client.actor->HasEnemyAboard(self));
    client.actor->SetSeatOccupant(1, enemy);
    CHECK(client.actor->HasEnemyAboard(self));
    enemy->m_stats[STAT_HEALTH] = 0;
    CHECK(!client.actor->HasEnemyAboard(self));
}

void TestLocalGame()
{
    // Single player as before: one set-up, moved by Update, nothing replicated, allowVehicles not asked.
    Fresh(false);
    S_Machine local = {GAME_ROLE_LOCAL, 0, nullptr, {}};
    Connect(local);
    g_soundsMade = 0;
    {
        S_Boat boat(local);
        boat.Start();
        CHECK(g_soundsMade == 5);
        CHECK(boat.actor->m_volumes.size() == 2);
        CHECK(!boat.actor->m_place.IsOn());
        CHECK(!boat.actor->IsSeatBlocked(0));
        CHECK(!boat.actor->HasEnemyAboard(Soldier(1)));
        boat.actor->SetControls(1.0f, 0.0f, 0.0f);
        for (int i = 0; i < 100; ++i)
            boat.Run(20);
        CHECK_NEAR(boat.actor->GetSpeed(), 2.0, 0.01);
        CHECK_NEAR(boat.Pos().x, 2.02, 0.05);
        CHECK(local.replication->GetObjects().empty());
        CHECK(local.sent.empty());
    }
    delete local.replication;
    On(g_server);
}

}  // namespace

// ---- fakes
uint32_t g_gameRole = GAME_ROLE_LOCAL;
int g_localPlayerSlot;
S_MultiplayerSettings *g_settingsPointer = &g_settings;
S_MultiplayerSettings *&g_mpSettings = g_settingsPointer;
S_NetPlayer *g_netPlayerTable;
int g_netPlayerCount;

bool C_Human::IsSpectating() const { return false; }
bool C_Human::IsInPlay() const { return m_inPlay; }
int C_Human::GetTeam(bool) const { return m_group; }
bool C_game::IsFirstPersonView() const { return false; }

void C_CollisionWorld::AddVolume(S_CollisionVolume *) {}
void C_CollisionWorld::RemoveVolume(S_CollisionVolume *) {}
void C_CollisionWorld::MoveVolume(S_CollisionVolume *) {}
C_CollisionWorld::~C_CollisionWorld() {}
S_CollisionVolume *CollisionSphereTest(const S_vector &, const S_vector &, float, S_vector *hit, S_vector *normal, uint32_t, uint32_t)
{
    static S_CollisionVolume wall;
    if (!g_wall)
        return nullptr;
    if (hit)
        *hit = S_vector(0, 0, 0);
    if (normal)
        *normal = S_vector(-1, 0, 0);
    return &wall;
}

C_CameraFrameKeeper::C_CameraFrameKeeper(C_Actor *owner, I3D_frame *frame) : m_frame(frame), m_owner(owner) {}
C_CameraFrameKeeper::~C_CameraFrameKeeper() {}
bool C_CameraFrameKeeper::Update(int) { return true; }
bool C_CameraFrameKeeper::Restore() { return true; }

C_SoundModule *GetSoundModule() { return nullptr; }
int C_SoundModule::Play(const S_SoundRequest &) { return ++g_soundsMade; }
I3D_sound *C_SoundModule::GetSound(int) const { return nullptr; }
void C_SoundModule::Stop(int *slot) { *slot = -1; }

int main()
{
    InstallTwoMachines();
    TestClientSetUp();
    TestPilotOnClient();
    TestPilotStopsAndLeaves();
    TestServersSoldierPilots();
    TestLateJoiner();
    TestStandingForLateJoiner();
    TestBlockedAndSurface();
    TestRestart();
    TestVehiclesNotAllowed();
    TestEnemiesAboard();
    TestLocalGame();
    std::printf("submarine: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
