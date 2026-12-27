// The table of the animations (src/game/anim_table.h): that data/tables/animations.toml has the original's choices, what a file of
// the game's folder changes in the original's records and in the checksum, and what a wrong file does.
//
//   test_anim_table                               the file of the repository, and small ones
//   test_anim_table anim.sav animations.toml      also that this file, over an empty anim.sav, has all of that anim.sav
//                                                 (tools/tables/convert_animations.py)
#include "game/anim_table.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include "game/game_tables.h"
#include "game/human_anim_tables.h"
#include "game/pending.h"
#include "ls3d/rw_data.h"
#include "table_files.h"

// (Only game_tables.cpp reads one, Tables\airsupport.tbl.)
int RW_DATA_CALL dtaOpen(const char *, bool) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaOpenWrite(const char *, int) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaSeek(int, int, int) { return 0; }
int RW_DATA_CALL dtaRead(int, void *, int) { return 0; }
int RW_DATA_CALL dtaWrite(int, const void *, int) { return 0; }
bool RW_DATA_CALL dtaClose(int) { return true; }

namespace {

constexpr int MOVEMENT_SIZE = C_HumanAnimTable::RECORDS_SIZE, CARRY_SIZE = C_CarryAnimTable::RECORDS_SIZE;
constexpr int ACTIVITIES = 2 * MOVEMENT_SIZE + CARRY_ANIM_TABLES * CARRY_SIZE;
constexpr int SEAT_WEAPONS = ACTIVITIES + C_ActivityAnimTable::RECORDS_SIZE;
constexpr int FILE_SIZE = SEAT_WEAPONS + C_SeatWeaponAnimTable::RECORDS_SIZE;

// A record's values, from where it starts in the file; no blend time and weight where it has none.
struct S_Values {
    std::string file;
    uint32_t flags = 0;
    float blend = 0.0f, weight = 0.0f;

    bool operator==(const S_Values &other) const
    {
        return file == other.file && flags == other.flags && blend == other.blend && weight == other.weight;
    }
};

template <class T> T At(const std::vector<uint8_t> &records, int offset)
{
    T value;
    std::memcpy(&value, records.data() + offset, sizeof value);
    return value;
}

std::string NameAt(const std::vector<uint8_t> &records, int offset)
{
    const std::string text(reinterpret_cast<const char *>(records.data()) + offset, 0x14);
    return text.substr(0, text.find('\0'));
}

S_Values Movement(const std::vector<uint8_t> &records, int offset)
{
    return {NameAt(records, offset + 8), At<uint32_t>(records, offset), At<float>(records, offset + 4), 0.0f};
}

S_Values Carry(const std::vector<uint8_t> &records, int offset)
{
    return {NameAt(records, offset + 4), At<uint32_t>(records, offset), At<float>(records, offset + 0x1C), At<float>(records, offset + 0x18)};
}

int MovementPlace(int table, int id, int stance, int pace = 0)
{
    const int slot = id < HUMAN_ANIM_FIRST_6X ? id * 3 + stance : 166 * 3 + (id - HUMAN_ANIM_FIRST_6X) * 18 + stance * 6 + pace;
    return table * MOVEMENT_SIZE + slot * C_HumanAnimTable::RECORD_SIZE;
}
int CarryPlace(int table, int id, int stance)
{
    return 2 * MOVEMENT_SIZE + table * CARRY_SIZE + (id * 3 + stance) * C_CarryAnimTable::RECORD_SIZE;
}
int ActivityPlace(int id, int stance) { return ACTIVITIES + (id * 3 + stance) * C_ActivityAnimTable::RECORD_SIZE; }

// Records of which each slot has values of its own.
std::vector<uint8_t> Records()
{
    std::vector<uint8_t> records(FILE_SIZE, 0);
    const auto fill = [&](int from, int count, int size, int name, int flags, int blend, int weight) {
        for (int i = 0; i < count; ++i) {
            uint8_t *record = records.data() + from + i * size;
            std::snprintf(reinterpret_cast<char *>(record) + name, 0x14, "old%05d", from + i);
            const uint32_t flag = 3;
            const float time = 100.0f, one = 0.9f;
            if (flags >= 0)
                std::memcpy(record + flags, &flag, 4);
            if (blend >= 0)
                std::memcpy(record + blend, &time, 4);
            if (weight >= 0)
                std::memcpy(record + weight, &one, 4);
        }
    };
    for (int i = 0; i < 2; ++i)
        fill(i * MOVEMENT_SIZE, C_HumanAnimTable::SLOT_COUNT, 0x1C, 8, 0, 4, -1);
    for (int i = 0; i < CARRY_ANIM_TABLES; ++i)
        fill(2 * MOVEMENT_SIZE + i * CARRY_SIZE, C_CarryAnimTable::SLOT_COUNT, 0x20, 4, 0, 0x1C, 0x18);
    fill(ACTIVITIES, C_ActivityAnimTable::SLOT_COUNT, 0x1C, 8, 0, 4, -1);
    fill(SEAT_WEAPONS, C_SeatWeaponAnimTable::SLOT_COUNT, 0x14, 0, -1, -1, -1);
    return records;
}

// The records' bytes that are different, as the places of whole ones.
std::set<int> Differences(const std::vector<uint8_t> &first, const std::vector<uint8_t> &second)
{
    std::set<int> places;
    for (int i = 0; i < FILE_SIZE; ++i) {
        if (first[static_cast<size_t>(i)] == second[static_cast<size_t>(i)])
            continue;
        const int carry = 2 * MOVEMENT_SIZE;
        const int from = i < carry ? 0 : i < ACTIVITIES ? carry : i < SEAT_WEAPONS ? ACTIVITIES : SEAT_WEAPONS;
        const int size = from == carry ? 0x20 : from == SEAT_WEAPONS ? 0x14 : 0x1C;
        places.insert(from + (i - from) / size * size);
    }
    return places;
}

std::vector<int> AnimsOf(const anim_table::S_Choice &choice)
{
    std::vector<int> anims;
    for (size_t i = 0; i < choice.list.size(); ++i)
        anims.push_back(choice.Get(static_cast<int>(i)));
    return anims;
}

using Anims = std::vector<int>;

// (The numbers as the original's code had them.)
void TestOriginal()
{
    const anim_table::S_Deaths &deaths = anim_table::Get().deaths;
    CHECK(AnimsOf(deaths.standing.forward) == Anims({0x77, 0x78, 0x79, 0x7A, 0x7B}));
    CHECK(AnimsOf(deaths.standing.backward) == Anims({0x7C, 0x7D, 0x7E, 0x7F}));
    CHECK(AnimsOf(deaths.standing.left) == Anims({0x81}) && AnimsOf(deaths.standing.right) == Anims({0x82}));
    CHECK(AnimsOf(deaths.standing.inPlace) == Anims({0x80}) && AnimsOf(deaths.standing.blast) == Anims({0x74}) &&
          AnimsOf(deaths.standing.backstab) == Anims({0x98}));
    CHECK(AnimsOf(deaths.crouching.forward) == Anims({0x83, 0x84, 0x85, 0x86}));
    CHECK(AnimsOf(deaths.crouching.backward) == Anims({0x87, 0x88, 0x89}));
    CHECK(AnimsOf(deaths.crouching.left) == Anims({0x8B}) && AnimsOf(deaths.crouching.right) == Anims({0x8C}));
    CHECK(AnimsOf(deaths.crouching.inPlace) == Anims({0x8A}) && AnimsOf(deaths.crouching.blast) == Anims({0x75}) &&
          AnimsOf(deaths.crouching.backstab) == Anims({0x99}) && AnimsOf(deaths.crouchingSeat) == Anims({0x83, 0x84, 0x85}));
    CHECK(AnimsOf(deaths.lying) == Anims({0x8D, 0x8E, 0x8F, 0x90, 0x91}) && AnimsOf(deaths.lyingInPlace) == Anims({0x8D}) &&
          AnimsOf(deaths.lyingBlast) == Anims({0x76}) && AnimsOf(deaths.lyingBackstab) == Anims({0x8D}));
    CHECK(AnimsOf(deaths.chair) == Anims({0x92, 0x93}) && AnimsOf(deaths.floor) == Anims({0x94}) &&
          AnimsOf(deaths.astride) == Anims({0x72, 0x73}) && AnimsOf(deaths.car) == Anims({0x95, 0x96, 0x97}));
    CHECK(AnimsOf(deaths.tiedUp) == Anims({0x71}) && AnimsOf(deaths.drowned) == Anims({0x9A}));
    CHECK(deaths.standing.forward.Get(99) == 0x7B && deaths.standing.backward.Get(7) == 0x7F);

    const anim_table::S_DogDeaths &dogs = anim_table::Get().dogDeaths;
    CHECK(AnimsOf(dogs.standing) == Anims({0x0F, 0x10, 0x11}) && AnimsOf(dogs.lying) == Anims({0x0D, 0x0E}));
    const anim_table::S_Fidgets &fidgets = anim_table::Get().fidgets;
    CHECK(AnimsOf(fidgets.standing) == Anims({0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35}));
    CHECK(AnimsOf(fidgets.crouching) == Anims({0x39, 0x3A, 0x3B, 0x3C, 0x3D}));
    CHECK(fidgets.first.least == 15500 && fidgets.first.most == 15500 + 25000 && fidgets.next.least == 15500 &&
          fidgets.next.most == 15500 + 10000);
    const anim_table::S_MenuSoldier &menu = anim_table::Get().menuSoldier;
    const std::string files[] = {menu.idle1, menu.idle2, menu.idle3, menu.hands, menu.smg, menu.sidearm, menu.rifle, menu.lmg, menu.launcher};
    static const char *const FILES[] = {"!static02NEW", "!walkFN6c4", "!vpredP", "!drzgran1", "!klidMG", "(kliddrz21", "(pzbp",
                                        "!klidMG", "!bazKLIDst"};
    for (int i = 0; i < 9; ++i)
        CHECK(files[i] == FILES[i]);

    // GetHitActivity (human_work.cpp)
    const anim_table::S_HitReactions &hits = anim_table::Get().hits;
    CHECK(AnimsOf(hits.head.front) == Anims({0x1E}) && AnimsOf(hits.head.behind) == Anims({0x1F}));
    CHECK(AnimsOf(hits.leftArm.front) == Anims({0x20}) && AnimsOf(hits.leftArm.behind) == Anims({0x22}));
    CHECK(AnimsOf(hits.rightArm.front) == Anims({0x24}) && AnimsOf(hits.rightArm.behind) == Anims({0x26}));
    CHECK(AnimsOf(hits.body.front) == Anims({0x30}) && AnimsOf(hits.body.behind) == Anims({0x31}));
    CHECK(AnimsOf(hits.bodyLeft) == Anims({0x32}) && AnimsOf(hits.bodyRight) == Anims({0x33}));
    CHECK(AnimsOf(hits.leftLeg.front) == Anims({0x28}) && AnimsOf(hits.leftLeg.behind) == Anims({0x2A}));
    CHECK(AnimsOf(hits.rightLeg.front) == Anims({0x2C}) && AnimsOf(hits.rightLeg.behind) == Anims({0x2E}));
    // GetReloadAnim: the second for the kinds 3 and 4
    const anim_table::S_Reloads &reloads = anim_table::Get().reloads;
    CHECK(reloads.mag1 == 0 && reloads.mag2 == 1 && reloads.mag3 == 1);
    for (int kind = 0; kind < 8; ++kind)
        CHECK(reloads.Get(kind) == (kind == 2 || (kind != 3 && kind != 4) ? 0 : 1));

    std::vector<uint8_t> records = Records();
    anim_table::ChangeSoldiers(records.data());
    CHECK(records == Records());
    std::vector<uint8_t> dogRecords(23 * anim_table::DOG_RECORD_SIZE, 7);
    anim_table::ChangeDogs(dogRecords.data());
    CHECK(dogRecords == std::vector<uint8_t>(dogRecords.size(), 7));
}

void TestSlots()
{
    const uint32_t original = game_tables::Checksum();
    const std::vector<uint8_t> before = Records();
    const auto changed = [&](const char *text) {
        Use("animations", text);
        std::vector<uint8_t> records = before;
        anim_table::ChangeSoldiers(records.data());
        if (!CHECK(g_reported.empty()))
            std::printf("  %s\n", g_reported[0].c_str());
        return records;
    };

    // Both bodies' tables, and what one of them has for itself.
    std::vector<uint8_t> records = changed("[movement.move_forward.crouching.sprint]\nfile = \"!mysprint\"\nblend = 250\nstart = \"share\"\n"
                                           "[movement_2.move_forward.crouching.sprint]\nfile = \"!other_sprint\"\n");
    const int first = MovementPlace(0, 0xBE, 1, 5), second = MovementPlace(1, 0xBE, 1, 5);
    CHECK(Differences(before, records) == std::set<int>({first, second}));
    CHECK(Movement(records, first) == S_Values({"!mysprint", 9, 250.0f, 0.0f}));
    CHECK(Movement(records, second) == S_Values({"!other_sprint", 9, 250.0f, 0.0f}));
    CHECK(game_tables::Checksum() != original);

    // The last slots of each kind.
    records = changed("[movement.lean_right_ready.lying]\nfile = \"!lean1\"\n[movement.move_back_right_ready.lying.sprint]\nblend = 1\n"
                      "[carry.launcher.throw_belt_low.lying]\nweight = 0.5\nstart = \"time_left\"\n[carry.hands.unknown_00.standing]\nfile = \"\"\n"
                      "[activities.fire_from_cover.lying]\nfile = \"0123456789012345678\"\n[activities.sign_follow.standing]\nblend = 0\n"
                      "[seat_weapons.2.unused]\nfile = \"(gun4\"\n[seat_weapons.1.lying]\nfile = \"(gun1\"\n");
    CHECK(Differences(before, records) ==
          std::set<int>({MovementPlace(0, 0xA5, 2), MovementPlace(1, 0xA5, 2), MovementPlace(0, 0xCD, 2, 5), MovementPlace(1, 0xCD, 2, 5),
                         CarryPlace(5, 0x5A, 2), CarryPlace(0, 0, 0), ActivityPlace(0x4A, 2), ActivityPlace(0, 0), SEAT_WEAPONS + 7 * 0x14,
                         SEAT_WEAPONS + 11 * 0x14}));
    CHECK(MovementPlace(1, 0xCD, 2, 5) == 2 * MOVEMENT_SIZE - 0x1C && ActivityPlace(0x4A, 2) == SEAT_WEAPONS - 0x1C);
    CHECK(Carry(records, CarryPlace(5, 0x5A, 2)).weight == 0.5f && Carry(records, CarryPlace(5, 0x5A, 2)).flags == 5 &&
          Carry(records, CarryPlace(5, 0x5A, 2)).blend == 100.0f && Carry(records, CarryPlace(0, 0, 0)).file.empty());
    CHECK(Movement(records, ActivityPlace(0x4A, 2)).file == "0123456789012345678" && NameAt(records, SEAT_WEAPONS + 11 * 0x14) == "(gun4");

    // An empty slot has anything in its other values: a file gets usual ones there.
    std::vector<uint8_t> empty(FILE_SIZE, 0xCD);
    std::memset(empty.data() + CarryPlace(3, 0x52, 0) + 4, 0, 0x14);
    std::memset(empty.data() + ActivityPlace(0x44, 0) + 8, 0, 0x14);
    Use("animations", "[carry.rifle.reload_3.standing]\nfile = \"!reload\"\n[activities.telegraph.standing]\nfile = \"!telegraph\"\nblend = 400\n");
    anim_table::ChangeSoldiers(empty.data());
    CHECK(Carry(empty, CarryPlace(3, 0x52, 0)) == S_Values({"!reload", 3, 200.0f, 1.0f}));
    CHECK(Movement(empty, ActivityPlace(0x44, 0)) == S_Values({"!telegraph", 3, 400.0f, 0.0f}));

    // Dogs.
    Use("animations", "[dogs.bark]\nfile = \"!mybark\"\n[dogs.get_up]\nblend = 70\n");
    std::vector<uint8_t> dogs(23 * anim_table::DOG_RECORD_SIZE, 1);
    anim_table::ChangeDogs(dogs.data());
    CHECK(NameAt(dogs, 0x12 * 0x18) == "!mybark" && At<int32_t>(dogs, 0x12 * 0x18 + 0x14) == 0x01010101);
    CHECK(At<int32_t>(dogs, 0x16 * 0x18 + 0x14) == 70 && dogs[0x16 * 0x18] == 1);
    CHECK(game_tables::Checksum() != original);

    // What does not say how long a move takes is each player's own, and so are the choices.
    for (const char *text : {"[movement.stand.standing]\nblend = 90\nstart = \"time_left\"\n", "[deaths]\nlying = [\"death_lying_2\"]\n",
                             "[menu_soldier]\nidle_1 = \"!other\"\n", "[fidgets]\nnext_after = [1, 2]\n"}) {
        Use("animations", text);
        CHECK(game_tables::Checksum() == original && g_reported.empty());
    }
    Use();
    CHECK(game_tables::Checksum() == original);
}

void TestMistakes()
{
    static const struct {
        const char *text, *problem;
    } MISTAKES[] = {
        {"[movement.stand]\nfile = \"!stand1\"\n", "test.toml, line 2: movement.stand.file is not known"},
        {"[movement.unknown_a6.standing]\nfile = \"!stand1\"\n", "test.toml, line 1: movement.unknown_a6 is not known"},
        {"[movement.unknown_2d.standing]\nfile = \"!stand1\"\n", "test.toml, line 1: movement.unknown_2d is not known"},
        {"[movement.\"\".standing]\nfile = \"!stand1\"\n", "test.toml, line 1: movement. is not known"},
        {"[movement.move_back.standing]\nfile = \"!stand1\"\n", "test.toml, line 2: movement.move_back.standing.file is not known"},
        {"[movement.stand.standing]\nweight = 1\n", "test.toml, line 2: movement.stand.standing.weight is not known"},
        {"[movement.stand.standing]\nfile = \"four\"\n",
         "test.toml, line 2: movement.stand.standing.file has to be a text of 5 to 19 plain characters, or an empty one"},
        {"[movement.stand.standing]\nfile = \"01234567890123456789\"\n",
         "test.toml, line 2: movement.stand.standing.file has to be a text of at most 19 plain characters"},
        {"[movement.stand.standing]\nstart = \"end\"\n",
         "test.toml, line 2: movement.stand.standing.start has to be one of these: \"beginning\", \"time_left\", \"share\""},
        {"[carry.equipment.fire.standing]\nblend = 1\n", "test.toml, line 1: carry.equipment is not known"},
        {"[carry.rifle.fire.standing]\nweight = 1.5\n", "test.toml, line 2: carry.rifle.fire.standing.weight has to be a number from 0 to 1"},
        {"[seat_weapons.3.standing]\nfile = \"(gun1\"\n", "test.toml, line 1: seat_weapons.3 is not known"},
        {"[dog_deaths]\nlying = []\n", "test.toml, line 2: dog_deaths.lying has to be one or more of these, each once: \"death_lying_1\", "
                                       "\"death_lying_2\", \"death_1\", \"death_2\", \"death_3\""},
        {"[fidgets]\nfirst_after = [5, 5]\n",
         "test.toml, line 2: fidgets.first_after has to be two whole numbers from 0 to 3600000, the second larger, as [1, 2]"},
        {"[soldiers]\nx = 1\n", "test.toml, line 1: soldiers is not known"},
    };
    const std::vector<uint8_t> before = Records();
    for (const auto &mistake : MISTAKES) {
        Use("animations", mistake.text);
        std::vector<uint8_t> records = before;
        anim_table::ChangeSoldiers(records.data());
        if (!CHECK(g_reported == Problems{mistake.problem}))
            std::printf("  %s\n", g_reported.empty() ? "(nothing said)" : g_reported[0].c_str());
        CHECK(records == before && anim_table::Get().dogDeaths.lying.list.size() == 2 && anim_table::Get().fidgets.first.least == 15500);
    }
    Use();
}

// The file made from a whole anim.sav has all of its slots that have an animation.
void TestConverted(const char *table, const char *converted)
{
    const auto read = [](const char *path) {
        std::ifstream file(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(file), {});
    };
    const std::string bytes = read(table);
    if (!CHECK(static_cast<int>(bytes.size()) == FILE_SIZE))
        return;
    const std::vector<uint8_t> original(bytes.begin(), bytes.end());
    std::vector<uint8_t> records(FILE_SIZE, 0);
    Use("animations", read(converted));
    anim_table::ChangeSoldiers(records.data());
    CHECK(g_reported.empty());
    int used = 0;
    const auto compare = [&](int from, int to, int size, auto values) {
        for (int at = from; at < to; at += size) {
            const S_Values wanted = values(original, at), got = values(records, at);
            if (wanted.file.size() < 5) {
                CHECK(got.file.empty());
            } else {
                ++used;
                CHECK(got == wanted);
            }
        }
    };
    compare(0, 2 * MOVEMENT_SIZE, 0x1C, Movement);
    compare(2 * MOVEMENT_SIZE, ACTIVITIES, 0x20, Carry);
    compare(ACTIVITIES, SEAT_WEAPONS, 0x1C, Movement);
    compare(SEAT_WEAPONS, FILE_SIZE, 0x14, [](const std::vector<uint8_t> &from, int at) { return S_Values{NameAt(from, at), 0, 0.0f, 0.0f}; });
    std::printf("%s: %d slots with an animation, each the same\n", table, used);
    Use();
}

}  // namespace

int main(int argc, char **argv)
{
    Use();
    TestOriginal();
    TestSlots();
    TestMistakes();
    if (argc == 3)
        TestConverted(argv[1], argv[2]);
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}
