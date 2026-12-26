// (Port) Which of the two builds of OpenHD2 this is. 0: the full game, on `main`. 1: the 1.12-compatible build, made to play
// with the original's servers and clients. That one's branch, 1.12-compatible, has it at 1, and the code it switches; on
// `main` it chooses the version (game/game_version.h), ACTOR_SYNC_114 and STORE_ITEM_TYPE_BITS.
#pragma once

#ifndef HD2_COMPAT_112
#define HD2_COMPAT_112 0
#endif

// Submersibles, dogs, trains and attacking planes in network games (game/actor_net.h). The original sends nothing about them,
// so its servers and clients would not understand it: not in the 1.12-compatible build.
constexpr bool ACTOR_SYNC_114 = !HD2_COMPAT_112;

// The bits of an item's type in what is sent about the item store of a vehicle or a static weapon: the whole store
// (C_Car::WriteStore, C_StaticWeapon::WriteStore) and the ammo added to it (C_SeatWeaponAmmoMessage). The original's 8 cut a
// type from 256 up, so the clients got another item or none, and could not reload. 16 are what the soldiers' items have.
constexpr int STORE_ITEM_TYPE_BITS = HD2_COMPAT_112 ? 8 : 16;
