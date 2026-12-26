// (Port) The texts of the port's own menus and messages, in every language that has a file in data/texts. The files are
// built into both programs and their texts added to the game's (g_texts), which shows them as its own.
#pragma once

#include <string>

class C_GameTexts;

namespace port_texts {

// The file of a language (its folder's name in Text, in small letters) as built into the program
// (port_texts_builtin.cpp, made by cmake/BuiltInFiles.cmake); empty for a language that has none.
std::string BuiltIn(const std::string &language);

// UTF-8 (`text` has to be valid) as the game's texts are in a language: UTF-8 with the Unicode font, else a byte a character, in Windows-1250 for
// Central Europe's languages and Windows-1252 for the others.
std::string ToGameText(const std::string &text, const char *language, bool unicodeFont);

// The port's texts in a language, the English ones where it has none, added to `texts`: a text already there stays, so a
// loaded text file can change them.
void AddTo(C_GameTexts &texts, const char *language, bool unicodeFont);

}  // namespace port_texts
