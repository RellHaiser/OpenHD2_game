// (Port) Which of the two builds of OpenHD2 this is. 0: the full game, on `main`. 1: the 1.12-compatible build, made to play
// with the original's servers and clients. That one's branch, 1.12-compatible, has it at 1, and the code it switches; on
// `main` it chooses the version (game/game_version.h), ACTOR_SYNC_114, STORE_ITEM_TYPE_BITS and MAX_ITEM_TYPES.
#pragma once

#ifndef HD2_COMPAT_112
#define HD2_COMPAT_112 0
#endif

// Submersibles, dogs, trains and attacking planes in network games (game/actor_net.h). The original sends nothing about them,
// so its servers and clients would not understand it: not in the 1.12-compatible build.
constexpr bool ACTOR_SYNC_114 = !HD2_COMPAT_112;

// The vehicles' headlights in network games (C_Car::SwitchHeadlights): a message of the car, and a bit of its state for a
// joining client. The original has neither: in the 1.12-compatible build the headlights are single player's.
constexpr bool HEADLIGHTS_SYNC = !HD2_COMPAT_112;

// The bits of an item's type in what is sent about the item store of a vehicle or a static weapon: the whole store
// (C_Car::WriteStore, C_StaticWeapon::WriteStore) and the ammo added to it (C_SeatWeaponAmmoMessage). The original's 8 cut a
// type from 256 up, so the clients got another item or none, and could not reload. 16 are what the soldiers' items have.
constexpr int STORE_ITEM_TYPE_BITS = HD2_COMPAT_112 ? 8 : 16;

// The item types are 0..MAX_ITEM_TYPES-1. The original has 500, the slots of its items.sav, and so its servers and clients
// know no more. The rest are items.toml's (game/item_table.h). A type is sent, and saved with a soldier (S_SoldierItem), as
// a signed number of 16 bits, -1 for no item: 32767 is the highest there is room for. Few of them exist: loop over
// C_ItemsModule::GetItemTypes, and do not make arrays of this size.
constexpr int MAX_ITEM_TYPES = HD2_COMPAT_112 ? 500 : 0x8000;
