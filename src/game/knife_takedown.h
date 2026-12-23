// (Port) The knife's takedown in single player and co-op ([Game] KnifeTakedown): which soldier the one with the knife can
// stab in the back now. One answer for the fire key, the second fire key and the word under the crosshair.
//
// The original asks one ray along the aim, 1 m long, for a standing human whose facing is within 37 degrees of the aim,
// its pitch included: looking down at a near back misses, an ally is stabbed as an enemy is, and no wall is asked for.
// Here the places of the two decide, on the ground: the attacker behind the victim, near it, turned to it, with nothing
// solid between them. The victim may crouch too.
//
// In co-op the host's option counts for everybody: the clients are told it with the session's rules, ask the server for a
// takedown, and the server judges it by where it has the two.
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
// What the server allows a client beyond that (m; the cosines): both have moved since the client saw them.
constexpr float LATE_REACH = 0.8f;
constexpr float LATE_HEIGHT = 0.4f;
constexpr float LATE_COS = 0.5f;
// What is lower than this it leaves to the client (m over the feet): with the places a little off, the edge of a step or
// of a low wall beside the two comes between them.
constexpr float LATE_CLEAR_HEIGHT = 1.0f;

// Takedowns go by this module now: single player's option, in co-op the host's; never in the other network games.
bool IsOn();
// The host's option in the session's rules (S_MpGameRules' +0x38, which nothing reads): what to send for the rule's
// `value`; read back: noted for IsOn, and the rule's own value.
int WriteHostRule(int value, bool cooperative);
int ReadHostRule(int value);

// How well a victim's place suits: more along the aim first, then nearer.
struct S_Fit {
    float aim = 0.0f;       // the cosine between the aim and the way to the victim
    float distance = 0.0f;
};

// Whether someone at `from` aiming along `aim` reaches the back of someone at `victim` who faces `facing` (the places the
// feet's; only the directions' parts on the ground count). `late`: with the server's allowance.
bool ReachesBack(const S_vector &from, const S_vector &aim, const S_vector &victim, const S_vector &facing, S_Fit *fit,
                 bool late = false);
bool IsBetter(const S_Fit &fit, const S_Fit &than);

// Something a soldier cannot walk through between the two places: a wall, a low one too, a closed door, a vehicle; not
// other humans. `late`: as the server asks, only at the chest's height.
bool IsBlocked(const S_vector &from, const S_vector &victim, bool late = false);

// A knife, not the empty hands (an item of the same kind).
bool IsKnife(const C_Item *item);
// The attacker is free for it: on its feet or crouching, alone and out of the water, no ladder, seat or work going on.
bool CanAttack(const C_Human *attacker);
// An enemy standing or crouching who has not given up; never a player's soldier.
bool CanBeVictim(const C_Human *attacker, const C_Human *victim);
// The takedown of `victim` is done crouching: it crouches itself (the game has an animation for it, "(podrezKL02", which
// the original never plays: there a stab in the back is always done standing).
bool IsLow(const C_Human *victim);

// The best victim of `attacker`, who aims along `aim`; null: none.
C_Human *FindVictim(const C_Human *attacker, const S_vector &aim);

// The server of a network game: whether `attacker` may take down the actor `victimId` a client asks for, and if so
// whether crouching (1, else 0: the command's argument for every machine).
bool Allows(const C_Human *attacker, int victimId, int &low);

}  // namespace knife_takedown
