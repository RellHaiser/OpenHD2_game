// Surrendered and tied-up enemies in co-op: whom the server lets be tied up, what a player who joins later reads of them,
// and that a tied-up man's place goes on to be sent. Made-up soldiers, the humans' methods faked; the streams and the net
// objects are the game's own. MinGW; build.bat; run prisoners_test.exe ("prisoners: N checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <new>
#include <string>
#include <vector>

#define protected public
#define private public
#include "game/actors_module.h"
#include "game/controller_internal.h"
#include "game/game.h"
#include "game/human.h"
#include "game/human_controller.h"
#include "game/human_internal.h"
#include "game/human_movement.h"
#include "game/prisoners.h"
#include "ls3d/i3d.h"
#include "net/bitstream.h"
#include "net/net_object.h"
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

constexpr uint32_t SERVER = GAME_ROLE_SERVER, CLIENT = GAME_ROLE_CLIENT;

// A zeroed object without its constructor (its class is not linked).
template <class T> T *Raw()
{
    char *memory = static_cast<char *>(::operator new(sizeof(T) + 16));
    memory += (16 - reinterpret_cast<uintptr_t>(memory) % 16) % 16;
    std::memset(static_cast<void *>(memory), 0, sizeof(T));
    return reinterpret_cast<T *>(memory);
}

std::vector<std::string> g_log;
std::string Log()
{
    std::string all;
    for (const std::string &line : g_log)
        all += (all.empty() ? "" : ", ") + line;
    g_log.clear();
    return all;
}
bool g_surrendered;                                     // the server's man (his AI knows)

}  // namespace

// ---- the game's methods
S_NetPlayer *g_netPlayerTable;
int g_netPlayerCount;
bool C_Human::IsUnconscious() const { return m_stats[STAT_HEALTH] > 0 && (m_controller->m_moveFlags & MOVE_UNCONSCIOUS); }
bool C_Human::IsSurrendered() const
{
    if (IsUnconscious())
        return false;
    return m_controller->m_type == HUMAN_CONTROLLER_REMOTE ? static_cast<C_RemoteController *>(m_controller)->m_surrendered
                                                           : m_role == HUMAN_ROLE_ENEMY && g_surrendered;
}
void C_Human::SetUnconscious(C_Human *) { m_controller->m_moveFlags |= MOVE_UNCONSCIOUS; }
bool C_Human::IsAISuspended() const { return false; }
void C_Human::GetSoldierState(S_SoldierState &state) const { state.health = m_stats[STAT_HEALTH]; }
void C_Human::ExecuteBodyCommand(const S_BodyCommand &command)
{
    g_log.push_back((command.kind == BODY_COMMAND_PLAY ? "plays " : "works ") + std::to_string(command.arg0));
}
void C_Human::ApplyRemoteHit(int, int, int, int, const S_vector &, const S_vector &)
{
    g_log.push_back("dies");
    m_stats[STAT_HEALTH] = 0;
}
void C_Human::Setup(S_SoldierState &state, int role, int group, const int *stats, int playerSlot) {}
void C_Human::Freeze(bool) {}
void C_Human::SetTexture(const char *) {}
void C_Human::PlayAnimation(const char *, int, int, int) {}
void C_HumanController::LowerWeapon() {}
void C_HumanController::RaiseWeapon() {}
C_Actor *C_ActorsModule::GetActorById(int) const { return nullptr; }
void ClearActorContainers(C_Actor *) {}
void NetWriteSoldierState(C_NetMessage *msg, S_SoldierState &state, bool) { msg->WriteBits(state.health, 8); }
void NetReadSoldierState(C_NetMessage *msg, S_SoldierState &state, bool) { state.health = static_cast<int>(msg->ReadBits(8)); }
void I3D_frame::UpdateWMatrixProc() {}

namespace {

C_Human *Man(int id, E_HumanRole role, E_HumanController controller, float x, float z, float y = 0.0f)
{
    C_Human *human = Raw<C_Human>();
    human->m_type = ACTOR_HUMAN;
    human->m_netId = id;
    human->m_role = role;
    human->m_stats[STAT_HEALTH] = 100;
    human->m_frame = Raw<I3D_frame>();
    human->m_frame->m_worldMatrix.m[3][0] = x;
    human->m_frame->m_worldMatrix.m[3][1] = y;
    human->m_frame->m_worldMatrix.m[3][2] = z;
    human->m_controller = Raw<C_RemoteController>();    // (the largest needed, whatever its type)
    human->m_controller->m_type = controller;
    human->m_controller->m_interaction = -1;
    g_actorsModule.m_actors.push_back(human);
    return human;
}

C_Human *g_captor, *g_other, *g_enemy;

// A player at the origin, another one near, an enemy a metre away with his hands up; the server.
void Clear(uint32_t role = SERVER)
{
    g_actorsModule.m_actors.clear();
    g_log.clear();
    g_gameRole = role;
    g_surrendered = true;
    g_captor = Man(1, HUMAN_ROLE_PLAYER, HUMAN_CONTROLLER_PLAYER, 0.0f, 0.0f);
    g_other = Man(2, HUMAN_ROLE_PLAYER, HUMAN_CONTROLLER_PLAYER, 1.0f, 0.0f);
    g_enemy = Man(40, HUMAN_ROLE_ENEMY, HUMAN_CONTROLLER_ENEMY, 0.0f, 1.0f);
}

// ---- whom the server lets be tied up
bool With(const std::function<void()> &change)
{
    Clear();
    change();
    return prisoners::Allows(g_captor, g_enemy);
}
void Tie(C_Human *who, C_Actor *whom, int command = HUMAN_COMMAND_TIE_UP)
{
    who->m_controller->m_interaction = command;
    who->m_controller->m_interactionTarget = whom;
}
void At(float x, float y, float z)
{
    float *place = g_enemy->m_frame->m_worldMatrix.m[3];
    place[0] = x, place[1] = y, place[2] = z;
}

void TestAllows()
{
    CHECK(With([] {}));
    CHECK(!With([] { g_surrendered = false; }));
    CHECK(!With([] { g_enemy->m_controller->m_moveFlags = MOVE_UNCONSCIOUS; }));
    CHECK(!With([] { g_enemy->m_stats[STAT_HEALTH] = 0; }));
    CHECK(!With([] { g_enemy->m_type = ACTOR_CAR; }));
    CHECK(!With([] { g_enemy->m_role = HUMAN_ROLE_PLAYER; }));
    CHECK(!With([] { g_captor->m_stats[STAT_HEALTH] = 0; }));
    CHECK(!prisoners::Allows(g_captor, nullptr));
    // One at a time; the same one asked again too.
    CHECK(!With([] { Tie(g_other, g_enemy); }));
    CHECK(!With([] { Tie(g_captor, g_enemy); }));
    // (One who was killed doing it is not in the way.)
    CHECK(With([] {
        Tie(g_other, g_enemy);
        g_other->m_stats[STAT_HEALTH] = 0;
    }));
    // Somebody else is tied up, or he does something else with this one.
    CHECK(With([] { Tie(g_other, g_captor); }));
    CHECK(With([] { Tie(g_other, g_enemy, HUMAN_COMMAND_HEAL); }));
    // Actors without a controller, others and empty places are passed over.
    CHECK(With([] {
        g_other->m_controller = nullptr;
        g_actorsModule.m_actors.insert(g_actorsModule.m_actors.begin(), nullptr);
        // (What a soldier has his order in is something else in a car.)
        C_Human *car = Man(3, HUMAN_ROLE_PLAYER, HUMAN_CONTROLLER_PLAYER, 0, 0);
        Tie(car, g_enemy);
        car->m_type = ACTOR_CAR;
    }));
    // How far, on the ground and up or down.
    CHECK(With([] { At(prisoners::LATE_REACH - 0.01f, 0, 0); }));
    CHECK(!With([] { At(prisoners::LATE_REACH + 0.01f, 0, 0); }));
    CHECK(!With([] { At(0, 0, -prisoners::LATE_REACH - 0.01f); }));
    CHECK(!With([] { At(2.6f, 0, 2.6f); }));
    CHECK(With([] { At(0, prisoners::LATE_HEIGHT - 0.01f, 1); }));
    CHECK(!With([] { At(0, prisoners::LATE_HEIGHT + 0.01f, 1); }));
    CHECK(!With([] { At(0, -prisoners::LATE_HEIGHT - 0.01f, 1); }));
}

// Places within 1 km, to the centimetre.
void SetUp(S_NetQuantization &quantization)
{
    const S_vector4 from = {-1024.0f, -1024.0f, -1024.0f, 0.0f}, span = {2048.0f, 2048.0f, 2048.0f, 1.0f},
                    step = {0.01f, 0.01f, 0.01f, 1.0f};
    quantization.Setup(span, from, step, 0);
}

// ---- a player who joins: the server's man written, the client's read
C_Human *Joined(E_HumanController controller = HUMAN_CONTROLLER_REMOTE)
{
    C_NetMessage message;
    // (The scale of the places: at the head of the player's entry.)
    static S_NetQuantization scale[2];
    SetUp(scale[0]);
    message.m_sender = reinterpret_cast<S_NetPlayer *>(scale);
    // (By name: the made-up ones have no vtable.)
    g_enemy->C_Human::WriteState(&message);
    const uint32_t written = message.BitPosition();
    message.ResetPosition();
    g_gameRole = CLIENT;
    C_Human *copy = Man(40, HUMAN_ROLE_ENEMY, controller, 50.0f, 50.0f);
    copy->C_Human::ReadState(&message);
    CHECK(message.BitPosition() == written);            // (nothing more or less is read than an original server sends)
    return copy;
}

void TestJoin()
{
    // An ordinary one.
    Clear();
    g_surrendered = false;
    C_Human *copy = Joined();
    CHECK(!copy->IsSurrendered() && !copy->IsUnconscious());
    CHECK(Log().empty());
    // His hands up: as before in the pose, and known.
    Clear();
    copy = Joined();
    CHECK(copy->IsSurrendered() && !copy->IsUnconscious());
    CHECK(Log() == "works 52");
    // Tied up.
    Clear();
    g_enemy->m_controller->m_moveFlags = MOVE_UNCONSCIOUS;
    copy = Joined();
    CHECK(!copy->IsSurrendered() && copy->IsUnconscious());
    CHECK(Log() == "plays 98");
    // Tied up and then killed: a body.
    Clear();
    g_enemy->m_controller->m_moveFlags = MOVE_UNCONSCIOUS;
    g_enemy->m_stats[STAT_HEALTH] = 0;
    g_surrendered = false;
    copy = Joined();
    CHECK(!copy->IsSurrendered() && !copy->IsUnconscious() && !(copy->m_controller->m_moveFlags & MOVE_UNCONSCIOUS));
    CHECK(Log() == "dies");
    // Another kind of controller has no such state (the pose alone, nothing written past it).
    Clear();
    copy = Joined(HUMAN_CONTROLLER_AI);
    CHECK(copy->m_controller->m_moveFlags == 0);
    CHECK(!static_cast<C_RemoteController *>(copy->m_controller)->m_surrendered);
    CHECK(Log() == "works 52");
}

// ---- the place of a tied-up man
S_NetQuantization g_value, g_delta, g_rate;

// What a client reads of the object now; false: no place in it.
bool Send(C_NetObject &object, C_NetObject &client)
{
    C_NetMessage message;
    g_netServerSide = true;
    object.Write(&message, 0, false);
    message.ResetPosition();
    g_netServerSide = false;
    client.GetProperty(1)->GetTrack().m_net = S_vector4{-1.0f, -1.0f, -1.0f, 0.0f};
    client.Read(&message, 0, false);
    const S_vector4 &net = client.GetProperty(1)->GetTrack().m_net;
    return std::fabs(net.x - 170.0f) < 0.1f && std::fabs(net.y - 2.0f) < 0.1f && std::fabs(net.z - 187.0f) < 0.1f;
}

void TestPlace()
{
    for (S_NetQuantization *quantization : {&g_value, &g_delta, &g_rate})
        SetUp(*quantization);
    Clear();
    float *place = g_enemy->m_frame->m_worldMatrix.m[3];
    place[0] = 170.0f, place[1] = 2.0f, place[2] = 187.0f;
    C_NetObject object, first, late;
    for (C_NetObject *each : {&object, &first, &late}) {
        each->SetReadQuantizations(&g_value, &g_delta, &g_rate);
        each->SetWriteQuantizations(&g_value, &g_delta, &g_rate);
    }
    object.SetSendMask(NET_SEND_PROPERTIES);
    object.GetProperty(1)->GetTrack().SetRate(S_vector4{3.0f, 0.0f, 0.0f, 0.0f});
    g_netServerSide = true;
    prisoners::KeepPlaceSent(g_enemy, &object, 16);
    CHECK(object.GetProperty(1)->GetTrack().m_rate.x == 0.0f);
    CHECK(Send(object, first));
    // Not again at once: he has not moved.
    CHECK(!Send(object, first));
    // Without the fix it is never sent again; with it the one who has joined since gets it within a second.
    int sent = 0;
    for (int ms = 0; ms < 3200; ms += 16) {
        g_netServerSide = true;
        prisoners::KeepPlaceSent(g_enemy, &object, 16);
        sent += Send(object, late);
    }
    CHECK(sent == 3);
    // Single player has no net object; none: nothing.
    prisoners::KeepPlaceSent(g_enemy, nullptr, 16);
    g_gameRole = GAME_ROLE_LOCAL;
    object.m_second = 0.0f;
    prisoners::KeepPlaceSent(g_enemy, &object, 16);
    CHECK(object.m_second == 0.0f);
}

}  // namespace

int main()
{
    TestAllows();
    TestJoin();
    TestPlace();
    std::printf("prisoners: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
