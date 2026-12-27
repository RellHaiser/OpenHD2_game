// The strikes the radios call in (game/heavy_fire_support.cpp), the engine and the game faked: what the server sends, and
// the artillery's shells on the server and the clients. MinGW; build.bat and build_112.bat (HD2_COMPAT_112);
// run heavy_fire_support_test.exe ("heavy_fire_support: N checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>

#define protected public
#define private public
#include "game/actors_module.h"
#include "game/collision.h"
#include "game/compat_112.h"
#include "game/game.h"
#include "game/heavy_fire_support.h"
#include "game/human.h"
#include "game/particles.h"
#include "game/pending.h"
#include "game/resource_cache.h"
#include "game/shots.h"
#include "game/sound_module.h"
#include "game/world.h"
#include "ls3d/i3d.h"
#include "ls3d/igraph.h"
#include "net/bitstream.h"
#include "net/net_game.h"
#undef private
#undef protected

extern C_HeavyFireSupport g_heavyFireSupport;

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
constexpr bool COMPAT = HD2_COMPAT_112 != 0;
constexpr int SHELLS = 20, SHELL_GAP = 650;
constexpr int GROUND = 0x44;                            // the ground's material
constexpr int STEP = 10;                                // ms a step

// A zeroed object without its constructor (its class is not linked).
template <class T> T *Raw()
{
    char *memory = static_cast<char *>(::operator new(sizeof(T) + 16));
    memory += (16 - reinterpret_cast<uintptr_t>(memory) % 16) % 16;
    std::memset(static_cast<void *>(memory), 0, sizeof(T));
    return reinterpret_cast<T *>(memory);
}

// What happened, with the time it did.
struct S_At {
    int time;
    S_vector pos;
};
struct S_Blow : S_At {
    float range, damage;
    C_Actor *source;
};
int g_now;
std::vector<S_Blow> g_explosions;
std::vector<S_At> g_blasts;                             // the clients' effects
std::vector<S_At> g_sent;                               // SendExplosionEffect
std::vector<int> g_sentMaterials;
std::vector<const char *> g_voices;                     // the sounds with a file's name
std::vector<uint32_t> g_message;                        // the values of the last message written
int g_messages;
size_t g_read;
std::vector<C_Actor *> g_actors(64);
int g_material = GROUND;
alignas(16) unsigned char g_soundModuleBytes[0x400];
alignas(16) unsigned char g_messageBytes[0x100];
S_CollisionVolume g_ground;

void Clear(uint32_t role)
{
    g_gameRole = role;
    g_now = 0;
    g_explosions.clear();
    g_blasts.clear();
    g_sent.clear();
    g_sentMaterials.clear();
    g_voices.clear();
    g_message.clear();
    g_messages = 0;
    g_heavyFireSupport.StopMission(true);
    g_heavyFireSupport.StartMission(true);
}

C_BitStream *Message() { return reinterpret_cast<C_BitStream *>(g_messageBytes); }

}  // namespace

// ---- the game's and the engine's
uint32_t g_gameRole;
uint32_t g_materialCount = 0x60;
C_Module::C_Module(int id, const char *) : m_id(id) {}
C_Module::~C_Module() {}
// (fire_support.toml's and effects.toml's)
const game_tables::S_FireSupport &game_tables::FireSupport()
{
    static const S_FireSupport support = [] {
        S_FireSupport original;
        original.airAttack = {60.0f, 15000, 15000};
        for (S_Planes &kind : original.planes)
            kind = {"", 30.0f, 0, 2, 1000.0f, 10.0f};
        original.artillery = {300.0f, 7000, 7000, SHELLS, SHELL_GAP, 10.0f, 1000.0f, 20.0f, 10.0f};
        return original;
    }();
    return support;
}
const game_tables::S_Effects &game_tables::Effects()
{
    static const S_Effects effects;
    return effects;
}
template <> HRESULT C_ResourceCache<I3D_model>::OpenInto(I3D_model *, const char *, uint32_t, void *, void *, int) { return I3D_OK; }
template <> HRESULT C_ResourceCache<I3D_sound>::OpenInto(I3D_sound *, const char *, uint32_t, void *, void *, int) { return I3D_OK; }
C_game *GetGame() { return nullptr; }
C_SoundModule *GetSoundModule() { return reinterpret_cast<C_SoundModule *>(g_soundModuleBytes); }
int C_SoundModule::Play(const S_SoundRequest &request)
{
    if (request.fileName)
        g_voices.push_back(request.fileName);
    return 1;
}
int C_SoundModule::GetDubbingSampleSize(int) { return 5000; }
void C_SoundModule::Stop(int *) {}
I3D_sound *C_SoundModule::GetSound(int) const { return nullptr; }
C_Actor *C_ActorsModule::GetActor(int index) const { return g_actors[static_cast<size_t>(index)]; }
extern "C" float RandFloat() { return 0.5f; }
int C_ParticlesModule::CreateAt(int, const S_vector &pos, const S_vector &, I3D_frame *, bool, bool)
{
    g_blasts.push_back({g_now, pos});
    return 1;
}
void S_Explosion::Execute()
{
    S_Blow blow;
    blow.time = g_now;
    blow.pos = pos;
    blow.range = range;
    blow.damage = damage;
    blow.source = source;
    g_explosions.push_back(blow);
}
void SendExplosionEffect(const S_vector &pos, int material)
{
    g_sent.push_back({g_now, pos});
    g_sentMaterials.push_back(material);
}
// Flat ground at y 7.
S_CollisionVolume *CollisionRayTest(const S_vector &from, const S_vector &, S_vector *hit, S_vector *, uint32_t, uint32_t)
{
    *hit = S_vector(from.x, 7.0f, from.z);
    g_ground.flags = static_cast<uint32_t>(g_material) << 24;
    return &g_ground;
}
C_BitStream *C_NetGame::CreateMessage(int type, int)
{
    CHECK(type == MODULE_HEAVY_FIRE_SUPPORT);
    g_message.clear();
    return Message();
}
void C_NetGame::SendNetMessage(C_BitStream *) { ++g_messages; }
void C_BitStream::WriteBits(uint32_t value, int) { g_message.push_back(value); }
uint32_t C_BitStream::ReadBits(int) { return g_read < g_message.size() ? g_message[g_read++] : 0; }

namespace {

// The sound driver, which says that there is no sound: only the planes' radio asks it.
struct S_NoSound {
    static uint32_t __stdcall No(void *) { return 0; }
    void *slots[64];
    void **table = slots;
    S_NoSound()
    {
        for (void *&slot : slots)
            slot = reinterpret_cast<void *>(&No);
    }
};

S_ArtilleryRequest Artillery(C_Human *caller, float x = 120.25f, float z = -45.5f)
{
    S_ArtilleryRequest request = {};
    request.x = x;
    request.z = z;
    request.caller = caller;
    request.team = 1;
    return request;
}

// Runs the strikes until they are over (at most 30 s); the time it took.
int Run()
{
    while (g_now < 30000 && !(g_heavyFireSupport.m_artillery.empty() && g_heavyFireSupport.m_airStrikes.empty())) {
        g_now += STEP;
        if (g_gameRole & GAME_ROLE_CLIENT)
            g_heavyFireSupport.Update(STEP);
        g_heavyFireSupport.Tick(STEP);
    }
    return g_now;
}

// The other side gets the last message.
void Receive()
{
    const std::vector<uint32_t> message = g_message;
    Clear(CLIENT);
    g_message = message;
    g_read = 0;
    g_heavyFireSupport.OnMessage(Message());
}

bool Near(const S_vector &a, const S_vector &b) { return a.x == b.x && a.z == b.z; }

void TestServer(C_Human *caller)
{
    Clear(SERVER);
    CHECK(g_heavyFireSupport.RequestArtillery(Artillery(caller)) == I_HeavyFireSupport::REQUEST_SENT);
    // One at a time per team.
    CHECK(g_heavyFireSupport.RequestArtillery(Artillery(caller)) == I_HeavyFireSupport::REQUEST_BUSY);
    const int time = Run();
    CHECK(time >= 14000 && time < C_ActorsModule::REMOVAL_DELAY);
    CHECK(g_blasts.empty() && g_voices.empty());
    CHECK(static_cast<int>(g_explosions.size()) == SHELLS);
    if (g_explosions.empty())
        return;
    // The first as the original's only one, the others around it.
    CHECK(g_explosions[0].time == 7000 && g_explosions[0].range == 20.0f);
    CHECK(Near(g_explosions[0].pos, S_vector(120.25f, 0.0f, -45.5f)) && g_explosions[0].pos.y == 8.0f);
    for (size_t i = 0; i < g_explosions.size(); ++i) {
        const S_Blow &shell = g_explosions[i];
        CHECK(shell.damage == 1000.0f && shell.source == caller);
        CHECK(std::fabs(shell.pos.x - 120.25f) <= 10.0f && std::fabs(shell.pos.z + 45.5f) <= 10.0f);
        if (i == 0)
            continue;
        CHECK(shell.range == 10.0f);
        const int gap = shell.time - g_explosions[i - 1].time;
        CHECK(gap >= 0 && gap <= SHELL_GAP);
        CHECK(!Near(shell.pos, g_explosions[i - 1].pos));
    }
    CHECK(static_cast<int>(g_sent.size()) == (COMPAT ? SHELLS : 0));
    CHECK(g_messages == (COMPAT ? 0 : 1));
    // The team may call again.
    CHECK(g_heavyFireSupport.RequestArtillery(Artillery(caller)) == I_HeavyFireSupport::REQUEST_SENT);
}

// The full game: a client shows a blast for each of the server's explosions, there and then.
void TestClient(C_Human *caller)
{
    Clear(SERVER);
    g_heavyFireSupport.RequestArtillery(Artillery(caller));
    CHECK(g_message.size() == 5 && g_message[4] == 5);
    Run();
    const std::vector<S_Blow> server = g_explosions;
    Clear(SERVER);
    g_heavyFireSupport.RequestArtillery(Artillery(caller));
    Receive();
    CHECK(g_heavyFireSupport.m_artillery.size() == 1 && g_heavyFireSupport.m_artillery[0]->m_caller == caller);
    Run();
    CHECK(g_heavyFireSupport.m_artillery.empty());
    CHECK(g_voices.size() == 2);
    CHECK(g_blasts.size() == server.size() && g_explosions.size() == server.size());
    for (size_t i = 0; i < server.size() && i < g_blasts.size(); ++i)
        CHECK(g_blasts[i].time == server[i].time && Near(g_blasts[i].pos, server[i].pos));
    // A caller this client does not have: no radio, the same shells.
    Clear(SERVER);
    g_heavyFireSupport.RequestArtillery(Artillery(caller));
    g_actors[5] = nullptr;
    Receive();
    Run();
    CHECK(g_voices.empty() && static_cast<int>(g_blasts.size()) == SHELLS);
    g_actors[5] = caller;
}

// The end of a client's strike must not write past the module (the original's crash).
void TestPastTheModule()
{
    alignas(16) static unsigned char place[sizeof(C_HeavyFireSupport) + 64];
    std::memset(place, 0xAB, sizeof place);
    Clear(CLIENT);
    C_HeavyFireSupport *module = new (place) C_HeavyFireSupport(MODULE_HEAVY_FIRE_SUPPORT, "test");
    module->StartMission(false);
    module->m_busy[0] = module->m_busy[1] = module->m_busy[2] = module->m_busy[3] = true;
    module->m_artillery.push_back(new C_ArtilleryStrike(S_vector4{1.0f, 300.0f, 2.0f, 0.0f}, 2, nullptr));
    for (int time = 0; time < 30000 && !module->m_artillery.empty(); time += STEP)
        module->Update(STEP);
    CHECK(module->m_artillery.empty());
    for (const bool busy : module->m_busy)
        CHECK(busy);
    for (size_t i = sizeof(C_HeavyFireSupport); i < sizeof place; ++i)
        CHECK(place[i] == 0xAB);
    module->~C_HeavyFireSupport();
}

// A game that hosts and plays: the explosions once, and what it shows once.
void TestListening(C_Human *caller)
{
    Clear(LISTENING);
    g_heavyFireSupport.RequestArtillery(Artillery(caller));
    // (Its own message comes back to it.)
    g_read = 0;
    if (!COMPAT)
        g_heavyFireSupport.OnMessage(Message());
    CHECK(g_heavyFireSupport.m_artillery.size() == 1);
    Run();
    CHECK(static_cast<int>(g_explosions.size()) == SHELLS && g_voices.size() == 2);
    CHECK(static_cast<int>(g_blasts.size()) == (COMPAT ? 0 : SHELLS));
    CHECK(static_cast<int>(g_sent.size()) == (COMPAT ? SHELLS : 0));
}

// The 1.12-compatible build: every shell sent as an explosion, with a material the clients have.
void TestSentShells(C_Human *caller)
{
    for (const int material : {GROUND, 0xF0}) {
        g_material = material;
        Clear(SERVER);
        g_heavyFireSupport.RequestArtillery(Artillery(caller));
        Run();
        CHECK(g_messages == 0 && g_sent.size() == g_explosions.size());
        for (size_t i = 0; i < g_sent.size(); ++i) {
            CHECK(g_sent[i].time == g_explosions[i].time && Near(g_sent[i].pos, g_explosions[i].pos));
            CHECK(g_sentMaterials[i] == (material == GROUND ? GROUND : 0));
        }
    }
    g_material = GROUND;
}

// A long frame lets all shells due fall; however the time is cut, they are the same.
void TestFrames(C_Human *caller)
{
    Clear(SERVER);
    g_heavyFireSupport.RequestArtillery(Artillery(caller));
    Run();
    const std::vector<S_Blow> fine = g_explosions;
    Clear(SERVER);
    g_heavyFireSupport.RequestArtillery(Artillery(caller));
    g_heavyFireSupport.Tick(25000);
    CHECK(g_heavyFireSupport.m_artillery.empty() && g_explosions.size() == fine.size());
    for (size_t i = 0; i < fine.size() && i < g_explosions.size(); ++i)
        CHECK(Near(g_explosions[i].pos, fine[i].pos));
}

// Wherever it is called: all shells, and over before a caller who left is deleted.
void TestTargets(C_Human *caller)
{
    int longest = 0;
    float longestX = 0.0f;                              // the target of the longest
    for (int i = 0; i < 2000; ++i) {
        const float x = static_cast<float>(i) * 1.37f - 900.0f;
        const C_ArtilleryStrike strike(S_vector4{x, 300.0f, 3.1f, 0.0f}, 1, caller);
        const int last = 7000 + strike.m_shells[SHELLS - 1].time;
        if (last > longest) {
            longest = last;
            longestX = x;
        }
    }
    // (One that goes on longer than the original's 14 s keeps its last shells.)
    CHECK(longest > 14500 && longest < C_ActorsModule::REMOVAL_DELAY);
    Clear(SERVER);
    g_heavyFireSupport.RequestArtillery(Artillery(caller, longestX, 3.1f));
    Run();
    CHECK(static_cast<int>(g_explosions.size()) == SHELLS);
    CHECK(7000 + (SHELLS - 1) * (SHELL_GAP - 1) + 100 < C_ActorsModule::REMOVAL_DELAY);
}

void TestNewRound(C_Human *caller)
{
    Clear(SERVER);
    g_heavyFireSupport.RequestArtillery(Artillery(caller));
    g_heavyFireSupport.RestartMission(true);
    CHECK(g_heavyFireSupport.m_artillery.empty());
    CHECK(g_heavyFireSupport.RequestArtillery(Artillery(caller)) == I_HeavyFireSupport::REQUEST_SENT);
}

// The planes: the caller's id goes out, and the client finds him.
void TestAirAttack(C_Human *caller)
{
    S_AirAttackRequest request = {};
    request.dirX = 1.0f;
    request.caller = caller;
    request.team = 1;                                   // (no planes: their models need the engine)
    for (C_Human *human : {caller, static_cast<C_Human *>(nullptr)}) {
        Clear(SERVER);
        request.caller = human;
        CHECK(g_heavyFireSupport.RequestAirAttack(request) == I_HeavyFireSupport::REQUEST_SENT);
        CHECK(g_messages == 1 && g_message.size() == 10 && g_message[9] == (human ? 5u : 0xFFFFFFFFu));
        Receive();
        CHECK(g_heavyFireSupport.m_airStrikes.size() == 1 && g_heavyFireSupport.m_airStrikes[0]->m_caller == human);
    }
}

}  // namespace

ISND_driver *ISndGetDriver()
{
    static S_NoSound driver;
    return reinterpret_cast<ISND_driver *>(&driver.table);
}
I3D_driver *I3DGetDriver() { return nullptr; }

int main()
{
    C_Human *caller = Raw<C_Human>();
    caller->m_type = ACTOR_HUMAN;
    caller->m_netId = 5;
    g_actors[5] = caller;
    TestServer(caller);
    TestListening(caller);
    TestPastTheModule();
    TestFrames(caller);
    TestTargets(caller);
    TestNewRound(caller);
    TestAirAttack(caller);
    if (COMPAT)
        TestSentShells(caller);
    else
        TestClient(caller);
    Clear(SERVER);
    std::printf("heavy_fire_support: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
