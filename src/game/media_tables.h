// (Port) What is played around the missions and in them, as tables: the music (music.toml), and the films, their subtitles and
// the rolling credits (films.toml). (data_tables.h; docs/Data_Tables.md describes the files.) They are read when they are first
// asked for, so not before the archives are open. Nothing of them is in a checksum: each machine plays its own.
//
// What a struct has here is empty: the built-in files have the values, and test_media_tables compares them with the original's.
#pragma once

#include <string>
#include <vector>

namespace table_schema {
struct S_Schema;
}

namespace media_tables {

// --- music.toml ------------------------------------------------------------------------------------
// Tracks: the groups of the sound table's chapter "Music" (SOUND_CHAPTER_MUSIC). -1: none.
struct S_Tracks {
    int menu = 0;
    int won = 0, lost = 0;                              // the debriefing
    int soldierDied = 0;                                // one of the squad: over the mission's
    int credits = 0;                                    // and the films with "music"
};
// ms
struct S_MusicFades {
    int menu = 0;                                       // from the credits' back to the menu's
    int debriefing = 0;
    int film = 0;                                       // into a film and out of it
    int mission = 0;                                    // to the alarm's music and back, and to a cutscene's
    int load = 0;                                       // after a saved game
    int over = 0;                                       // a track over another one starts,
    int overEnd = 0;                                    // and the other one is as loud as before
};
// The music's volume, 0 to 1.
struct S_MusicVolumes {
    float film = 0.0f, briefing = 0.0f;                 // under a film
    float over = 0.0f;                                  // under another track
};
struct S_Sounds {
    int silence = 0;                                    // ms after a mission starts
    float underWater = 0.0f;                            // times this
    float closedDoor = 0.0f;                            // through a closed one: times this
};
struct S_Music {
    S_Tracks tracks;
    S_MusicFades fades;
    S_MusicVolumes volumes;
    S_Sounds sounds;
};
const S_Music &Music();

// --- films.toml ------------------------------------------------------------------------------------
struct S_FilmList {
    std::vector<std::string> start;                     // one after the other, before the menu
    std::string credits;
    std::vector<std::string> seen;                      // among the extras from the start
};
// By how a film's name begins.
struct S_FilmKinds {
    std::vector<std::string> text;                      // no film: its text rolls, to the credits' music
    std::vector<std::string> textOver;                  // its text rolls over it, and goes on until it is through
    std::vector<std::string> music;                     // the credits' music under it
};
// The extras menu's.
struct S_Extra {
    int title = -1;                                     // its text
    std::string file;
};
struct S_Subtitles {
    int perLetter = 0;                                  // ms for each character, without a voice
    int least = 0;                                      // ms
    float speech = 0.0f;                                // with one: its length, times this
    int leastSpeech = 0;                                // ms
    double box[3] = {};                                 // in a mission: the space at the sides, the top and the bottom, in parts of the screen
    double filmBox[3] = {};                             // in a film
};
struct S_RollingText {
    float speed = 0.0f;                                 // pixels in a second on a screen 1024 wide (its file can change it)
    int end = 0;                                        // ms after its last line
    int filmEnd = 0;                                    // ms after the film
};
constexpr int EXTRAS = 60;                              // (numbered from 1)
struct S_Films {
    S_FilmList films;
    S_FilmKinds kinds;
    S_Subtitles subtitles;
    S_RollingText rollingText;
    S_Extra extras[EXTRAS];
    int extraCount = 0;                                 // the first ones, up to one without a file
};
const S_Films &Films();
// `file` begins with one of `names`.
bool IsOneOf(const std::vector<std::string> &names, const char *file);

// (The test: the tables are read again.)
void Forget();

// What the tables can have (table_schema.h), for hd2mod.
void Describe(table_schema::S_Schema &schema);

}  // namespace media_tables
