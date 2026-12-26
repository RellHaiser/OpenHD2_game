// (Port) The 1.12-compatible build: in a network game it plays by the original's rules, on original servers and with
// original clients. What needs the others to have this build too, or computes the shared game differently, works in single
// player only: the simulation fixes (host_options::SimulationFixes), the host's options (game/host_options.h; their commands in
// net/net_console_commands.cpp and net/rpc_game.cpp are left out) more than the original's 100 frames a second
// (improved::FrameLimit), which was not tried with other players yet, and the exact clock (LimitFrameTime, game/app.cpp).
// Climbing onto vehicles stays in network games, by each player's own setting (host_options::IsOn): the game had it before a
// patch, and an original machine plays such a climb as any other.
// Its version is the original's with a third number, 1.12.2 (game/game_version.h).
//
// 1 unless the build says otherwise; the harness suites of the features left out are built with 0.
#pragma once

#ifndef HD2_COMPAT_112
#define HD2_COMPAT_112 1
#endif

// The bits of an item's type in what is sent about the item store of a vehicle or a static weapon: the whole store
// (C_Car::WriteStore, C_StaticWeapon::WriteStore) and the ammo added to it (C_SeatWeaponAmmoMessage). The original's 8 cut a
// type from 256 up, so the clients got another item or none, and could not reload. 16 are what the soldiers' items have.
constexpr int STORE_ITEM_TYPE_BITS = HD2_COMPAT_112 ? 8 : 16;
