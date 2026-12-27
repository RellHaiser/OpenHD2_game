// (Port) OpenHD2's table of the animations, animations.toml (docs/Data_Tables.md): what the original's code had of them, and
// changes of its tables, Tables\anim.sav (human_anim_tables.h) and Tables\dog_anim.sav (melee_tracker.cpp). The animations
// have the names of human_anim_ids.inc there.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "game/human_anim_ids.h"
#include "game/table_values.h"

class C_Fnv;

namespace anim_table {

// Some animations, one of which is played: the first is `first`, a list has their distances from it.
struct S_Choice {
    explicit S_Choice(int firstAnim) : first(firstAnim) {}

    // By any number that is not negative.
    int Get(int number) const { return first + (list.empty() ? 0 : list[static_cast<size_t>(number) % list.size()]); }

    int first;
    std::vector<int> list;
};
struct S_DeathChoice : S_Choice {
    S_DeathChoice() : S_Choice(HUMAN_ANIM_FIRST_DEATH) {}
};
struct S_HitChoice : S_Choice {
    S_HitChoice() : S_Choice(ACTIVITY_FIRST_HIT) {}
};
struct S_DogDeathChoice : S_Choice {
    S_DogDeathChoice() : S_Choice(DOG_ANIM_DEATH_LYING_1) {}
};

// (The way is that of the fall. In place: there is no room to fall.)
struct S_StanceDeaths {
    S_DeathChoice forward, backward, left, right, inPlace, blast, backstab;
};
struct S_Deaths {
    S_StanceDeaths standing, crouching;
    S_DeathChoice lying, lyingInPlace, lyingBlast, lyingBackstab;
    S_DeathChoice chair, floor, astride, car;           // sitting there
    S_DeathChoice crouchingSeat;                        // crouching in a vehicle's seat that he falls out of
    S_DeathChoice tiedUp, drowned;
};
struct S_DogDeaths {
    S_DogDeathChoice standing, lying;
};

// The reactions to hits, by where they came from. (The body's: from a side before from ahead or behind.)
struct S_HitSides {
    S_HitChoice front, behind;
};
struct S_HitReactions {
    S_HitSides head, leftArm, rightArm, body, leftLeg, rightLeg;
    S_HitChoice bodyLeft, bodyRight;
};

// How the arms reload, by the magazine that the weapon's model has (C_WeaponItem::GetProjectileKind): the places of
// CARRY_ANIM_RELOAD_1 to _3. An item can have its own (S_ItemRules::reloadAnimation).
struct S_Reloads {
    int mag1 = 0, mag2 = 0, mag3 = 0;

    int Get(int projectileKind) const { return projectileKind == 3 ? mag2 : projectileKind == 4 ? mag3 : mag1; }
};

// What a soldier does who stands or crouches still for a while.
struct S_Fidgets {
    S_Choice standing{HUMAN_ANIM_STAND_FIDGET_1}, crouching{HUMAN_ANIM_CROUCH_FIDGET_1};
    S_Limits first, next;                               // ms until it: more than the least, less than the most
};

// The files of the soldier in the equipment screens: three to stand, and the arms by the way of carrying (item_defs.h).
struct S_MenuSoldier {
    std::string idle1, idle2, idle3, hands, smg, sidearm, rifle, lmg, launcher;
};

// A slot's changes of the original's tables. One that has none of a value has these.
struct S_SlotChange {
    int slot = 0;
    std::string file = "?";                             // (no file's name can be that)
    float blend = -1.0f, weight = -1.0f;
    int start = -1;
};
enum E_CarryTable { CARRY_TABLES = 6 };                 // (nothing reads the seventh of anim.sav)

struct S_Animations {
    S_Deaths deaths;
    S_DogDeaths dogDeaths;
    S_HitReactions hits;
    S_Reloads reloads;
    S_Fidgets fidgets;
    S_MenuSoldier menuSoldier;
    std::vector<S_SlotChange> movement[2], carry[CARRY_TABLES], activities, seatWeapons, dogs;
};
const S_Animations &Get();

// The changes in the records of a whole anim.sav, and of a whole dog_anim.sav.
constexpr int DOG_RECORD_SIZE = 0x18;                   // the file's name, then the blend time in ms
constexpr int DOG_NAME_SIZE = 0x14;
void ChangeSoldiers(uint8_t *records);
void ChangeDogs(uint8_t *records);

// What the players of a network game have to have alike: the slots' files, which say how long a move takes.
void AddTo(C_Fnv &sum);

// (The test: the table is read again.)
void Forget();

}  // namespace anim_table
