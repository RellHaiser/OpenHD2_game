// (Port) The knife's takedown in single player ([Game] KnifeTakedown): which soldier the one with the knife can stab in
// the back now. One answer for the fire key, the second fire key and the word under the crosshair.
//
// The original asks one ray along the aim, 1 m long, for a standing human whose facing is within 37 degrees of the aim,
// its pitch included: looking down at a near back misses, an ally is stabbed as an enemy is, and no wall is asked for.
// Here the places of the two decide, on the ground: the attacker behind the victim, near it, turned to it, with nothing
// solid between them. The victim may crouch too.
#pragma once

struct S_vector;
class C_Human;
class C_Item;

namespace knife_takedown {

// Between the two, on the ground (m): the original's 1 m ray from the attacker to the victim's body, whose middle lies a
// bit further. Up or down (m): a few steps of a staircase, not the floor above.
constexpr float REACH = 1.4f;
constexpr float HEIGHT = 0.6f;
// Behind: the victim faces away within 37 degrees (the original's angle). Turned to it: the same from the aim.
constexpr float REAR_COS = 0.8f;
constexpr float AIM_COS = 0.8f;

// How well a victim's place suits: more along the aim first, then nearer.
struct S_Fit {
    float aim = 0.0f;       // the cosine between the aim and the way to the victim
    float distance = 0.0f;
};

// Whether someone at `from` aiming along `aim` reaches the back of someone at `victim` who faces `facing` (the places the
// feet's; only the directions' parts on the ground count).
bool ReachesBack(const S_vector &from, const S_vector &aim, const S_vector &victim, const S_vector &facing, S_Fit *fit);
bool IsBetter(const S_Fit &fit, const S_Fit &than);

// Something a soldier cannot walk through between the two places: a wall, a low one too, a closed door, a vehicle; not
// other humans.
bool IsBlocked(const S_vector &from, const S_vector &victim);

// A knife, not the empty hands (an item of the same kind).
bool IsKnife(const C_Item *item);
// The attacker is free for it: on its feet or crouching, alone and out of the water, no ladder, seat or work going on.
bool CanAttack(const C_Human *attacker);
// An enemy standing or crouching who has not given up.
bool CanBeVictim(const C_Human *attacker, const C_Human *victim);
// The takedown of `victim` is done crouching: it crouches itself (the game has an animation for it, "(podrezKL02", which
// the original never plays: there a stab in the back is always done standing).
bool IsLow(const C_Human *victim);

// The best victim of `attacker`, who aims along `aim`; null: none.
C_Human *FindVictim(const C_Human *attacker, const S_vector &aim);

}  // namespace knife_takedown
