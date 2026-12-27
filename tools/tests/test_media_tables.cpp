// The tables of the music and the films (src/game/media_tables.h): that data/tables' music.toml and films.toml have the original's
// numbers and files, what a file of the game's folder changes, and what a wrong one does.
#include "game/media_tables.h"

#include <cstdio>
#include <string>
#include <vector>

#include "game/game_tables.h"
#include "ls3d/rw_data.h"
#include "table_files.h"

using namespace media_tables;

// (Only game_tables.cpp reads one, Tables\airsupport.tbl.)
int RW_DATA_CALL dtaOpen(const char *, bool) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaOpenWrite(const char *, int) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaSeek(int, int, int) { return 0; }
int RW_DATA_CALL dtaRead(int, void *, int) { return 0; }
int RW_DATA_CALL dtaWrite(int, const void *, int) { return 0; }
bool RW_DATA_CALL dtaClose(int) { return true; }

namespace {

using Names = std::vector<std::string>;

void Read(const std::string &name = "", const std::string &text = "")
{
    Forget();
    Use(name, text);
}

void TestMusic()
{
    const S_Music &music = Music();
    // C_MenuState, C_DebriefingScreens, C_Human::Die, C_VideoState
    CHECK(music.tracks.menu == 0 && music.tracks.won == 1 && music.tracks.lost == 2 && music.tracks.soldierDied == 7 && music.tracks.credits == 37);
    CHECK(music.fades.menu == 2000 && music.fades.debriefing == 2000 && music.fades.film == 2000 && music.fades.mission == 4000);
    CHECK(music.fades.load == 3000 && music.fades.over == 2000 && music.fades.overEnd == 10000);
    CHECK(music.volumes.film == 0.011f && music.volumes.briefing == 0.05f && music.volumes.over == 0.15f);
    CHECK(music.sounds.silence == 2000 && music.sounds.underWater == 0.4f && music.sounds.closedDoor == 0.5f);
    CHECK(g_reported.empty());
    Read("music", "[tracks]\nmenu = 12\n[volumes]\nover = 0\n");
    CHECK(Music().tracks.menu == 12 && Music().tracks.won == 1 && Music().volumes.over == 0.0f && Music().volumes.film == 0.011f && g_reported.empty());
    Read();
}

void TestFilms()
{
    const S_Films &films = Films();
    CHECK(films.films.start == Names({"Logo1.bik", "Logo2.bik", "Logo3.bik", "Intro.bik"}) && films.films.credits == "credits.bik");
    CHECK(films.films.seen == Names({"Intro.bik"}));
    // C_VideoState::Start
    CHECK(films.kinds.text == Names({"credits"}) && films.kinds.textOver == Names({"D_Outro"}) && films.kinds.music == Names({"Outro2"}));
    CHECK(IsOneOf(films.kinds.textOver, "D_Outro.bik") && !IsOneOf(films.kinds.textOver, "d_outro.bik") && !IsOneOf(films.kinds.text, "cred"));
    // C_QuickMessages, C_VideoState: in a mission and in a film
    CHECK(films.subtitles.perLetter == 200 && films.subtitles.least == 1000 && films.subtitles.speech == 1.2f && films.subtitles.leastSpeech == 1500);
    CHECK(films.subtitles.box[0] == 1.0 / 15.0 && films.subtitles.box[1] == 0.74 && films.subtitles.box[2] == 0.85);
    CHECK(films.subtitles.filmBox[0] == 0.125 && films.subtitles.filmBox[1] == 0.82 && films.subtitles.filmBox[2] == 0.98);
    CHECK(films.rollingText.speed == 50.0f && films.rollingText.end == 3000 && films.rollingText.filmEnd == 1200);
    // C_MovieList::Reset
    const S_Extra extras[] = {
        {0xA0, "Intro.bik"},          {0xA1, "IntroArctic.bik"},    {0xA2, "IntroAfrica.bik"},    {0xA3, "IntroNorway.bik"},   {0xA4, "IntroBurma.bik"},
        {0xA5, "IntroAlps.bik"},      {0xA6, "IntroNormandy.bik"},  {0xA7, "IntroCzech.avi"},     {0xA8, "Outro1.bik"},        {0xA9, "Outro2.bik"},
        {0x3EE8, "D_InFrance1.bik"},  {0x3EE4, "D_InAfrica1.bik"},  {0x3EE5, "D_InAfrica3.bik"},  {0x3EE9, "D_InSicily1.bik"}, {0x3EE6, "D_InBurgundy1.bik"},
        {0x3EE7, "D_InBurgundy2.bik"}, {0x3EEA, "D_Outro.bik"},
    };
    CHECK(films.extraCount == 17);
    for (int i = 0; i < 17; ++i)
        CHECK(films.extras[i].title == extras[i].title && films.extras[i].file == extras[i].file);
    CHECK(g_reported.empty());

    Read("films", "[films]\nstart = []\nseen = [\"Intro.bik\", \"New.bik\"]\n[extras]\n18 = {title = 24000, file = \"New.bik\"}\n[extras.1]\ntitle = 5\n");
    CHECK(Films().films.start.empty() && Films().films.seen.size() == 2 && Films().extraCount == 18 && Films().extras[17].file == "New.bik");
    CHECK(Films().extras[0].title == 5 && Films().extras[0].file == "Intro.bik" && g_reported.empty());
    Read();
}

void TestMistakes()
{
    const struct {
        const char *file, *text, *said;
    } mistakes[] = {
        {"music", "[tracks]\nwon = -2\n", "test.toml, line 2: tracks.won has to be a whole number from -1 to 9999"},
        {"music", "[volumes]\nfilm = 2\n", "test.toml, line 2: volumes.film has to be a number from 0 to 1"},
        {"films", "[films]\nstart = \"Intro.bik\"\n",
         "test.toml, line 2: films.start has to be texts of 1 to 63 plain characters, as [\"one\", \"two\"]"},
        {"films", "[films]\nstart = [\"\"]\n", "test.toml, line 2: films.start has to be texts of 1 to 63 plain characters, as [\"one\", \"two\"]"},
        {"films", "[subtitles]\nbox = [0.1, 0.7]\n", "test.toml, line 2: subtitles.box has to be three numbers from 0 to 1, as [1, 2, 3]"},
        {"films", "[extras]\n61 = {title = 1, file = \"New.bik\"}\n", "test.toml, line 2: extras.61 is not known"},
        {"films", "[extras]\n20 = {title = 1, file = \"New.bik\"}\n", "films.toml: extras.20 is left out: extras.18 before it has no file"},
    };
    for (const auto &mistake : mistakes) {
        Read(mistake.file, mistake.text);
        const S_Films &films = Films();
        const S_Music &music = Music();
        if (!CHECK(g_reported.size() == 1 && g_reported[0] == mistake.said))
            std::printf("  %s\n", g_reported.empty() ? "(nothing said)" : g_reported[0].c_str());
        // (What is wrong is left out.)
        CHECK(music.tracks.won == 1 && music.volumes.film == 0.011f && films.films.start.size() == 4 && films.subtitles.box[1] == 0.74 && films.extraCount == 17);
    }
    Read();
}

}  // namespace

int main()
{
    Read();
    TestMusic();
    TestFilms();
    TestMistakes();
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}
