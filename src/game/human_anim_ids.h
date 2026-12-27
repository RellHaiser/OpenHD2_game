// (Port) The numbers of the animations and their ranges (human_anim_ids.inc has the list): HUMAN_ANIM_* of the body
// (S_HumanAnimRef::anim), CARRY_ANIM_* of the arms (C_CarryAnimTable), ACTIVITY_* (C_ActivityAnimTable) and DOG_ANIM_*.
#pragma once

enum : int {
#define ANIM_ID(LIST, NAME, NUMBER) LIST##_##NAME = NUMBER,
#include "game/human_anim_ids.inc"
#undef ANIM_ID

    HUMAN_ANIM_FIRST_CLIMB = HUMAN_ANIM_LADDER_TOP_ENTER,
    HUMAN_ANIM_LAST_CLIMB = HUMAN_ANIM_LADDER_TOP_LEAVE,
    HUMAN_ANIM_FIRST_IN_PLACE = 0x29,                   // standing, crouching or lying still
    HUMAN_ANIM_LAST_IN_PLACE = HUMAN_ANIM_LIE_READY,
    HUMAN_ANIM_FIRST_IN_WATER = HUMAN_ANIM_MANIPULATE_UNDER_WATER,
    HUMAN_ANIM_LAST_IN_WATER = HUMAN_ANIM_DIVE_STILL,
    HUMAN_ANIM_FIRST_DEATH = HUMAN_ANIM_DEATH_TIED_UP,
    HUMAN_ANIM_LAST_DEATH = HUMAN_ANIM_DEATH_DROWNED,
    HUMAN_ANIM_FIRST_6X = HUMAN_ANIM_MOVE_FORWARD,      // the ids from here on have 3 x 6 variants
    HUMAN_ANIM_NONE = 0xCE,

    CARRY_ANIM_NONE = 0x5B,
    CARRY_ANIM_AWAY = 0x5C,                             // nothing in the hands: the track fades out

    ACTIVITY_FIRST_HIT = ACTIVITY_HIT_HEAD_FRONT,
    ACTIVITY_LAST_HIT = ACTIVITY_HIT_BODY_RIGHT,
    ACTIVITY_NONE = 0x4B,
    ACTIVITY_END = 0x4C,                                // the one that plays fades out

    DOG_ANIM_NONE = 0x17,
};

constexpr bool IsLadderAnim(int anim) { return anim >= HUMAN_ANIM_LADDER_UP && anim <= HUMAN_ANIM_LADDER_SLIDE; }
constexpr bool IsLadderTopAnim(int anim) { return anim == HUMAN_ANIM_LADDER_TOP_ENTER || anim == HUMAN_ANIM_LADDER_TOP_LEAVE; }
constexpr bool IsClimbAnim(int anim) { return anim >= HUMAN_ANIM_FIRST_CLIMB && anim <= HUMAN_ANIM_LAST_CLIMB; }
constexpr bool IsInPlaceAnim(int anim) { return anim >= HUMAN_ANIM_FIRST_IN_PLACE && anim <= HUMAN_ANIM_LAST_IN_PLACE; }
constexpr bool IsInWaterAnim(int anim) { return anim >= HUMAN_ANIM_FIRST_IN_WATER && anim <= HUMAN_ANIM_LAST_IN_WATER; }
constexpr bool IsLeanAnim(int anim) { return anim >= HUMAN_ANIM_LEAN_LEFT && anim <= HUMAN_ANIM_LEAN_RIGHT_READY; }
constexpr bool IsDeathAnim(int anim) { return anim >= HUMAN_ANIM_FIRST_DEATH && anim <= HUMAN_ANIM_LAST_DEATH; }
constexpr bool IsReloadAnim(int carryAnim) { return carryAnim >= CARRY_ANIM_RELOAD_1 && carryAnim <= CARRY_ANIM_RELOAD_3; }
