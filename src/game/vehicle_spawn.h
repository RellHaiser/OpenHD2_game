// (Port) Puts a vehicle into the running mission of single player: the console's `spawnvehicle` (net/net_console_vars.cpp;
// docs/Data_Tables.md, "Spawning a vehicle").
//
// How it drives, takes damage and sounds is one of the types of vehicle_types.toml, which the original has in its missions: the
// type that was asked for, or the one its model has there. From then on it is a vehicle as the mission's own.
//
// They are the last actors of the mission, in the order they came. A saved game names them before the actors' states, so that
// each finds its own. When the mission starts again they are gone.
#pragma once

#include <string>

class C_chunk;

namespace vehicle_spawn {

// The console's: "<model> [type]", the model's file with or without "La_" and ".4ds". In front of the soldier who is played, or
// beside or behind where there is no room. Says in the game's messages what is wrong; without a model, which there are.
void Command(const std::string &line);

// Takes them out of the mission. (Nobody may be in one any more, nor have it as a target.)
void RemoveAll();
// The mission goes, and its actors with it.
void Forget();

bool Any();
// Which there are. (Without any the saved game has no chunk for them, and is as the original's.)
void Save(C_chunk &chunk);
// Makes them again, before the actors' states are read. False, and says so, when one's model is missing: the states would then be
// read for other actors.
bool Load(C_chunk &chunk);

}  // namespace vehicle_spawn
