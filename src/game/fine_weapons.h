// (Port) The weapons that fire between the ticks (game/shot_timing.h): which ones, and their shots.
#pragma once

#include "game/compat_112.h"
#include "game/game.h"
#include "game/item_defs.h"
#include "game/items.h"
#include "game/pending.h"                               // g_gameRole
#include "game/shot_timing.h"

// A firearm or a launcher, whose delay is between two shots. (A knife's, a grenade's and a mine's stay as they are.)
inline bool HasShotDelay(C_ItemDef *def)
{
    if (!def)
        return false;
    const E_ItemComponentKind kind = def->GetComponentKind();
    return kind == ICK_FIREARM || (kind == ICK_PROJECTILE_WEAPON && def->GetBehaviour() != ITEM_BEHAVIOUR_THROWN);
}

// Its delay as the table has it.
inline int GetTableShotDelay(const C_ItemDef *def)
{
    return static_cast<int>(static_cast<const C_WeaponComp *>(def->GetComponent())->GetAttackDelay());
}

// The delay it fires with. An original server takes no shot of a fine weapon that comes sooner than after the whole ticks:
// the 1.12-compatible build counts it as the original does in network games.
inline int GetShotDelay(const C_ItemDef *def)
{
    const int delay = GetTableShotDelay(def);
#if HD2_COMPAT_112
    if ((g_gameRole & GAME_ROLE_LOCAL) != GAME_ROLE_LOCAL)
        return WholeTicksDelay(delay);
#endif
    return delay;
}

inline bool FiresBetweenTicks(C_ItemDef *def)
{
    return HasShotDelay(def) && IsFineDelay(GetShotDelay(def));
}

// Such a weapon's trigger is held: true when a shot goes now.
inline bool PullTrigger(C_WeaponItem *weapon)
{
    return weapon->GetTrigger().Pull(GetShotTime(), weapon->GetAttackTime());
}

// After the shot, the next one `delay` later.
inline void SetNextShot(C_WeaponItem *weapon, int delay)
{
    weapon->SetAttackTime(weapon->GetTrigger().Next(weapon->GetAttackTime(), delay));
}
inline void SetNextShot(C_WeaponItem *weapon)
{
    SetNextShot(weapon, GetShotDelay(weapon->GetDef()));
}
