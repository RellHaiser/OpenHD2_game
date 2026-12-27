// The tables of what the original has in its code (src/game/game_tables.h): that data/tables' files are the original's code,
// what a file of the game's folder changes, what a wrong one does, and what is in the checksum. The original's code is here
// as the game had it.
#include "game/game_tables.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "common/toml_file.h"
#include "game/camera_module.h"
#include "game/data_tables.h"
#include "ls3d/rw_data.h"

using namespace game_tables;

namespace {

using Problems = std::vector<std::string>;

int g_failed;
std::map<std::string, std::string> g_layers;            // Tables\OpenHD2\<name>.toml
Problems g_reported;
std::string g_airSupport;                               // Tables\airsupport.tbl ("": none)
int g_position;

#define CHECK(condition) Check((condition), #condition, __LINE__)
bool Check(bool right, const char *what, int line)
{
    if (!right) {
        ++g_failed;
        std::printf("line %d: %s\n", line, what);
    }
    return right;
}

// The tables read again, with this file in the game's folder.
void Use(const std::string &name = "", const std::string &text = "")
{
    Forget();
    g_layers.clear();
    g_reported.clear();
    g_layers[name] = text;
}

}  // namespace

// --- the game's files

toml_file::S_Value data_tables::Read(const char *name, CheckFunction check, Problems &problems)
{
    toml_file::S_Value values, over;
    std::string error;
    CHECK(toml_file::Parse(BuiltIn(name), std::string(name) + ".toml", values, error));
    check(values, problems);
    if (!CHECK(problems.empty()))
        std::printf("  %s\n", problems[0].c_str());
    CHECK(toml_file::Parse(g_layers[name], "test.toml", over, error));
    check(over, problems);
    toml_file::Merge(values, std::move(over));
    return values;
}

void data_tables::Report(const Problems &problems) { g_reported.insert(g_reported.end(), problems.begin(), problems.end()); }

int RW_DATA_CALL dtaOpen(const char *name, bool)
{
    CHECK(std::strcmp(name, "tables\\airsupport.tbl") == 0);
    g_position = 0;
    return g_airSupport.empty() ? DTA_INVALID_HANDLE : 1;
}
int RW_DATA_CALL dtaOpenWrite(const char *, int) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaSeek(int, int offset, int from)
{
    g_position = offset + (from == 0 ? 0 : from == 1 ? g_position : static_cast<int>(g_airSupport.size()));
    return g_position;
}
int RW_DATA_CALL dtaRead(int, void *data, int size)
{
    const int count = std::min(size, static_cast<int>(g_airSupport.size()) - g_position);
    std::memcpy(data, g_airSupport.data() + g_position, static_cast<size_t>(count));
    g_position += count;
    return count;
}
int RW_DATA_CALL dtaWrite(int, const void *, int) { return 0; }
bool RW_DATA_CALL dtaClose(int) { return true; }

namespace {

// --- the original's code

void TestDifficulty()
{
    for (int level = 0; level <= 5; ++level) {
        const S_Difficulty &rules = Difficulty(level);
        for (int value = 0; value <= 2000; ++value) {
            // C_Human::ApplyDifficulty
            int health = value, morale = value, skill = value;
            if (level == 1) {
                health = static_cast<int>(value * 0.7f);
                morale = static_cast<int>(value * 0.9f);
                skill = static_cast<int>(value * 0.7f);
            } else if (level == 2) {
                health = static_cast<int>(value * 0.85f);
                morale = static_cast<int>(value * 0.95f);
                skill = static_cast<int>(value * 0.85f);
            }
            if (!CHECK(static_cast<int>(value * rules.enemyHealth) == health && static_cast<int>(value * rules.enemyMorale) == morale &&
                       static_cast<int>(value * rules.enemySkills) == skill))
                break;
        }
        CHECK(rules.enemyExperts == (level == 4));
        // C_Human::Hit
        CHECK(rules.damageTaken == (level == 1 ? 0.2f : level == 2 ? 0.4f : level == 4 ? 1.2f : 1.0f));
        CHECK(rules.damageDealt == (level == 1 ? 1.2f : 1.0f) && rules.helmetHeadshots == (level != 1));
        // C_AIController::AdjustAim, C_PlayerController::ApplyRecoil and OnDamaged, C_Projectile's hit of a car
        CHECK(rules.enemySpread == (level == 1 ? 2.0f : level == 2 ? 1.5f : 1.0f));
        CHECK(rules.recoil == (level == 1 ? 0.3f : level == 2 ? 0.8f : 1.0f));
        CHECK(rules.steadyView == (level == 1) && rules.vehicleDamage == (level == 1 ? 4.0f : 1.0f));
        // C_game::CanQuickSave, C_Radar::Add, C_Team::HealMembers, the console's cheats
        CHECK(rules.saves == (level == 3 ? 3 : level == 4 ? 0 : -1));
        CHECK(rules.radar == (level != 4) && rules.healing == (level != 4) && rules.cheats == (level != 4));
    }
}

bool StartsWith(const std::string &text, const char *prefix)
{
    for (size_t i = 0; prefix[i]; ++i) {
        if (i >= text.size() || std::tolower(static_cast<unsigned char>(text[i])) != std::tolower(static_cast<unsigned char>(prefix[i])))
            return false;
    }
    return true;
}

void TestMissions()
{
    for (const std::string &name : {"", "Tutorial", "Arctic1", "arctic1_mp", "Arctic1_obj", "Arctic2", "Arctic3", "ARCTIC3_OBJ", "Arctic4_mp_zone",
                                    "Africa1", "Africa4", "africa4", "Africa4_obj", "Africa5_mp", "Norway", "Norwa", "Normandy", "Normandy2",
                                    "Burma1", "Burma2_obj", "Alps1", "Alps2", "Czech1", "Czech6_mp_zone", "Brest", "Burgundy1", "Burgundy3_mp",
                                    "Libye1", "Sicily1", "Sicily2", "Sicily3", "Ardennes1", "Ardens2_mp_zone", "Proletarskaja", "Co_Ardennes",
                                    "Co_Arctic", "Co_Africa", "Co_Brest", "Co_Burgundy1", "Co_Sicily1", "Co_Sicily2", "Co_Czech"}) {
        // C_HumanMovement's constructor
        const auto is = [&](const char *prefix) { return StartsWith(name, prefix); };
        const bool cold = is("Arcti") || is("Norwa") || is("Prole") || is("Arden") || is("Co_Ar");
        int camouflage = 0;
        if (is("Bre") || is("Co_Bre") || is("Norway") || is("Sicily1") || is("Co_Sicily1"))
            camouflage = 1;
        else if (is("Prole") || is("Bur") || is("Co_Bu") || is("Cze") || is("Sicily2") || is("Co_Sicily2"))
            camouflage = 2;
        const float light = is("Arctic1") ? 0.32f : is("Arctic3") ? 0.26f : is("Africa4") ? 1.0f : 0.0f;
        const S_MissionLook look = MissionLook(name.c_str());
        // C_Vehicle::UpdateWheelEffects: the campaign's ninth mission
        const bool wheelEffects = name != "Africa4" && name != "africa4";
        if (!CHECK(look.cold == cold && look.camouflage == camouflage && look.soldierLight == light &&
                   look.footprintLight == (light > 0.0f ? 0.45f : 1.0f) && look.wheelEffects == wheelEffects))
            std::printf("  %s\n", name.c_str());
    }
    CHECK(MissionLook(nullptr).footprintLight == 1.0f);

    Use("missions", "[missions.\"ARCTI*\"]\ncold = false\n[missions.\"arctic*\"]\ncamouflage = 2\n[missions.arctic1]\nsoldier_light = 0.5\n");
    CHECK(!MissionLook("Arctic1").cold && MissionLook("Arctic1").camouflage == 2 && MissionLook("Arctic1").soldierLight == 0.5f);
    CHECK(MissionLook("Arctic1").footprintLight == 0.45f && MissionLook("Arctic1_mp").soldierLight == 0.32f && g_reported.empty());
    Use();
}

const int MEDAL_SOLDIERS[8][10] = {
    {-1},
    {-1},
    {7, 9, 11, 16, 17, -1},
    {2, 5, 8, 12, 19, 22, -1},
    {4, 10, 23, 24, 28, 29, -1},
    {3, 6, 13, 21, 25, -1},
    {14, 15, 18, 20, -1},
    {0, 1, 26, 27, -1},
};
const char *const END_MODELS[2][8] = {
    {"f_s_tutorial", "f_s_arctic", "f_s_africa", "f_s_norway", "f_s_burma", "f_s_alps", "f_s_norman", ""},
    {"f_s_LaRochel", "f_s_libye", "f_s_sicily", "f_s_burgundy"},
};
const int END_TEXTS[2][8] = {{17760, 17750, 17751, 17752, 17753, 17754, 17755, -1}, {17756, 17757, 17758, 17759}};

void TestCampaigns()
{
    const int missions[] = {24, 9}, operations[] = {8, 4};
    for (int campaign = 0; campaign < 2; ++campaign) {
        for (int i = 0; i < missions[campaign]; ++i) {
            const S_CampaignMission &rules = CampaignMission(campaign, i);
            const bool first = campaign == 0;
            CHECK(rules.solo == (first && (i == 2 || i == 15)));            // C_Campaign::IsSoloMission
            CHECK(rules.saves == !(first && i == 0));                       // C_game::CanQuickSave
            CHECK(rules.medals == (i > 0));                                 // C_DebriefingMenu::ApplyResults
            CHECK(rules.singleMission == !(first && i == 0));               // C_MainMenu::ShowSingleMissions
            CHECK(rules.equipmentScreen == (i != 10));                      // C_Campaign::SetupSingleMission
        }
        for (int i = 0; i < operations[campaign]; ++i) {
            const S_CampaignOperation &rules = CampaignOperation(campaign, i);
            CHECK(rules.selectionScreen == (campaign == 0 && i == 0));      // C_SquadMenu::DescribeButtons
            std::vector<int> soldiers;                                      // 0x00841cb8
            for (const int *soldier = MEDAL_SOLDIERS[i]; *soldier >= 0; ++soldier)
                soldiers.push_back(*soldier);
            CHECK(rules.medalSoldiers == soldiers);
            // C_DebriefingMenu::AwardMedal
            std::vector<int> medals;
            if (campaign == 0)
                medals = i == 5 || i == 6 ? std::vector<int>{9} : i == 4 ? std::vector<int>{11} : i == 2 ? std::vector<int>{10, 3} : medals;
            CHECK(rules.medals == medals && rules.withoutMedals == (i == 2 ? std::vector<int>{4} : std::vector<int>()));
            CHECK(rules.endModel == END_MODELS[campaign][i] && rules.endText == END_TEXTS[campaign][i]);   // 0x00841670
        }
    }
    // C_OperationEndMenu::GetOperationEnd: every place of its table is itself, also one without a screen (Czechoslovakia's);
    // the first one for a custom campaign (-1) and what is past the table.
    for (int campaign = -1; campaign <= 3; ++campaign) {
        for (int i = -1; i <= 11; ++i) {
            const bool hasPlace = (campaign == 0 || campaign == 1) && i >= 0 && i < 8;
            const char *model = !hasPlace ? "f_s_tutorial" : campaign == 1 && i > 3 ? "" : END_MODELS[campaign][i];
            CHECK(OperationEnd(campaign, i).endModel == model);
        }
    }
    CHECK(OperationEnd(-1, 2).endText == 17760 && OperationEnd(0, 7).endText == -1);
    Use("campaigns", "[campaigns.0.operations.7]\nend_screen = \"f_s_a\"\n[campaigns.0.operations.9]\nend_screen = \"f_s_b\"\nend_text = 5\n"
                     "[campaigns.1.operations.0]\nend_screen = \"\"\n");
    CHECK(OperationEnd(0, 7).endModel == "f_s_a" && OperationEnd(0, 7).endText == -1 && OperationEnd(0, 9).endModel == "f_s_b");
    CHECK(OperationEnd(0, 9).endText == 5 && OperationEnd(0, 8).endModel == "f_s_tutorial" && OperationEnd(1, 0).endModel.empty());
    CHECK(g_reported.empty());
    Use();
    CHECK(!CampaignMission(-1, 2).solo && CampaignMission(2, 0).saves && CampaignOperation(5, 0).endModel.empty());
}

void Put(std::string &chunks, uint16_t id, const std::string &content)
{
    const uint32_t size = static_cast<uint32_t>(content.size()) + 6;
    chunks.append(reinterpret_cast<const char *>(&id), 2).append(reinterpret_cast<const char *>(&size), 4).append(content);
}
template <class T> std::string Bytes(T value) { return std::string(reinterpret_cast<const char *>(&value), sizeof value); }

void TestFireSupport()
{
    const S_FireSupport &support = FireSupport();
    CHECK(support.airAttack.height == 60.0f && support.airAttack.arrival == 15000 && support.airAttack.aftermath == 15000);
    for (const S_Planes &kind : support.planes)                             // S_AirSupportKind::SetDefaults
        CHECK(kind.model.empty() && kind.speed == 30.0f && kind.sound == 0 && kind.bombs == 2 && kind.damage == 1000.0f && kind.range == 10.0f);
    const S_Artillery &artillery = support.artillery;
    CHECK(artillery.height == 300.0f && artillery.arrival == 7000 && artillery.aftermath == 7000 && artillery.shells == 20);
    CHECK(artillery.gap == 650 && artillery.spread * 2.0f == 20.0f && artillery.damage == 1000.0f);
    CHECK(artillery.firstRange == 20.0f && artillery.range == 10.0f);

    // airsupport.tbl: two kinds, the second without a damage; a value before the first model.
    std::string kinds, first, second, file;
    Put(first, 2000, Bytes(99.0f));
    Put(first, 1000, "la_Junkers87");
    Put(first, 2000, Bytes(50.0f));
    Put(first, 3000, Bytes(4));
    Put(first, 4000, Bytes(6));
    Put(first, 5000, Bytes(25.0f));
    Put(first, 6000, Bytes(300.0f));
    Put(second, 1000, "la_Spitfire");
    Put(second, 2000, Bytes(70.0f));
    Put(kinds, 100, first);
    Put(kinds, 100, second);
    Put(g_airSupport, 1, kinds);
    Use("fire_support", "[planes.default]\ndamage = 500\n[planes.0]\nspeed = 60\n[planes.15]\nmodel = \"la_P38\"\n");
    const S_FireSupport &changed = FireSupport();
    const S_Planes &a = changed.planes[0], &b = changed.planes[1], &c = changed.planes[2], &d = changed.planes[15];
    CHECK(a.model == "la_Junkers87" && a.speed == 60.0f && a.sound == 4 && a.bombs == 6 && a.range == 25.0f && a.damage == 300.0f);
    CHECK(b.model == "la_Spitfire" && b.speed == 70.0f && b.sound == 0 && b.bombs == 2 && b.range == 10.0f && b.damage == 500.0f);
    CHECK(c.model.empty() && c.speed == 30.0f && c.damage == 500.0f && d.model == "la_P38" && d.range == 10.0f && g_reported.empty());
    g_airSupport.clear();

    // The last shell hits before the caller is gone.
    for (const int arrival : {0, 7000, 19000}) {
        for (const int gap : {1, 2, 650, 651, 10000}) {
            Use("fire_support", "[artillery]\nshells = 200\narrival = " + std::to_string(arrival) + "\ngap = " + std::to_string(gap) + "\n");
            const S_Artillery &many = FireSupport().artillery;
            const int last = arrival + (many.shells - 1) * (gap - 1);
            CHECK(many.shells >= 1 && last + 100 < 20000 && (many.shells == 200 || last + gap - 1 + 100 >= 20000));
            CHECK(g_reported.size() == (many.shells == 200 ? 0u : 1u));
        }
    }
    CHECK(g_reported == Problems{"fire_support.toml: artillery.shells is 1 and not 200: with this arrival and gap the others would hit "
                                 "later than 20 seconds after the call"});
    Use();
}

void TestEffects()
{
    const S_Effects &effects = Effects();
    CHECK(effects.explosions[0] == 0x2B && effects.explosions[1] == 0x30 && effects.explosions[2] == 0x31);
    CHECK(effects.rainDrop == 0x2C && effects.rainRing == 0x2D && effects.splash == 0x2D && effects.stepDust == 0x2A);
    CHECK(effects.breath == 0x11 && effects.breathMoving == 0x4C && effects.cigarette == 0x21);
    CHECK(effects.wreckFire == 0x60 && effects.wreckSmoke == 0x5F && effects.planeSmoke == 0x10);
    CHECK(effects.planeCrash == 0x67 && effects.planeCrashFire == 0x68 && effects.planeShot == 4 && effects.planeDust == 0x3B);
    CHECK(effects.flare == 23 && effects.whilePaused == (std::vector<int>{0x2C, 0x2D}));
    Use("effects", "[effects]\nwhile_paused = []\nsplash = -1\n");
    CHECK(Effects().whilePaused.empty() && Effects().splash == -1 && Effects().flare == 23);
    Use();
}

void TestCameras()
{
    const S_Camera &camera = Camera();
    CHECK(camera.lookTurn == 0.9424779f && camera.turnSpeed == 16.0f && camera.slowTurnSpeed == 6.0f);
    CHECK(camera.vehicleYaw == 0.5235988f && camera.vehiclePitch == 0.43633232f && camera.vehicleElevation == 0.5235988f);
    CHECK(camera.weaponFov == 1.1344640f && camera.shakeTime == 2000 && camera.cutsceneShake == 2.5f);
    // The views: the file's stay.
    S_CameraSettings views[CAMERA_VIEW_COUNT];
    views[3].distance = 7.0f;
    ChangeCameraViews(views, CAMERA_VIEW_COUNT);
    CHECK(views[3].distance == 7.0f && views[10].flags == 0x8B);
    Use("cameras", "[views.3]\nflags = 9\nmin_pitch = -1\n[views.10]\ndistance = 2.5\n[views.11]\n");
    ChangeCameraViews(views, CAMERA_VIEW_COUNT);
    CHECK(views[3].distance == 7.0f && views[3].flags == 9 && views[3].minPitch == -1.0f && views[10].distance == 2.5f && views[2].flags == 0x8B);
    CHECK(g_reported == Problems{"test.toml, line 6: views.11 is not known"});
    Use();
}

void TestVehicles()
{
    const S_RimSound &rim = RimSound();
    CHECK(rim.sound == "PNEU_PUNC.WAV" && rim.insideRange[0] == 6.0f && rim.insideRange[1] == 30.0f);
    CHECK(rim.insideVolume[0] == 0.3f && rim.insideVolume[1] == 0.2f);
    CHECK(rim.insidePitch[0] == 0.55f && rim.insidePitch[1] == 1.3f && rim.outsidePitch[0] == 0.55f && rim.outsidePitch[1] == 1.4f);
    CHECK(rim.startSpeed == 0.01f && rim.fullSpeed == 0.3f && rim.topSpeed == 0.6f);
}

// What counts in a network game is in the checksum, what does not is not.
void TestChecksum()
{
    Use();
    const uint32_t original = Checksum();
    CHECK(Checksum() == original);
    const auto differs = [&](const char *name, const std::string &text) {
        Use(name, text);
        const uint32_t sum = Checksum();
        CHECK(g_reported.empty());
        return sum != original;
    };
    for (const char *rule : {"enemy_health = 0.5", "enemy_morale = 0.5", "enemy_skills = 0.5", "enemy_spread = 3", "damage_taken = 0.5",
                             "damage_dealt = 0.5", "enemy_experts = true", "helmet_headshots = false", "radar = false"})
        CHECK(differs("difficulty", "[levels.3]\n" + std::string(rule) + "\n"));
    for (const char *look : {"recoil = 0", "vehicle_damage = 9", "steady_view = true", "saves = 1", "healing = false", "cheats = false", "damage_taken = 1"})
        CHECK(!differs("difficulty", "[levels.3]\n" + std::string(look) + "\n"));
    for (const char *rule : {"[air_attack]\nheight = 61", "[air_attack]\narrival = 15001", "[air_attack]\naftermath = 1", "[planes.default]\nspeed = 31",
                             "[planes.7]\ndamage = 1", "[planes.0]\nrange = 11", "[artillery]\nheight = 301", "[artillery]\narrival = 7001",
                             "[artillery]\naftermath = 1", "[artillery]\nshells = 19", "[artillery]\ngap = 649", "[artillery]\nspread = 11",
                             "[artillery]\ndamage = 1", "[artillery]\nfirst_range = 21", "[artillery]\nrange = 11"})
        CHECK(differs("fire_support", rule));
    for (const char *look : {"[planes.default]\nmodel = \"la_P38\"", "[planes.2]\nsound = 3", "[planes.2]\nbombs = 9"})
        CHECK(!differs("fire_support", look));
    CHECK(!differs("effects", "[effects]\nflare = 1\n") && !differs("cameras", "[camera]\nshake_time = 1\n"));
    Use();
}

void TestProblems()
{
    const struct {
        const char *table, *text, *problem;
    } wrong[] = {
        {"difficulty", "[levels.1]\nsaves = 1.5\n", "test.toml, line 2: levels.1.saves has to be a whole number from -1 to 1000"},
        {"difficulty", "[levels.1]\nradar = 1\n", "test.toml, line 2: levels.1.radar has to be true or false"},
        {"difficulty", "[levels.5]\n", "test.toml, line 1: levels.5 is not known"},
        {"difficulty", "[levels.0]\n", "test.toml, line 1: levels.0 is not known"},
        {"difficulty", "[level.1]\n", "test.toml, line 1: level is not known"},
        {"difficulty", "levels = 1\n", "test.toml, line 1: levels is not a table"},
        {"difficulty", "[levels.1]\nrecoil = -1\n", "test.toml, line 2: levels.1.recoil has to be a number from 0 to 100"},
        {"missions", "[missions.\"*a\"]\ncold = true\n",
         "test.toml, line 1: missions.*a has to be a folder's name, or its beginning and then a *"},
        {"missions", "[missions.Alps1]\ncamouflage = 3\n", "test.toml, line 2: missions.Alps1.camouflage has to be a whole number from 0 to 2"},
        {"campaigns", "[campaigns.x]\n", "test.toml, line 1: campaigns.x is not known"},
        {"campaigns", "[campaigns.0.mission.1]\n", "test.toml, line 1: campaigns.0.mission is not known"},
        {"campaigns", "[campaigns.0.missions.1]\nend_text = 5\n", "test.toml, line 2: campaigns.0.missions.1.end_text is not known"},
        {"campaigns", "[campaigns.0.operations.1]\nmedals = [1, -1]\n",
         "test.toml, line 2: campaigns.0.operations.1.medals has to be whole numbers from 0 to 31, as [1, 2, 3]"},
        {"fire_support", "[planes.16]\n", "test.toml, line 1: planes.16 is not known"},
        {"fire_support", "[planes.0]\nmodel = 5\n", "test.toml, line 2: planes.0.model has to be a text of at most 63 plain characters"},
        {"fire_support", "[artillery]\nshells = 0\n", "test.toml, line 2: artillery.shells has to be a whole number from 1 to 200"},
        {"effects", "[effects]\nexplosions = [1, 2]\n",
         "test.toml, line 2: effects.explosions has to be three whole numbers from -1 to 60000, as [1, 2, 3]"},
        {"cameras", "[camera]\nvehicle_yaw = \"far\"\n", "test.toml, line 2: camera.vehicle_yaw has to be a number from 0 to 180"},
        {"vehicles", "[rim_sound]\ninside_range = [1, 2, 3]\n",
         "test.toml, line 2: rim_sound.inside_range has to be two numbers from 0 to 1000, as [1, 2]"},
    };
    for (const auto &one : wrong) {
        Use(one.table, one.text);
        Difficulty(1), MissionLook("a"), CampaignMission(0, 0), FireSupport(), Effects(), Camera(), RimSound();
        if (!CHECK(g_reported == Problems{one.problem}))
            std::printf("  %s\n  not %s\n", g_reported.empty() ? "nothing" : g_reported[0].c_str(), one.problem);
    }
    // The rest of the file counts.
    Use("difficulty", "[levels.1]\nsaves = 1.5\nrecoil = 0.25\n");
    CHECK(Difficulty(1).recoil == 0.25f && Difficulty(1).saves == -1);
    Use();
}

}  // namespace

int main()
{
    Use();
    TestDifficulty();
    TestMissions();
    TestCampaigns();
    TestFireSupport();
    TestEffects();
    TestCameras();
    TestVehicles();
    TestChecksum();
    TestProblems();
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}
