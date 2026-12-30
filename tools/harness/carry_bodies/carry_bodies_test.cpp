// Carrying dead enemies' bodies in co-op (game/carry_bodies.cpp): made-up soldiers, the humans' and the engine's methods
// faked. MinGW; build.bat; run carry_bodies_test.exe ("carry_bodies: N checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <new>
#include <string>
#include <vector>

#define protected public
#define private public
#include "game/actors_module.h"
#include "game/carry_bodies.h"
#include "game/collision.h"
#include "game/controller_messages.h"
#include "game/game.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/human_controller.h"
#include "game/human_internal.h"
#include "game/human_movement.h"
#include "game/improved_options.h"
#include "game/interface.h"
#include "game/profile.h"
#include "game/world.h"
#include "ls3d/i3d.h"
#include "net/bitstream.h"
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
constexpr int FREE = MOVE_NO_TIME;

// A zeroed object without its constructor (its class is not linked).
template <class T> T *Raw()
{
    char *memory = static_cast<char *>(::operator new(sizeof(T) + 16));
    memory += (16 - reinterpret_cast<uintptr_t>(memory) % 16) % 16;
    std::memset(static_cast<void *>(memory), 0, sizeof(T));
    return reinterpret_cast<T *>(memory);
}

struct S_State {
    int climbing = 0;
    bool unconscious = false, water = false, workState5 = false, local = false;
};
std::map<const C_Human *, S_State> g_states;
std::map<const S_HumanBody *, const C_Human *> g_bodies;
std::vector<std::string> g_log;
bool g_option, g_cooperative, g_ground;
float g_groundHeight;
C_game *g_testGame;
C_NetMessage *g_msg;

std::string Log()
{
    std::string all;
    for (const std::string &line : g_log)
        all += (all.empty() ? "" : ", ") + line;
    g_log.clear();
    return all;
}
const S_State &Of(const S_HumanBody *body) { return g_states[g_bodies[body]]; }
std::string Id(const C_Actor *actor) { return actor ? std::to_string(actor->m_netId) : "none"; }

}  // namespace

// ---- the game's methods
S_CollisionVolume *C_CollisionWorld::RayTest(const S_vector &from, const S_vector &dir, S_vector *hit, S_vector *, uint32_t types,
                                             uint32_t) const
{
    static S_CollisionVolume volume;
    // (The body's own volumes and other humans' are passed.)
    if (!g_ground || !(dir.y < 0.0f) || (types & 0x10100) != 0x10100)
        return nullptr;
    *hit = S_vector(from.x, g_groundHeight, from.z);
    return &volume;
}
bool C_Human::IsUnconscious() const { return g_states[this].unconscious; }
bool C_Human::IsInWater() const { return g_states[this].water; }
bool C_Human::IsLocalPlayer() const { return g_states[this].local; }
int S_HumanBody::GetClimbState() const { return Of(this).climbing; }
bool S_HumanBody::IsWorkState5() const { return Of(this).workState5; }
void C_Human::IssueCommand(const S_HumanCommand &command)
{
    g_log.push_back(Id(this) + " asks " + (command.type == HUMAN_COMMAND_LEAVE_VEHICLE ? "to drop" : "otherwise"));
}
I3D_frame *C_HumanEquipment::GetModel(int place) const
{
    return place == EQUIPMENT_PLACE_CARRIED ? m_specialModel : nullptr;
}
void C_HumanEquipment::SetModel(I3D_frame *model, int place, int, int, int)
{
    if (place == EQUIPMENT_PLACE_CARRIED)
        m_specialModel = model;
}
void C_HumanMovement::OnPickUpBody(C_Human *body)
{
    g_log.push_back("on the shoulder " + Id(body));
    m_unknownA30 = 1;
}
void C_HumanMovement::OnDropBody(C_Human *body)
{
    g_log.push_back("off the shoulder " + Id(body));
    m_unknownA30 = FREE;
    m_owner->GetEquipment()->m_specialModel = nullptr;
}
void C_HumanMovement::SetPosition(const S_vector4 &pos)
{
    m_owner->m_position = pos;
}
bool C_GameProfile::IsCooperativeGame() const { return g_cooperative; }
C_game *GetGame() { return g_testGame; }
void C_Interface::OnActorEvent(int event, C_Actor *actor)
{
    g_log.push_back((event == INTERFACE_ACTOR_DROPPED ? "menu closed for " : "event ") + Id(actor));
}
C_Actor *C_ActorsModule::GetActorById(int id) const
{
    for (C_Actor *actor : m_actors) {
        if (actor && actor->m_netId == id)
            return actor;
    }
    return nullptr;
}
C_BitStream *CreateActorMessageTo(int connection, int id)
{
    g_log.push_back("to " + std::to_string(connection) + " about " + std::to_string(id));
    return g_msg;
}
void SendActorMessage(C_BitStream *) { g_log.push_back("sent"); }
void S_MsgCommand::Write(C_NetMessage &)
{
    g_log.push_back(command == HUMAN_COMMAND_PICK_UP_BODY ? "picks up " + std::to_string(actor) : "other");
}
void S_MsgCommand::Read(C_NetMessage &) {}
void C_BitStream::WriteBits(uint32_t value, int bits)
{
    g_log.push_back(value == static_cast<uint32_t>(CTRL_MSG_END) && bits == CTRL_MSG_TYPE_BITS ? "end" : "bits");
}
void I3D_frame::UpdateWMatrixProc() {}
namespace improved {
bool KnifeTakedown() { return false; }
bool CoopKnifeTakedown() { return false; }
bool CarryBodies() { return g_option; }
bool CoopDisguise() { return false; }
bool Compass() { return false; }
bool SimulationFixes() { return false; }
bool ClimbVehicles() { return false; }
bool CheckTables() { return false; }
bool ModDownloads() { return false; }
}

namespace {

// ---- the scene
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
void __stdcall MarkTrackedModel(I3D_scene *, I3D_frame *) { g_log.push_back("marked"); }
void *g_sceneTable[200];
I3D_scene *Scene()
{
    static void *scene[1024];
    g_sceneTable[VirtualSlot(&I3D_scene::MarkTrackedModel)] = reinterpret_cast<void *>(&MarkTrackedModel);
    scene[0] = g_sceneTable;
    return reinterpret_cast<I3D_scene *>(scene);
}

C_Human *Soldier(int id, float x, float z, float y = 0.0f)
{
    C_Human *human = Raw<C_Human>();
    human->m_type = ACTOR_HUMAN;
    human->m_netId = id;
    human->m_frame = Raw<I3D_frame>();
    S_FrameData *data = Raw<S_FrameData>();
    data->actor = human;
    human->m_frame->m_data = data;
    human->m_frame->m_worldMatrix.m[3][0] = x;
    human->m_frame->m_worldMatrix.m[3][1] = y;
    human->m_frame->m_worldMatrix.m[3][2] = z;
    human->m_position = {x, y, z, 0.0f};
    human->m_stats[STAT_HEALTH] = 100;
    human->m_role = HUMAN_ROLE_PLAYER;
    human->m_controller = Raw<C_HumanController>();
    human->m_controller->m_interaction = -1;
    human->m_controller->m_moveFlags = MOVE_STANDING;
    human->m_controller->m_human = human;
    human->m_body.movement = Raw<C_HumanMovement>();
    human->m_body.movement->m_unknownA30 = FREE;
    human->m_body.movement->m_owner = human;
    human->m_body.work = Raw<C_HumanWork>();
    human->m_body.equipment = Raw<C_HumanEquipment>();
    g_states[human] = S_State();
    g_bodies[&human->m_body] = human;
    g_actorsModule.m_actors.push_back(human);
    return human;
}
C_Human *Body(int id, float x, float z, float y = 0.0f)
{
    C_Human *human = Soldier(id, x, z, y);
    human->m_role = HUMAN_ROLE_ENEMY;
    human->m_stats[STAT_HEALTH] = 0;
    return human;
}

C_Human *g_player, *g_other, *g_body;

// A client's player standing at the origin, another one near, a dead enemy a metre away; the server.
void Clear(uint32_t role = SERVER)
{
    g_actorsModule.m_actors.clear();
    g_states.clear();
    g_bodies.clear();
    g_log.clear();
    g_option = g_cooperative = g_ground = true;
    g_gameRole = role;
    g_testGame = Raw<C_game>();
    g_testGame->m_scene = Scene();
    g_testGame->m_interface = Raw<C_Interface>();
    host_options::ReadRule(1);
    g_player = Soldier(1, 0.0f, 0.0f);
    g_other = Soldier(2, 1.0f, 0.0f);
    g_body = Body(40, 0.0f, 1.0f);
}

// `human` has the body on his shoulder.
void Carry(C_Human *human, int state = 1)
{
    human->m_carried = state == 2 ? nullptr : g_body;
    human->m_body.movement->m_unknownA30 = state;
    human->m_body.equipment->m_specialModel = g_body->m_frame;
}

// ---- the host's option
void TestOption()
{
    Clear();
    CHECK(carry_bodies::IsOn());
    g_option = false;
    CHECK(!carry_bodies::IsOn());
    g_option = true;
    g_cooperative = false;
    CHECK(!carry_bodies::IsOn());
    // Single player keeps its own rules.
    g_cooperative = true;
    g_gameRole = GAME_ROLE_LOCAL;
    CHECK(!carry_bodies::IsOn());
    // A client goes by the host's.
    Clear(CLIENT);
    CHECK(!carry_bodies::IsOn());
    const int sent = host_options::WriteRule(1, true);
    g_option = false;
    CHECK(host_options::ReadRule(sent) == 1);
    CHECK(carry_bodies::IsOn());
    CHECK(!host_options::IsOn(host_options::KNIFE_TAKEDOWN));
    CHECK(host_options::ReadRule(0x4B01) == 1);
    CHECK(!carry_bodies::IsOn());
    CHECK(host_options::ReadRule(1) == 1);
    CHECK(!carry_bodies::IsOn());
}

// ---- what the server grants
bool With(const std::function<void()> &change)
{
    Clear();
    change();
    return carry_bodies::Allows(g_player, 40);
}

void TestAllows()
{
    CHECK(With([] {}));
    CHECK(!With([] { g_option = false; }));
    CHECK(!With([] { g_cooperative = false; }));
    // The one who asks.
    CHECK(!With([] { g_player->m_controller->m_interaction = HUMAN_COMMAND_HEAL; }));
    CHECK(!With([] { g_player->m_controller->m_moveFlags = MOVE_LYING; }));
    CHECK(!With([] { g_player->m_controller->m_moveFlags = MOVE_STANDING | MOVE_SWIMMING; }));
    CHECK(!With([] { g_player->m_controller = nullptr; }));
    CHECK(!With([] { g_player->m_stats[STAT_HEALTH] = 0; }));
    CHECK(!With([] { g_states[g_player].unconscious = true; }));
    CHECK(!With([] { g_player->m_vehicle = g_other; }));
    CHECK(!With([] { g_states[g_player].climbing = 1; }));
    CHECK(!With([] { g_states[g_player].workState5 = true; }));
    CHECK(!With([] { g_player->m_controller->m_moveFlags = MOVE_CROUCHING; }));
    // He has another one, or is still busy with it.
    CHECK(!With([] { g_player->m_carried = Body(41, 0.0f, 0.5f); }));
    CHECK(!With([] { g_player->m_body.movement->m_unknownA30 = 0; }));
    CHECK(!With([] { g_player->m_body.movement->m_unknownA30 = 2; }));
    // The body.
    CHECK(!With([] { g_body->m_stats[STAT_HEALTH] = 1; }));
    CHECK(!With([] { g_body->m_role = HUMAN_ROLE_PLAYER; }));
    CHECK(!With([] { g_body->m_role = HUMAN_ROLE_NEUTRAL; }));
    CHECK(!With([] { g_body->m_vehicle = g_other; }));
    CHECK(!With([] { g_body->m_controller = nullptr; }));
    CHECK(!With([] { g_states[g_body].water = true; }));
    CHECK(!With([] { g_body->m_fadedOut = true; }));
    CHECK(!With([] { g_body->m_type = ACTOR_CAR; }));
    CHECK(!With([] { g_body->m_netId = 77; }));
    // Somebody else has it: picking it up, carrying it, putting it down.
    for (const int state : {0, 1, 2})
        CHECK(!With([state] { Carry(g_other, state); }));
    // (Asked for, the picking up not begun.)
    CHECK(!With([] { g_other->m_carried = g_body; }));
    CHECK(With([] { Carry(g_other); g_other->GetMovement()->DropBodyNow(); }));
    // How far: where the body is drawn, not where he died.
    const auto at = [](float x, float y, float z) {
        return With([=] {
            float *place = g_body->m_frame->m_worldMatrix.m[3];
            place[0] = x, place[1] = y, place[2] = z;
            g_body->m_position = {90.0f, 0.0f, 90.0f, 0.0f};
        });
    };
    CHECK(at(0.0f, 0.0f, 3.4f));
    CHECK(!at(0.0f, 0.0f, 3.6f));
    CHECK(at(2.4f, 0.0f, 2.4f));
    CHECK(!at(2.6f, 0.0f, 2.6f));
    CHECK(at(0.0f, 1.7f, 1.0f));
    CHECK(!at(0.0f, 1.9f, 1.0f));
    CHECK(!at(0.0f, -1.9f, 1.0f));
    CHECK(!at(NAN, 0.0f, 1.0f));
}

// ---- the picking up finished, the body let go of
void TestStates()
{
    for (const int state : {FREE, 0, 1, 2}) {
        Clear();
        C_HumanMovement *movement = g_player->GetMovement();
        C_HumanEquipment *equipment = g_player->GetEquipment();
        g_player->m_carried = g_body;
        movement->m_unknownA30 = state;
        if (state != FREE)
            equipment->m_specialModel = g_body->m_frame;
        equipment->m_specialTime = 40;
        g_player->m_body.work->m_request.action = 10;
        movement->FinishPickUp(g_body);
        CHECK(Log() == (state == FREE || state == 0 ? "on the shoulder 40" : ""));
        CHECK(equipment->m_specialModel == g_body->m_frame);
        CHECK(movement->m_unknownA30 == (state == 2 ? 2 : 1));
        // (Not asked for again, which would put it down.)
        CHECK(g_player->m_body.work->m_request.action == (state == FREE || state == 0 ? 0 : 10));

        Clear();
        movement = g_player->GetMovement();
        equipment = g_player->GetEquipment();
        g_player->m_carried = g_body;
        movement->m_unknownA30 = state;
        if (state != FREE)
            equipment->m_specialModel = g_body->m_frame;
        equipment->m_specialTime = 40;
        g_player->m_body.work->m_request.action = 10;
        movement->DropBodyNow();
        CHECK(Log() == (state == 1 || state == 2 ? "off the shoulder 40" : ""));
        CHECK(movement->m_unknownA30 == FREE);
        CHECK(!equipment->m_specialModel);
        CHECK(!g_player->m_carried);
        CHECK(g_player->m_body.work->m_request.action == 0);
        CHECK(!carry_bodies::IsCarried(g_body));
        if (state == 0)
            CHECK(equipment->m_specialTime == C_HumanEquipment::NO_TIME);
    }
    // Another action asked for stays.
    Clear();
    g_player->m_body.work->m_request.action = 6;
    g_player->GetMovement()->DropBodyNow();
    CHECK(g_player->m_body.work->m_request.action == 6);
    // The body's actor is gone.
    Clear();
    Carry(g_player);
    g_body->m_frame->m_data = nullptr;
    g_player->GetMovement()->DropBodyNow();
    CHECK(Log() == "off the shoulder none");
}

void TestLetGo()
{
    for (const uint32_t role : {SERVER, CLIENT, LISTENING}) {
        // The carrier goes.
        Clear(role);
        Carry(g_player);
        carry_bodies::LetGo(g_player);
        CHECK(Log() == "off the shoulder 40");
        CHECK(!g_player->m_carried);
        // The body does.
        Clear(role);
        Carry(g_other);
        carry_bodies::LetGo(g_body);
        CHECK(Log() == "off the shoulder 40");
        CHECK(!g_other->m_carried);
        // Neither.
        Clear(role);
        Carry(g_other);
        carry_bodies::LetGo(g_player);
        CHECK(Log().empty());
        CHECK(g_other->m_carried == g_body);
        // A human whose body is not made yet, one without a frame.
        Clear(role);
        g_other->m_body.movement = nullptr;
        g_other->m_body.equipment = nullptr;
        g_other->m_frame = nullptr;
        g_other->m_carried = g_body;
        CHECK(!carry_bodies::IsCarried(g_other));
        carry_bodies::LetGo(g_other);
        g_other->m_carried = nullptr;
        carry_bodies::LetGo(g_body);
        CHECK(Log().empty());
    }
    Clear(GAME_ROLE_LOCAL);
    Carry(g_player);
    carry_bodies::LetGo(g_player);
    CHECK(Log().empty());
    CHECK(g_player->m_carried == g_body);
}

// ---- into the water
void TestWater()
{
    for (const uint32_t role : {CLIENT, LISTENING}) {
        Clear(role);
        g_testGame->m_missionTime = 5000;
        Carry(g_player);
        // Not his machine.
        carry_bodies::AskToDrop(g_player);
        CHECK(Log().empty());
        g_states[g_player].local = true;
        // Not on the shoulder yet, or already on its way down.
        for (const int state : {0, 2, FREE}) {
            g_player->m_body.movement->m_unknownA30 = state;
            carry_bodies::AskToDrop(g_player);
            CHECK(Log().empty());
        }
        Carry(g_player);
        carry_bodies::AskToDrop(g_player);
        CHECK(Log() == "1 asks to drop, menu closed for 40");
        // Once, until it has been a while.
        for (const int time : {5000, 5016, 5999}) {
            g_testGame->m_missionTime = time;
            carry_bodies::AskToDrop(g_player);
            CHECK(Log().empty());
        }
        g_testGame->m_missionTime = 6000;
        carry_bodies::AskToDrop(g_player);
        CHECK(Log() == "1 asks to drop, menu closed for 40");
        // Another body, and the next mission, whose time starts again.
        g_testGame->m_missionTime = 6010;
        C_Human *second = Body(41, 0.0f, 0.0f);
        g_player->m_carried = second;
        carry_bodies::AskToDrop(g_player);
        CHECK(Log() == "1 asks to drop, menu closed for 41");
        g_testGame->m_missionTime = 100;
        carry_bodies::AskToDrop(g_player);
        CHECK(Log() == "1 asks to drop, menu closed for 41");
        g_player->m_carried = nullptr;
        carry_bodies::AskToDrop(g_player);
        CHECK(Log().empty());
    }
}

// ---- where it lies on a server without a picture
void TestGround()
{
    const auto drop = [](uint32_t role) {
        Clear(role);
        float *place = g_body->m_frame->m_worldMatrix.m[3];
        place[0] = 5.0f, place[1] = 3.5f, place[2] = 6.0f;
        g_body->m_position = {90.0f, 0.0f, 90.0f, 1.0f};
        g_groundHeight = 3.0f;
    };
    const auto lies = [](float x, float y, float z) {
        const S_vector4 &pos = g_body->m_position;
        return pos.x == x && pos.y == y && pos.z == z && pos.w == 1.0f;
    };
    drop(SERVER);
    carry_bodies::LayOnGround(g_body);
    CHECK(lies(5.0f, 3.0f, 6.0f));
    CHECK(Log() == "marked");
    // Nothing under it: where it was put.
    drop(SERVER);
    g_ground = false;
    carry_bodies::LayOnGround(g_body);
    CHECK(lies(5.0f, 3.5f, 6.0f));
    // It falls by itself where there is a picture.
    for (const uint32_t role : {CLIENT, LISTENING, static_cast<uint32_t>(GAME_ROLE_LOCAL)}) {
        drop(role);
        carry_bodies::LayOnGround(g_body);
        CHECK(lies(90.0f, 0.0f, 90.0f));
        CHECK(Log().empty());
    }
}

// ---- a player who joins
void TestJoin()
{
    Clear();
    g_msg = Raw<C_NetMessage>();
    carry_bodies::SendCarriers(9);
    CHECK(Log().empty());
    Carry(g_other);
    carry_bodies::SendCarriers(9);
    CHECK(Log() == "to 9 about 2, picks up 40, end, sent");
    // Two of them; a dead one's was dropped.
    C_Human *second = Body(41, 0.0f, 0.0f);
    g_player->m_carried = second;
    carry_bodies::SendCarriers(3);
    CHECK(Log() == "to 3 about 1, picks up 41, end, sent, to 3 about 2, picks up 40, end, sent");
    g_player->m_stats[STAT_HEALTH] = 0;
    carry_bodies::SendCarriers(3);
    CHECK(Log() == "to 3 about 2, picks up 40, end, sent");
    // Putting it down: not carried any more (its new place is not known to the one who joins in that second).
    Carry(g_other, 2);
    carry_bodies::SendCarriers(3);
    CHECK(Log().empty());
    for (const uint32_t role : {CLIENT, static_cast<uint32_t>(GAME_ROLE_LOCAL)}) {
        Carry(g_other);
        g_gameRole = role;
        carry_bodies::SendCarriers(3);
        CHECK(Log().empty());
    }
}

}  // namespace

int main()
{
    TestOption();
    TestAllows();
    TestStates();
    TestLetGo();
    TestWater();
    TestGround();
    TestJoin();
    std::printf("carry_bodies: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
