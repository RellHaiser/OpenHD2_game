// (Port) Carrying dead enemies' bodies in co-op (game/carry_bodies.h).
#include "game/carry_bodies.h"

#include <cmath>

#include "game/actors_module.h"
#include "game/collision.h"
#include "game/controller_internal.h"
#include "game/controller_messages.h"
#include "game/game.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/human_controller.h"
#include "game/human_internal.h"
#include "game/human_movement.h"
#include "game/interface.h"
#include "game/world.h"
#include "ls3d/i3d.h"
#include "net/bitstream.h"

namespace carry_bodies {

namespace {

// C_HumanMovement::GetUnknownA30() while no body is carried, picked up or put down.
constexpr int NOT_CARRYING = MOVE_NO_TIME;
constexpr int CARRYING = 1;

// The next request to put a body down into the water, when the first one gets no answer (ms of the mission).
constexpr int ASK_AGAIN = 1000;

// What the ray down passes: humans' volumes, and what a walking soldier passes too (game/knife_takedown.cpp).
constexpr uint32_t PASSED_TYPES = 0x100 | 0x10000 | 0xC8002;
constexpr uint32_t PASSED_FLAGS = 0x230000;

bool IsCarrying(const C_Human *human)
{
    return human->GetCarried() || (human->GetMovement() && human->GetMovement()->GetUnknownA30() != NOT_CARRYING);
}

// The human who has `body`; null: none.
C_Human *CarrierOf(const C_Actor *body)
{
    if (!body->GetFrame())
        return nullptr;
    for (C_Actor *actor : g_actorsModule.GetActors()) {
        if (!actor || actor->GetType() != ACTOR_HUMAN)
            continue;
        C_Human *human = static_cast<C_Human *>(actor);
        // (Putting it down he no longer has the pointer, but still the model.)
        if (human->GetCarried() == body ||
            (human->GetMovement() && human->GetEquipment()->GetModel(EQUIPMENT_PLACE_CARRIED) == body->GetFrame()))
            return human;
    }
    return nullptr;
}

}  // namespace

bool IsOn()
{
    return !IsLocalGame() && host_options::IsOn(host_options::CARRY_BODIES);
}

bool IsCarried(const C_Actor *body)
{
    return CarrierOf(body) != nullptr;
}

bool CanBeCarried(const C_Human *body)
{
    return body->GetRole() == HUMAN_ROLE_ENEMY && body->IsDead() && body->GetController() && body->GetFrame() &&
           !body->GetVehicle() && !body->IsInWater() && !body->IsFadedOut() && !IsCarried(body);
}

bool Allows(const C_Human *carrier, int bodyId)
{
    const C_HumanController *controller = carrier->GetController();
    if (!IsOn() || !controller || controller->HasOrder() || !(controller->GetMoveFlags() & MOVE_STANDING) ||
        (controller->GetMoveFlags() & MOVE_SWIMMING) || !carrier->IsAlive() || carrier->IsUnconscious() ||
        carrier->GetVehicle() || IsCarrying(carrier) || carrier->GetBodyClimbState() != 0 || carrier->IsBodyWorkState5())
        return false;
    const C_Actor *actor = g_actorsModule.GetActorById(bodyId);
    if (!actor || actor->GetType() != ACTOR_HUMAN || !CanBeCarried(static_cast<const C_Human *>(actor)))
        return false;
    const S_vector way = actor->GetFrame()->GetWorldPos() - XYZ(carrier->GetPosition4());
    return std::sqrt(way.x * way.x + way.z * way.z) <= LATE_REACH && std::fabs(way.y) <= LATE_HEIGHT;
}

void AskToDrop(C_Human *carrier)
{
    // (Asked for on every update in the water.)
    static const C_Actor *asked;
    static int askedAt;
    const C_Actor *body = carrier->GetCarried();
    if (!body || !carrier->IsLocalPlayer() || carrier->GetMovement()->GetUnknownA30() != CARRYING)
        return;
    const int now = static_cast<int>(GetGame()->GetMissionTime());
    if (asked == body && now >= askedAt && now - askedAt < ASK_AGAIN)
        return;
    asked = body;
    askedAt = now;
    S_HumanCommand command;
    command.category = HUMAN_COMMAND_VEHICLE;
    command.type = HUMAN_COMMAND_LEAVE_VEHICLE;
    command.param1 = -1;
    command.param2 = 0;
    carrier->IssueCommand(command);
#ifndef HD2_DEDICATED   // the server has no interface
    GetGame()->GetInterface()->OnActorEvent(INTERFACE_ACTOR_DROPPED, carrier->GetCarried());
#endif
}

void LetGo(C_Human *human)
{
    if (IsLocalGame())
        return;
    if (human->GetMovement() && IsCarrying(human))
        human->GetMovement()->DropBodyNow();
    if (C_Human *carrier = CarrierOf(human))
        carrier->GetMovement()->DropBodyNow();
}

void LayOnGround(C_Human *body)
{
    if (IsClient())
        return;
    S_vector4 pos = body->GetPosition4();
    const S_vector from = body->GetFrame()->GetWorldPos();
    S_vector ground, normal;
    if (g_collisionWorld.RayTest(from, S_vector(0.0f, -600.0f, 0.0f), &ground, &normal, PASSED_TYPES, PASSED_FLAGS))
        pos = {ground.x, ground.y, ground.z, pos.w};
    else
        pos = {from.x, from.y, from.z, pos.w};
    body->GetMovement()->SetPosition(pos);
    GetGame()->GetScene()->MarkTrackedModel(body->GetFrame());
}

void SendCarriers(int connection)
{
    if (!IsServer() || IsLocalGame())
        return;
    for (C_Actor *actor : g_actorsModule.GetActors()) {
        if (!actor || actor->GetType() != ACTOR_HUMAN)
            continue;
        const C_Human *human = static_cast<const C_Human *>(actor);
        if (!human->GetCarried() || !human->IsAlive())
            continue;
        // The command the others were sent (the original's clients know it too).
        auto *msg = static_cast<C_NetMessage *>(CreateActorMessageTo(connection, human->GetNetId()));
        S_MsgCommand message;
        message.command = HUMAN_COMMAND_PICK_UP_BODY;
        message.actor = human->GetCarried()->GetNetId();
        message.arg = 0;
        message.Write(*msg);
        msg->WriteBits(CTRL_MSG_END, CTRL_MSG_TYPE_BITS);
        SendActorMessage(msg);
    }
}

}  // namespace carry_bodies

// ---- the carrier's movement ---------------------------------------------------------------

void C_HumanMovement::FinishPickUp(C_Human *body)
{
    if (m_unknownA30 != 0 && m_unknownA30 != MOVE_NO_TIME)
        return;
    C_HumanWork *work = m_owner->GetWork();
    if (work->m_request.action == BODY_ACTION_CARRY_BODY)
        work->m_request.action = 0;
    if (m_unknownA30 != 0)
        m_owner->GetEquipment()->SetModel(body->GetFrame(), EQUIPMENT_PLACE_CARRIED, -1, body->GetNetId(), -1);
    OnPickUpBody(body);
}

void C_HumanMovement::DropBodyNow()
{
    C_HumanEquipment *equipment = m_owner->GetEquipment();
    C_HumanWork *work = m_owner->GetWork();
    if (work->m_request.action == BODY_ACTION_CARRY_BODY)
        work->m_request.action = 0;
    if (m_unknownA30 == 0) {
        // Bent over it: not taken yet.
        equipment->ForgetBody();
        m_unknownA30 = MOVE_NO_TIME;
    } else if (m_unknownA30 != MOVE_NO_TIME) {
        I3D_frame *body = equipment->GetModel(EQUIPMENT_PLACE_CARRIED);
        OnDropBody(body && body->GetData() ? static_cast<C_Human *>(body->GetData()->actor) : nullptr);
    }
    m_owner->ClearCarried();
}
