// (Port) Reads the game's tables again while a mission of single player runs, for those who try values out: the console's
// `reloadtables` (net/net_console_vars.cpp; docs/Data_Tables.md, "Trying out values").
//
// What the code asks a table for is new at once. What something was made by stays with it: the health of a soldier who is there,
// a sound that plays, an effect that is seen. The old tables are kept for these, and the definitions of the items take the new
// values in where they are. Not read again are the files of the soldiers' and dogs' movements, the roster and the list of maps.
#pragma once

// Reads them, and says in the game's messages that it did, what is wrong with them and what needs a new start.
void ReloadTables();
