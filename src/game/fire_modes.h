// (Port) Fire modes: the ways a weapon can fire that its player goes through with a key ([Game] FireModes). A weapon's are
// in items.toml ("fire_modes", S_ItemRules::fireModes), and it starts in the first of them.
//
// A mode only ever holds a weapon back: it fires no sooner than its attack_delay lets it, and not on while the key is
// held if the weapon does not. So a server takes every shot, an original one too, and nothing about it is sent. It is the
// player's alone: the computer's soldiers and the mounted guns fire as the item says.
#pragma once

#include <algorithm>

#include "game/fine_weapons.h"
#include "game/improved_options.h"
#include "game/item_defs.h"
#include "game/items.h"

inline int CountFireModes(const S_ItemRules &rules)
{
    int count = 0;
    while (count < MAX_FIRE_MODES && rules.fireModes[count] != FIRE_MODE_NONE)
        ++count;
    return count;
}

// The mode it is in; FIRE_MODE_NONE for a weapon without a choice, or with the option off.
inline int GetFireMode(const C_WeaponItem *weapon)
{
    const S_ItemRules &rules = weapon->GetDef()->GetRules();
    const int count = CountFireModes(rules);
    if (count == 0 || !improved::FireModes())
        return FIRE_MODE_NONE;
    const int place = weapon->GetFireModePlace();
    return rules.fireModes[place < count ? place : 0];
}

// The player's held fire key goes on firing.
inline bool FiresWhileHeld(const C_WeaponItem *weapon)
{
    return weapon->GetDef()->GetRules().automatic && GetFireMode(weapon) != FIRE_MODE_SINGLE;
}

// Between two shots of the player's: as fine_weapons.h's, but by the mode. (Only of one that HasShotDelay.)
inline int GetPlayerShotDelay(const C_WeaponItem *weapon)
{
    const S_ItemRules &rules = weapon->GetDef()->GetRules();
    const int mode = GetFireMode(weapon);
    const float delay = mode == FIRE_MODE_SLOW ? rules.slowDelay : mode == FIRE_MODE_SINGLE ? rules.singleDelay : 0.0f;
    return std::max(GetShotDelay(weapon->GetDef()), static_cast<int>(delay));
}

inline bool PlayerFiresBetweenTicks(const C_WeaponItem *weapon)
{
    return HasShotDelay(weapon->GetDef()) && IsFineDelay(GetPlayerShotDelay(weapon));
}
