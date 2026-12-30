// (Port) The mods' texts: Tables\OpenHD2\texts\<language>.toml (docs/Data_Tables.md), which change the texts that the game
// has loaded (g_texts) and add new ones, in the mods' order like every other table.
#pragma once

#include <string>
#include <vector>

class C_GameTexts;

namespace text_table {

// The numbers a file can have. (Those after them are given out by the program: campaign_pack.h, item_table.h.)
constexpr int LAST_TEXT = 0x0FFFFFFF;

// Takes the files' texts over into `texts`, all of whose own have been loaded. A number that is new and that the language's
// files do not have gets the English files' text. What is wrong is added to `problems`.
void Apply(C_GameTexts &texts, const char *language, bool unicodeFont, std::vector<std::string> &problems);

}  // namespace text_table
