// (Port) Mod profiles: several orders of the mods, each with its own mods on and off (docs/Mods.md, "Profiles").
//
// A profile is a file as Mods\load_order.txt, Mods\profiles\<name>.txt, that rw_data uses in its place: so all that is changed
// in the Mods screen is the current profile's. The mods that it does not name are off. Mods\profile.txt has the current one's
// name. Two are always there: "default" is load_order.txt itself, and "vanilla" has no mods and cannot be changed.
//
// `-modprofile <name>` on the command line of the game or the server takes another one for that run.
#pragma once

#include <string>
#include <vector>

namespace mod_profiles {

extern const char *const DEFAULT, *const VANILLA;

// The profile that `-modprofile` names ("in quotes" when it has spaces); empty: none.
std::string FromCommandLine(const std::string &commandLine);
// Before the first archive is opened: rw_data told of that profile.
void UseCommandLine(const std::string &commandLine);

// The two that are always there, then the others by name.
std::vector<std::string> List();
// The one that counts for the next start; default when its file is not there.
std::string Current();
// It is the command line's, and Select, Rename and Delete are not to be used.
bool IsForced();
// Can be a new one's name: a file's, and neither default's nor vanilla's.
bool IsNameAllowed(const std::string &name);

bool Select(const std::string &name);
enum E_Result { DONE, EXISTS, FAILED };
// A new one with the current one's mods, and current from then on.
E_Result Create(const std::string &name);
E_Result Rename(const std::string &from, const std::string &to);
// (The current one: default is, then.)
bool Delete(const std::string &name);

// Before a server's mods are saved as the order: vanilla cannot be changed, so the profile "server" is taken in its place.
bool MakeChangeable();

// Says in Tables\OpenHD2\errors.log that the profile asked for is not there.
void Report();

}  // namespace mod_profiles
