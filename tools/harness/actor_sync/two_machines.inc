// Two machines of a network game in one process, for the suites of the actors that OpenHD2 1.14 put into network games: the
// game's real replication (net/net_object.cpp, net/net_track.cpp), actor place (game/actor_net.cpp), actor base (game/actor.cpp)
// and bit streams between them; the engine is common/fake_engine.inc's. The machines share the scene: each has its own frames.
// Include after the game's headers, inside no namespace.
#if defined(_WIN32)
extern "C" unsigned int __cdecl _controlfp(unsigned int, unsigned int);   // (not declared with -std=c++17)
#endif
#include "../common/fake_engine.inc"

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
#define CHECK_NEAR(a, b, eps)                                                       \
    do {                                                                            \
        ++checks;                                                                   \
        const double a_ = (a), b_ = (b);                                            \
        if (!(std::fabs(a_ - b_) <= (eps))) {                                       \
            ++failures;                                                             \
            std::printf("FAIL %s:%d: %s = %g, %s = %g\n", __func__, __LINE__, #a, a_, #b, b_); \
        }                                                                           \
    } while (0)

constexpr int ACTOR_ID = 100;

S_NetQuantization g_levelValue, g_levelDelta, g_levelRate;

struct S_SentMessage {
    int actor;
    std::vector<uint32_t> bits;                         // (from after the actor's id)
    uint32_t size;
};

struct S_Machine {
    uint32_t role;
    int slot;                                           // its player (-1: a dedicated server)
    C_NetReplication *replication = nullptr;
    std::vector<S_SentMessage> sent;
};
S_Machine g_server = {GAME_ROLE_SERVER, -1, nullptr, {}}, g_client = {GAME_ROLE_CLIENT, 1, nullptr, {}},
          g_late = {GAME_ROLE_CLIENT, 2, nullptr, {}};
S_Machine *g_machine = &g_server;

// This machine's code runs from here on.
void On(S_Machine &machine)
{
    g_machine = &machine;
    g_gameRole = machine.role;
    g_localPlayerSlot = machine.slot;
    g_netReplication = machine.replication;
    g_netServerSide = (machine.role & GAME_ROLE_SERVER) != 0;
}

NetStateHandler NoReader(int) { return nullptr; }
NetMessageFactory NoFactory(int) { return nullptr; }

// As C_NetGame::MakeReplication and SetLevelBounds: a level of 400 m around the origin, 100 m high.
void Connect(S_Machine &machine)
{
    On(machine);
    delete machine.replication;
    g_netReplication = machine.replication = new C_NetReplication;
    g_netReplication->SetFactories(NoReader, NoFactory);
    g_levelValue.Setup({400, 100, 400, 0}, {-200, -50, -200, 0}, {0.01f, 0.0013f, 0.01f, 0}, 100);
    g_levelDelta.Setup({0.6f, 0.6f, 0.6f, 0}, {-0.3f, -0.3f, -0.3f, 0}, {0.005f, 0.007f, 0.005f, 0}, 100);
    g_levelRate.Setup({15, 15, 15, 0}, {-7.5f, -7.5f, -7.5f, 0}, {0.1f, 0.1f, 0.1f, 0}, 100);
    g_netReplication->SetReadQuantizations(&g_levelValue, &g_levelDelta, &g_levelRate);
    g_netReplication->SetWriteQuantizations(&g_levelValue, &g_levelDelta, &g_levelRate);
    g_netReplication->SetField2(0x3B);
    g_netReplication->SetLag(0.035f);
    g_netReplication->Enable();
    machine.sent.clear();
}

// A packet of the replication from one machine to another. Returns the bits it took.
uint32_t SendPlaces(S_Machine &from, S_Machine &to)
{
    C_NetMessage packet;
    On(from);
    g_netReplication->Write(&packet, 0, false);
    const uint32_t bits = packet.BitPosition();
    packet.ResetPosition();
    On(to);
    g_netReplication->Read(&packet, 1, false);
    CHECK(packet.BitPosition() == bits);                // (read to its end)
    return bits;
}

// The actor messages `from` sent since the last time, given to `actor` (another machine's).
int Deliver(S_Machine &from, S_Machine &to, C_Actor *actor)
{
    On(to);
    for (const S_SentMessage &message : from.sent) {
        C_NetMessage stream;
        stream.Attach(const_cast<uint32_t *>(message.bits.data()), static_cast<uint32_t>(message.bits.size()) * 32);
        stream.ReadBits(10);
        actor->OnMessage(&stream);
        CHECK(stream.BitPosition() == message.size);    // (every bit written is read, and no more)
    }
    return static_cast<int>(from.sent.size());
}

// What a joining client is told of `actor`, read by its own copy. Returns the bits it took.
uint32_t Join(S_Machine &from, C_Actor *actor, S_Machine &to, C_Actor *copy)
{
    C_NetMessage state;
    On(from);
    actor->WriteState(&state);
    const uint32_t bits = state.BitPosition();
    state.WriteBits(0x5A5A, 16);                        // (the next actor's)
    state.ResetPosition();
    On(to);
    copy->ReadState(&state);
    CHECK(state.BitPosition() == bits);
    CHECK(state.ReadBits(16) == 0x5A5A);
    return bits;
}

void SetGameTime(uint32_t time) { *const_cast<uint32_t *>(&GetGame()->m_time) = time; }

void __stdcall F_SetWorldDir(I3D_frame *self, const S_vector &dir, float roll) { F_SetDir(self, dir, roll); }
void __stdcall F_FrameTick(I3D_frame *, int) {}

void InstallTwoMachines()
{
    InstallFakeEngine();
    g_frameVt[0x1C / 4] = reinterpret_cast<void *>(F_SetWorldDir);
    g_frameVt[0x20 / 4] = reinterpret_cast<void *>(F_FrameTick);
    GetGame()->m_scene = reinterpret_cast<I3D_scene *>(g_sceneBytes);
}

}  // namespace

// ---- the actor messages (game/actors_module.cpp's), kept for Deliver
C_BitStream *CreateActorMessage(int id, bool)
{
    auto *message = new C_NetMessage;
    message->WriteBits(static_cast<uint32_t>(id), 10);
    return message;
}
void SendActorMessage(C_BitStream *msg)
{
    const uint32_t bits = msg->BitPosition();
    const uint32_t *data = msg->Data();
    g_machine->sent.push_back({static_cast<int>(data[0] & 0x3FF), {data, data + (bits + 31) / 32}, bits});
    delete static_cast<C_NetMessage *>(msg);
}

// ---- what game/actor.cpp needs
void C_ActorsModule::SetActorActive(C_Actor *actor, bool active)
{
    actor->SetActiveIndex(active ? 0 : -1);
}
void C_TemporaryActorsList::SetActorActive(C_Actor *, bool) {}
void ForgetActor(C_Actor *) {}
C_ItemContainer::C_ItemContainer(int kind) : m_kind(kind) {}
C_ItemStore::C_ItemStore(int kind) : C_ItemContainer(kind) {}
C_ItemStore::~C_ItemStore() {}
float C_ItemStore::GetTotalWeight() { return 0.0f; }
float C_ItemStore::GetTotalSpace() { return 0.0f; }
int C_ItemStore::CountItems(int) { return 0; }
int C_ItemStore::AddItem(C_Item *, C_Item **, int) { return -1; }
int C_ItemStore::RemoveItem(C_Item *, int) { return -1; }
void C_ItemStore::Clear() {}
bool SaveActorItems(C_Actor *, C_chunk &) { return true; }
bool LoadActorItems(C_Actor *, C_chunk &) { return true; }
C_str C_GameTexts::Get(int) const { return C_str("name"); }
