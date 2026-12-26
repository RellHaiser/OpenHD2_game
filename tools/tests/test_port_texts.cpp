// The port's own texts (src/game/port_texts.h): every language of data/texts as the game shows it, a language that has no
// file, a loaded text file's before them, and the characters of both code pages. What the files hold is checked by
// tools/checks/port_texts.py.
#include "game/port_texts.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include "game/game_texts.h"
#include "ls3d/rw_data.h"

// Not called: no text file is loaded here.
int RW_DATA_CALL dtaOpen(const char *, bool) { return -1; }
int RW_DATA_CALL dtaSeek(int, int, int) { return -1; }
int RW_DATA_CALL dtaRead(int, void *, int) { return -1; }
bool RW_DATA_CALL dtaClose(int) { return false; }
int ShowMessage(const char *, const char *, unsigned int) { return 0; }

namespace {

int g_failed;

#define CHECK(condition) Check((condition), #condition, __LINE__, "")
#define CHECK_IN(condition, where) Check((condition), #condition, __LINE__, where)
bool Check(bool right, const char *what, int line, const std::string &where)
{
    if (!right) {
        ++g_failed;
        std::printf("line %d: %s%s%s\n", line, what, where.empty() ? "" : ", ", where.c_str());
    }
    return right;
}

std::string Text(const char *language, int id, bool unicodeFont = false)
{
    C_GameTexts texts;
    port_texts::AddTo(texts, language, unicodeFont);
    return texts.Get(id).c_str();
}

int Questions(const std::string &text)
{
    return static_cast<int>(std::count(text.begin(), text.end(), '?'));
}

void TestLanguages()
{
    C_GameTexts english;
    english.AddLines(port_texts::BuiltIn("english"));
    CHECK(english.GetTexts().size() > 100);
    for (const char *language : {"Czech", "english", "EnglishUS", "french", "german", "italian", "spanish"}) {
        std::string name = language;
        std::transform(name.begin(), name.end(), name.begin(), [](char c) { return c < 'a' ? static_cast<char>(c + 32) : c; });
        C_GameTexts file, shown;
        file.AddLines(port_texts::BuiltIn(name));
        port_texts::AddTo(shown, language, false);
        CHECK_IN(file.GetTexts().size() == english.GetTexts().size(), language);
        CHECK_IN(shown.GetTexts().size() == english.GetTexts().size(), language);
        for (const S_GameText &text : shown.GetTexts()) {
            const std::string where = name + " " + std::to_string(text.id);
            const std::string utf8 = file.Get(text.id).c_str(), game = text.text.c_str();
            // A character that the code page has not would be shown as '?'; every other is one byte.
            CHECK_IN(Questions(game) == Questions(utf8), where);
            const auto characters = std::count_if(utf8.begin(), utf8.end(), [](char c) { return (c & 0xC0) != 0x80; });
            CHECK_IN(static_cast<size_t>(characters) == game.size(), where);
        }
    }
}

void TestCodePages()
{
    CHECK(Text("english", 2741) == "HEADGEAR");
    CHECK(Text("Czech", 2741) == "POKR\xDDVKY HLAVY");            // Windows-1250
    CHECK(Text("Czech", 24004) == "P\xD9VODN\xCD P\xD8IBL\xCD\x8E" "EN\xCD MI\xD8IDEL");
    CHECK(Text("CZECH", 2741) == Text("Czech", 2741));            // (as the player's setting has it)
    CHECK(Text("Czech", 2741, true) == "POKR\xC3\x9DVKY HLAVY");  // the Unicode font: UTF-8
    CHECK(Text("EnglishUS", 24121) == "tires" && Text("english", 24121) == "tyres");
    CHECK(Text("Polish", 24000) == "DISPLAY SETUP");              // no file: English
    CHECK(Text("japan", 24000, true) == "DISPLAY SETUP");
    CHECK(port_texts::BuiltIn("polish").empty());

    using port_texts::ToGameText;
    CHECK(ToGameText("\xC3\xA9 \xC5\x93 \xE2\x82\xAC", "french", false) == "\xE9 \x9C \x80");
    CHECK(ToGameText("\xC5\x82 \xC3\xB6 \xE2\x82\xAC", "Polish", false) == "\xB3 \xF6 \x80");
    CHECK(ToGameText("\xC5\x82 \xE2\x80\x9E" "a\xE2\x80\x9D\xE2\x80\xA6", "german", false) == "? \"a\"...");
}

// (A text file that a player or a mod has in Text\<language>.)
void TestLoadedFirst()
{
    C_GameTexts texts;
    texts.AddLines("24000 \"MY DISPLAY\"\r\n5 \"the game's\"\r\n");
    port_texts::AddTo(texts, "german", false);
    CHECK(std::string(texts.Get(24000).c_str()) == "MY DISPLAY");
    CHECK(std::string(texts.Get(5).c_str()) == "the game's");
    CHECK(std::string(texts.Get(24009).c_str()) == Text("german", 24009));
}

}  // namespace

int main()
{
    TestLanguages();
    TestCodePages();
    TestLoadedFirst();
    if (g_failed)
        std::printf("%d failed\n", g_failed);
    return g_failed ? 1 : 0;
}
