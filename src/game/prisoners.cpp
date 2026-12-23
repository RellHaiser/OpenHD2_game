// (Port) Surrendered and tied-up enemies in co-op (game/prisoners.h).
#include "game/prisoners.h"

#include <cmath>

#include "game/actors_module.h"
#include "game/controller_internal.h"
#include "game/game.h"
#include "game/human.h"
#include "game/human_controller.h"
#include "game/human_internal.h"
#include "ls3d/i3d.h"
#include "net/net_object.h"

namespace prisoners {

bool Allows(const C_Human *captor, const C_Actor *target)
{
    if (!target || target->GetType() != ACTOR_HUMAN || !captor->IsAlive())
        return false;
    const C_Human *human = static_cast<const C_Human *>(target);
    // (IsSurrendered: an enemy, and not one already tied up.)
    if (!human->IsAlive() || !human->IsSurrendered())
        return false;
    // (The captor too: his request sent again would start the 5 s over.)
    for (const C_Actor *actor : g_actorsModule.GetActors()) {
        if (!actor || actor->GetType() != ACTOR_HUMAN)
            continue;
        const C_Human *other = static_cast<const C_Human *>(actor);
        if (other->IsAlive() && other->GetController() && other->GetController()->IsTyingUp(target))
            return false;
    }
    const S_vector way = target->GetFrame()->GetWorldPos() - captor->GetFrame()->GetWorldPos();
    return std::sqrt(way.x * way.x + way.z * way.z) <= LATE_REACH && std::fabs(way.y) <= LATE_HEIGHT;
}

void KeepPlaceSent(const C_Human *human, C_NetObject *object, int frameTime)
{
    if (IsLocalGame() || !object)
        return;
    C_NetTrack &track = object->GetProperty(1)->GetTrack();
    track.SetValue(reinterpret_cast<const S_vector4 &>(human->GetFrame()->GetMatrix().m[3]));
    track.SetRate(S_vector4{0.0f, 0.0f, 0.0f, 0.0f});
    object->Tick(static_cast<float>(frameTime) * 0.001f);
}

}  // namespace prisoners
