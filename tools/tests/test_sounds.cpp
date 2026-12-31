// The sounds (src/game/sound_table.h, sound_changes.h): the original's table, what a file changes in it, and what a wrong file does.
//
//   test_sounds                                            a made-up table
//   test_sounds IngameSounds.def sounds.toml [stock.def]   also that this file, over nothing or the stock table, makes all of that
//                                                          IngameSounds.def (hd2mod convert)
#include "game/sound_table.h"

#include <cstdio>
#include <string>
#include <vector>

#include "ls3d/igraph.h"
#include "original_file.h"
#include "table_files.h"

void game_tables::Forget() {}
void dbgPrintf(const char *, ...) {}

namespace {

std::string Sample(const std::string &file, int chance, float nearRange, float farRange)
{
    return Chunk(0x514, Chunk(0x578, file + '\0') + Chunk(0x582, Bytes(chance)) + Chunk(0x58C, Bytes(nearRange)) + Chunk(0x596, Bytes(farRange)) +
                            Chunk(0x5A0, Bytes(0.0f)) + Chunk(0x5AA, Bytes(0.8f)) + Chunk(0x5BE, Bytes(0.0f)));
}

std::string Group(const std::string &name, const std::string &samples)
{
    return Chunk(0x4B0, Chunk(0x4BA, name + '\0') + samples + Chunk(0x51E, std::string(1, '\0')));
}

std::string Table()
{
    std::string chapters;
    for (int chapter = 0; chapter < SOUND_CHAPTER_COUNT; ++chapter) {
        std::string groups;
        if (chapter == SOUND_CHAPTER_WEAPON_SHOOTING)
            groups = Group("Gun", Sample("gun_a.wav", 50, 5.0f, 100.0f) + Sample("gun_b.wav", 100, 6.0f, 90.0f)) + Group("Free", "") +
                     Group("P\xECst", Sample("fist.wav", 100, 1.0f, 2.0f));
        chapters += Chunk(0x44C, Chunk(0x456, std::string("Chapter") + '\0') + groups);
    }
    return Chunk(1000, Chunk(0x41A, Bytes(990000) + Bytes(1500) + Bytes(990001) + Bytes(2500)) + chapters);
}

void Read(C_SoundTable &table, const std::string &text)
{
    Use("sounds", text);
    table.Load(true);
}

const S_SoundGroup &Gun(const C_SoundTable &table, int group)
{
    static const S_SoundGroup none;
    const S_SoundGroup *found = table.GetGroup(SOUND_CHAPTER_WEAPON_SHOOTING, group);
    return found ? *found : none;
}

bool Is(const S_SoundGroup &group, size_t place, const char *file, float nearRange, float farRange, float volume, int chance)
{
    if (place >= group.samples.size())
        return false;
    const S_SoundSample &sample = *group.samples[place];
    return sample.fileName == file && sample.nearRange == nearRange && sample.farRange == farRange && sample.volume == volume &&
           sample.probability == chance;
}

bool Said(size_t place, const char *part)
{
    return place < g_reported.size() && g_reported[place].find(part) != std::string::npos;
}

void TestChanges()
{
    C_SoundTable table;
    g_original = Table();
    Read(table, "");
    CHECK(g_reported.empty() && table.NumChapters() == SOUND_CHAPTER_COUNT);
    CHECK(Gun(table, 0).samples.size() == 2 && Is(Gun(table, 0), 0, "gun_a.wav", 5.0f, 100.0f, 0.8f, 50) && Gun(table, 1).samples.empty());
    CHECK(table.GetGroup(SOUND_CHAPTER_WEAPON_SHOOTING, 3) == nullptr && table.GetDubbingSampleSize(990001) == 2500);

    // One number for all files, one for each, and a list whose last one goes on; more files than before, and fewer.
    Read(table, "[weapon_shooting.0]\nfar = 70\nnear = [1, 2]\nalways_audible = true\n");
    CHECK(Is(Gun(table, 0), 0, "gun_a.wav", 1.0f, 70.0f, 0.8f, 50) && Is(Gun(table, 0), 1, "gun_b.wav", 2.0f, 70.0f, 0.8f, 100));
    CHECK(Gun(table, 0).alwaysAudible && Gun(table, 0).name == "Gun" && g_reported.empty());
    Read(table, "[weapon_shooting.0]\nfiles = ['1.wav', '2.wav', '3.wav']\nvolume = [1.0, 0.5]\n");
    CHECK(Is(Gun(table, 0), 0, "1.wav", 5.0f, 100.0f, 1.0f, 50) && Is(Gun(table, 0), 1, "2.wav", 6.0f, 90.0f, 0.5f, 100) &&
          Is(Gun(table, 0), 2, "3.wav", 6.0f, 90.0f, 0.5f, 100));
    Read(table, "[weapon_shooting.0]\nfiles = []\n[speech_lengths]\n990001 = 700\n90100001 = 800\n");
    CHECK(Gun(table, 0).samples.empty() && table.GetDubbingSampleSize(990001) == 700 && table.GetDubbingSampleSize(90100001) == 800 &&
          table.GetDubbingSampleSize(990000) == 1500);

    // New ones: what is between them and the table's is there and silent.
    Read(table, "[weapon_shooting.600]\nname = 'Mine'\nfiles = ['m.wav']\nnear = 3\nfar = 30\n[explosion.0]\nname = 'Bang'\n[weapon_shooting.5]\nname = 'Five'\n");
    CHECK(g_reported.empty() && Is(Gun(table, 600), 0, "m.wav", 3.0f, 30.0f, 1.0f, 100) && Gun(table, 600).name == "Mine");
    // (Nothing is between them, and the driver's sounds can be given back.)
    CHECK(table.GetGroup(SOUND_CHAPTER_WEAPON_SHOOTING, 599) == nullptr);
    table.ReleaseSounds();
    CHECK(Gun(table, 599).samples.empty() && Gun(table, 5).name == "Five" && table.GetGroup(SOUND_CHAPTER_WEAPON_SHOOTING, 601) == nullptr);
    CHECK(table.GetGroup(SOUND_CHAPTER_EXPLOSION, 0) && table.GetGroup(SOUND_CHAPTER_EXPLOSION, 0)->samples.empty());

    // Another sound in the place of one: nothing of the old one stays, and it is said, but for one that was silent. The same name in
    // another code page is the same.
    Read(table, "[weapon_shooting.0]\nname = 'Other'\nfiles = ['o.wav']\n[weapon_shooting.1]\nname = 'Used'\nfiles = ['u.wav']\n"
                "[weapon_shooting.2]\nname = 'P\xC4\x9Bst'\nfar = 3\n");
    CHECK(Gun(table, 0).samples.size() == 1 && Is(Gun(table, 0), 0, "o.wav", 0.0f, 20.0f, 1.0f, 100) && Is(Gun(table, 1), 0, "u.wav", 0.0f, 20.0f, 1.0f, 100));
    CHECK(Is(Gun(table, 2), 0, "fist.wav", 1.0f, 3.0f, 0.8f, 100));
    CHECK(g_reported.size() == 1 && Said(0, "test.toml, line 2: weapon_shooting.0 \"Other\" takes the place of \"Gun\""));

    // Read again while sounds are played: these keep theirs, until all are given back.
    Read(table, "[weapon_shooting.0]\nfar = 70\n");
    const S_SoundGroup *playing = table.GetGroup(SOUND_CHAPTER_WEAPON_SHOOTING, 0);
    Use("sounds", "[weapon_shooting.0]\nfiles = ['new.wav']\nfar = 80\n");
    table.Reload();
    CHECK(table.GetGroup(SOUND_CHAPTER_WEAPON_SHOOTING, 0) != playing && Is(*playing, 1, "gun_b.wav", 6.0f, 70.0f, 0.8f, 100));
    CHECK(Is(Gun(table, 0), 0, "new.wav", 5.0f, 80.0f, 0.8f, 50) && table.NumChapters() == SOUND_CHAPTER_COUNT && table.GetDubbingSampleSize(990001) == 2500);
    table.ReleaseSounds();
    CHECK(Is(Gun(table, 0), 0, "new.wav", 5.0f, 80.0f, 0.8f, 50));

    // Without the original's table: the file alone, once.
    C_SoundTable alone;
    g_original.clear();
    Read(alone, "[weapon_shooting.0]\nname = 'Mine'\nfiles = ['m.wav']\n");
    const S_SoundSample *sample = Gun(alone, 0).samples.empty() ? nullptr : Gun(alone, 0).samples[0];
    CHECK(sample && Is(Gun(alone, 0), 0, "m.wav", 0.0f, 20.0f, 1.0f, 100));
    alone.Load();
    CHECK(!Gun(alone, 0).samples.empty() && Gun(alone, 0).samples[0] == sample);
}

void TestMistakes()
{
    C_SoundTable table;
    g_original = Table();
    Read(table, "[weapon_shooting.3]\nfar = 3\n[weapon_shooting.0]\nfiles = 'a.wav'\nfar = -1\nnear = []\nvolume = ['x']\nfoo = 1\nname = ''\n"
                "[weapon_shooting.x]\n[weapon_shooting.32768]\nname = 'x'\n[weapons]\n[speech_lengths]\nx = 1\n5 = -1\n");
    CHECK(g_reported.size() == 12);
    CHECK(Is(Gun(table, 0), 0, "gun_a.wav", 5.0f, 100.0f, 0.8f, 50) && table.GetGroup(SOUND_CHAPTER_WEAPON_SHOOTING, 3) == nullptr);
    CHECK(Said(g_reported.size() - 1, "weapon_shooting.3 is a new sound and has no \"name\""));
}

template <class T> T At(const std::string &data, size_t at)
{
    T value = {};
    if (at + sizeof value <= data.size())
        std::memcpy(&value, &data[at], sizeof value);
    return value;
}

// The numbers in the root's chunk 0x41A of a whole table.
std::vector<int> SpokenLines(const std::string &data)
{
    std::vector<int> lines;
    for (size_t at = 6; at + 6 <= data.size();) {
        const size_t end = at + std::max<size_t>(At<uint32_t>(data, at + 2), 6);
        for (size_t line = at + 6; At<uint16_t>(data, at) == 0x41A && line + 8 <= end; line += 8)
            lines.push_back(At<int>(data, line));
        at = end;
    }
    return lines;
}

// The table that `text` makes of `stock` against the original's.
void TestConverted(const char *file, const char *text, const char *stock)
{
    C_SoundTable wanted, got;
    g_original = WholeFile(file);
    Read(wanted, "");
    g_original = stock ? WholeFile(stock) : "";
    Read(got, WholeFile(text));
    for (const std::string &problem : g_reported)
        std::printf("%s\n", problem.c_str());
    CHECK(g_reported.empty() && wanted.NumChapters() == got.NumChapters());
    int groups = 0, samples = 0;
    for (int chapter = 0; chapter < SOUND_CHAPTER_COUNT; ++chapter) {
        CHECK(wanted.GetChapter(chapter)->groups.size() == got.GetChapter(chapter)->groups.size());
        for (int number = 0; number < static_cast<int>(wanted.GetChapter(chapter)->groups.size()); ++number) {
            const S_SoundGroup *group = wanted.GetGroup(chapter, number), *made = got.GetGroup(chapter, number);
            if (!group) {
                CHECK(!made);
                continue;
            }
            if (!CHECK(made && made->samples.size() == group->samples.size() && made->alwaysAudible == group->alwaysAudible)) {
                std::printf("  %d.%d\n", chapter, number);
                continue;
            }
            ++groups;
            for (size_t i = 0; i < group->samples.size(); ++i, ++samples) {
                const S_SoundSample &one = *group->samples[i], &other = *made->samples[i];
                if (!CHECK(one.fileName == other.fileName && one.probability == other.probability && one.nearRange == other.nearRange &&
                           one.farRange == other.farRange && one.unknown10 == other.unknown10 && one.volume == other.volume &&
                           one.unknown18 == other.unknown18))
                    std::printf("  %d.%d, %s\n", chapter, number, one.fileName.c_str());
            }
        }
    }
    int lines = 0;
    for (const int line : SpokenLines(WholeFile(file))) {
        CHECK(wanted.GetDubbingSampleSize(line) == got.GetDubbingSampleSize(line));
        ++lines;
    }
    CHECK(groups > 0 && samples > 0 && lines > 0);
    std::printf("%s: %d sounds with %d files and %d spoken lines, each the same\n", file, groups, samples, lines);
}

}  // namespace

int main(int argc, char **argv)
{
    TestChanges();
    TestMistakes();
    if (argc >= 3)
        TestConverted(argv[1], argv[2], argc > 3 ? argv[3] : nullptr);
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}
