// OpenHD2's tables of the music and the films (see media_tables.h).
#include "game/media_tables.h"

#include <cstring>

#include "game/table_fields.h"

namespace media_tables {

namespace {

using namespace table_check;
using namespace table_fields;

constexpr float NO_TRACK = -1.0f, TRACKS = 9999.0f, LONG = 600000.0f, TEXTS = 99999999.0f;

const Fields<S_Tracks> &TracksFields()
{
    using T = S_Tracks;
    static const Fields<T> fields = {
        Field("menu", &T::menu, NO_TRACK, TRACKS),
        Field("won", &T::won, NO_TRACK, TRACKS),
        Field("lost", &T::lost, NO_TRACK, TRACKS),
        Field("soldier_died", &T::soldierDied, NO_TRACK, TRACKS),
        Field("credits", &T::credits, NO_TRACK, TRACKS),
    };
    return fields;
}

const Fields<S_MusicFades> &FadesFields()
{
    using T = S_MusicFades;
    static const Fields<T> fields = {
        Field("menu", &T::menu, 0.0f, LONG),
        Field("debriefing", &T::debriefing, 0.0f, LONG),
        Field("film", &T::film, 0.0f, LONG),
        Field("mission", &T::mission, 0.0f, LONG),
        Field("load", &T::load, 0.0f, LONG),
        Field("over", &T::over, 0.0f, LONG),
        Field("over_end", &T::overEnd, 0.0f, LONG),
    };
    return fields;
}

const Fields<S_MusicVolumes> &VolumesFields()
{
    using T = S_MusicVolumes;
    static const Fields<T> fields = {
        Field("film", &T::film, 0.0f, 1.0f),
        Field("briefing", &T::briefing, 0.0f, 1.0f),
        Field("over", &T::over, 0.0f, 1.0f),
    };
    return fields;
}

const Fields<S_Sounds> &SoundsFields()
{
    using T = S_Sounds;
    static const Fields<T> fields = {
        Field("silence", &T::silence, 1.0f, LONG),
        Field("under_water", &T::underWater, 0.0f, 1.0f),
        Field("closed_door", &T::closedDoor, 0.0f, 1.0f),
    };
    return fields;
}

const Fields<S_FilmList> &FilmListFields()
{
    using T = S_FilmList;
    static const Fields<T> fields = {
        Texts("start", &T::start),
        Text("credits", &T::credits, 1),
        Texts("seen", &T::seen),
    };
    return fields;
}

const Fields<S_FilmKinds> &FilmKindsFields()
{
    using T = S_FilmKinds;
    static const Fields<T> fields = {
        Texts("text", &T::text),
        Texts("text_over", &T::textOver),
        Texts("music", &T::music),
    };
    return fields;
}

const Fields<S_Extra> &ExtraFields()
{
    using T = S_Extra;
    static const Fields<T> fields = {
        Field("title", &T::title, 0.0f, TEXTS),
        Text("file", &T::file, 1),
    };
    return fields;
}

const Fields<S_Subtitles> &SubtitlesFields()
{
    using T = S_Subtitles;
    static const Fields<T> fields = {
        Field("per_letter", &T::perLetter, 0.0f, 10000.0f),
        Field("least", &T::least, 0.0f, LONG),
        Field("speech", &T::speech, 0.0f, 100.0f),
        Field("least_speech", &T::leastSpeech, 0.0f, LONG),
        Field("box", &T::box, 0.0f, 1.0f),
        Field("film_box", &T::filmBox, 0.0f, 1.0f),
    };
    return fields;
}

const Fields<S_RollingText> &RollingTextFields()
{
    using T = S_RollingText;
    static const Fields<T> fields = {
        Field("speed", &T::speed, 1.0f, 10000.0f),
        Field("end", &T::end, 0.0f, LONG),
        Field("film_end", &T::filmEnd, 0.0f, LONG),
    };
    return fields;
}

}  // namespace

// (See table_fields.h.)
template <class F> static void ForEach(S_Music &table, F section)
{
    section("tracks", table.tracks, TracksFields());
    section("fades", table.fades, FadesFields());
    section("volumes", table.volumes, VolumesFields());
    section("sounds", table.sounds, SoundsFields());
}
template <class F> static void ForEach(S_Films &table, F section)
{
    section("films", table.films, FilmListFields());
    section("kinds", table.kinds, FilmKindsFields());
    section("subtitles", table.subtitles, SubtitlesFields());
    section("rolling_text", table.rollingText, RollingTextFields());
    for (int i = 0; i < EXTRAS; ++i)
        section("extras." + std::to_string(i + 1), table.extras[i], ExtraFields());
}

namespace {

void ReadMusic(S_Music &music, Problems &problems) { ReadFile("music", music, problems); }

void ReadFilms(S_Films &films, Problems &problems)
{
    ReadFile("films", films, problems);
    while (films.extraCount < EXTRAS && !films.extras[films.extraCount].file.empty())
        ++films.extraCount;
    for (int i = films.extraCount + 1; i < EXTRAS; ++i) {
        if (!films.extras[i].file.empty()) {
            problems.push_back("films.toml: extras." + std::to_string(i + 1) + " is left out: extras." + std::to_string(films.extraCount + 1) +
                               " before it has no file");
            break;
        }
    }
}

using MusicTable = C_Table<S_Music, &ReadMusic>;
using FilmTable = C_Table<S_Films, &ReadFilms>;

}  // namespace

const S_Music &Music() { return MusicTable::Get(); }
const S_Films &Films() { return FilmTable::Get(); }

bool IsOneOf(const std::vector<std::string> &names, const char *file)
{
    for (const std::string &name : names) {
        if (std::strncmp(file, name.c_str(), name.size()) == 0)
            return true;
    }
    return false;
}

void Forget()
{
    MusicTable::Forget();
    FilmTable::Forget();
}

void Describe(table_schema::S_Schema &schema)
{
    table_fields::DescribeFile<S_Music>("music", schema);
    table_fields::DescribeFile<S_Films>("films", schema);
}

}  // namespace media_tables
