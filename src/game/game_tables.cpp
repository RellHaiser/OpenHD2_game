// OpenHD2's tables of what the original has in its code (see game_tables.h).
#include "game/game_tables.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <memory>
#include <utility>

#include "common/chunk.h"
#include "game/actors_module.h"
#include "game/camera_module.h"
#include "game/data_tables.h"
#include "game/table_check.h"
#include "game/table_fields.h"

namespace game_tables {

namespace {

using namespace table_check;
using namespace table_fields;
using toml_file::S_Entry;
using toml_file::S_Value;

// --- the keys --------------------------------------------------------------------------------------

constexpr float ALWAYS = -1.0f, NO_EFFECT = -1.0f, MANY = 60000.0f;

const Fields<S_Difficulty> &DifficultyFields()
{
    using T = S_Difficulty;
    static const Fields<T> fields = {
        Field("enemy_health", &T::enemyHealth, 0.01f, 100.0f, USE_RULE),
        Field("enemy_morale", &T::enemyMorale, 0.0f, 100.0f, USE_RULE),
        Field("enemy_skills", &T::enemySkills, 0.0f, 100.0f, USE_RULE),
        Flag("enemy_experts", &T::enemyExperts, USE_RULE),
        Field("enemy_spread", &T::enemySpread, 0.0f, 100.0f, USE_RULE),
        Field("damage_taken", &T::damageTaken, 0.0f, 100.0f, USE_RULE),
        Field("damage_dealt", &T::damageDealt, 0.0f, 100.0f, USE_RULE),
        Flag("helmet_headshots", &T::helmetHeadshots, USE_RULE),
        Flag("radar", &T::radar, USE_RULE),
        Field("recoil", &T::recoil, 0.0f, 100.0f),
        Field("vehicle_damage", &T::vehicleDamage, 0.0f, 100.0f),
        Flag("steady_view", &T::steadyView),
        Field("saves", &T::saves, ALWAYS, 1000.0f),
        Flag("healing", &T::healing),
        Flag("cheats", &T::cheats),
    };
    return fields;
}

const Fields<S_MissionLook> &MissionFields()
{
    using T = S_MissionLook;
    static const Fields<T> fields = {
        Flag("cold", &T::cold),
        Field("camouflage", &T::camouflage, 0.0f, 2.0f),
        Field("soldier_light", &T::soldierLight, 0.0f, 1.0f),
        Field("footprint_light", &T::footprintLight, 0.0f, 1.0f),
        Flag("wheel_effects", &T::wheelEffects),
    };
    return fields;
}

const Fields<S_CampaignMission> &CampaignMissionFields()
{
    using T = S_CampaignMission;
    static const Fields<T> fields = {
        Flag("solo", &T::solo),
        Flag("saves", &T::saves),
        Flag("medals", &T::medals),
        Flag("single_mission", &T::singleMission),
        Flag("equipment_screen", &T::equipmentScreen),
    };
    return fields;
}

const Fields<S_CampaignOperation> &CampaignOperationFields()
{
    using T = S_CampaignOperation;
    static const Fields<T> fields = {
        Flag("selection_screen", &T::selectionScreen),
        Field("medal_soldiers", &T::medalSoldiers, 0.0f, 999.0f),
        Field("medals", &T::medals, 0.0f, 31.0f),
        Field("without_medals", &T::withoutMedals, 0.0f, 31.0f),
        Text("end_screen", &T::endModel),
        Field("end_text", &T::endText, 0.0f, 99999999.0f),
    };
    return fields;
}

const Fields<S_AirAttack> &AirAttackFields()
{
    using T = S_AirAttack;
    static const Fields<T> fields = {
        Field("height", &T::height, 1.0f, 400.0f, USE_RULE),            // (the ground is looked for 500 m down)
        Field("arrival", &T::arrival, 1000.0f, C_ActorsModule::REMOVAL_DELAY - 1000.0f, USE_RULE),
        Field("aftermath", &T::aftermath, 0.0f, MANY, USE_RULE),
    };
    return fields;
}

const Fields<S_Planes> &PlanesFields()
{
    using T = S_Planes;
    static const Fields<T> fields = {
        Text("model", &T::model),
        Field("speed", &T::speed, 1.0f, 1000.0f, USE_RULE),
        Field("sound", &T::sound, 0.0f, 10000.0f),
        Field("bombs", &T::bombs, 0.0f, 100.0f),
        Field("damage", &T::damage, 0.0f, 1000000.0f, USE_RULE),
        Field("range", &T::range, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Artillery> &ArtilleryFields()
{
    using T = S_Artillery;
    static const Fields<T> fields = {
        Field("height", &T::height, 1.0f, 500.0f, USE_RULE),
        Field("arrival", &T::arrival, 0.0f, C_ActorsModule::REMOVAL_DELAY - 1000.0f, USE_RULE),
        Field("aftermath", &T::aftermath, 0.0f, MANY, USE_RULE),
        Field("shells", &T::shells, 1.0f, 200.0f, USE_RULE),
        Field("gap", &T::gap, 1.0f, 10000.0f, USE_RULE),
        Field("spread", &T::spread, 0.0f, 1000.0f, USE_RULE),
        Field("damage", &T::damage, 0.0f, 1000000.0f, USE_RULE),
        Field("first_range", &T::firstRange, 0.0f, 1000.0f, USE_RULE),
        Field("range", &T::range, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Effects> &EffectFields()
{
    using T = S_Effects;
    const auto effect = [](const char *key, int T::*member) { return Field(key, member, NO_EFFECT, MANY); };
    static const Fields<T> fields = {
        Field("explosions", &T::explosions, NO_EFFECT, MANY),
        effect("rain_drop", &T::rainDrop),
        effect("rain_ring", &T::rainRing),
        effect("splash", &T::splash),
        effect("step_dust", &T::stepDust),
        effect("breath", &T::breath),
        effect("breath_moving", &T::breathMoving),
        effect("cigarette", &T::cigarette),
        effect("wreck_fire", &T::wreckFire),
        effect("wreck_smoke", &T::wreckSmoke),
        effect("plane_smoke", &T::planeSmoke),
        effect("plane_crash", &T::planeCrash),
        effect("plane_crash_fire", &T::planeCrashFire),
        effect("plane_shot", &T::planeShot),
        effect("plane_dust", &T::planeDust),
        effect("flare", &T::flare),
        Field("while_paused", &T::whilePaused, 0.0f, MANY),
    };
    return fields;
}

const Fields<S_Camera> &CameraFields()
{
    using T = S_Camera;
    static const Fields<T> fields = {
        Field("look_turn", &T::lookTurn, 0.0f, 100.0f),
        Field("turn_speed", &T::turnSpeed, 0.1f, 1000.0f),
        Field("slow_turn_speed", &T::slowTurnSpeed, 0.1f, 1000.0f),
        Field("vehicle_yaw", &T::vehicleYaw, 0.0f, 180.0f),
        Field("vehicle_pitch", &T::vehiclePitch, 0.0f, 90.0f),
        Field("vehicle_elevation", &T::vehicleElevation, 0.0f, 89.0f),
        Field("weapon_fov", &T::weaponFov, 10.0f, 150.0f),
        Field("shake_time", &T::shakeTime, 0.0f, MANY),
        Field("cutscene_shake", &T::cutsceneShake, 0.0f, 100.0f),
    };
    return fields;
}

// (gamecam.set's records.)
const Fields<S_CameraSettings> &CameraViewFields()
{
    using T = S_CameraSettings;
    static const Fields<T> fields = {
        Field("distance", &T::distance, -1000.0f, 1000.0f),
        Field("unknown_04", &T::unknown04, -1000.0f, 1000.0f),
        Field("unknown_08", &T::unknown08, -1000.0f, 1000.0f),
        Field("radius", &T::radius, 0.0f, 1000.0f),
        Field("flags", &T::flags, 0.0f, 65535.0f),
        Field("max_pitch", &T::maxPitch, -4.0f, 4.0f),
        Field("min_pitch", &T::minPitch, -4.0f, 4.0f),
        Field("speed", &T::speed, 0.0f, 1000.0f),
    };
    return fields;
}

const Fields<S_RimSound> &RimSoundFields()
{
    using T = S_RimSound;
    static const Fields<T> fields = {
        Text("sound", &T::sound),
        Field("inside_range", &T::insideRange, 0.0f, 1000.0f),
        Field("inside_volume", &T::insideVolume, 0.0f, 1.0f),
        Field("inside_pitch", &T::insidePitch, 0.01f, 10.0f),
        Field("outside_pitch", &T::outsidePitch, 0.01f, 10.0f),
        // (The start's speed below the others.)
        Field("start_speed", &T::startSpeed, 0.0f, 0.1f),
        Field("full_speed", &T::fullSpeed, 0.11f, 10.0f),
        Field("top_speed", &T::topSpeed, 0.11f, 10.0f),
    };
    return fields;
}

// --- the files' checks -----------------------------------------------------------------------------

// The file's tables: `check(table, name)` for those it knows, which says what is wrong; false for others.
template <class F> void CheckTables(S_Value &layer, Problems &problems, F check)
{
    Keep(layer, [&](const std::string &key, S_Value &value) {
        if (check(key, value))
            return value.kind == toml_file::TABLE;
        Say(problems, value, key, "is not known");
        return false;
    });
}

// A table of numbered ones, from `first` up to `limit`, each with `fields`.
template <class T>
void CheckNumbered(S_Value &table, const std::string &name, int first, int limit, const Fields<T> &fields, Problems &problems)
{
    if (!IsTable(table, name, problems))
        return;
    Keep(table, [&](const std::string &key, S_Value &value) {
        if (EntryNumber(key, limit) >= first)
            return Check(value, name + "." + key, fields, problems);
        Say(problems, value, name + "." + key, "is not known");
        return false;
    });
}

constexpr int LEVELS = 4, CAMPAIGNS = 100, CAMPAIGN_ENTRIES = 1000;
const char *const EVERY_KIND = "default";

void CheckDifficulty(S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        if (key != "levels")
            return false;
        CheckNumbered(table, key, 1, LEVELS + 1, DifficultyFields(), problems);
        return true;
    });
}

std::string Lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

// (The folders in small letters from here on: two layers may write one differently.)
void CheckMissions(S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        if (key != "missions")
            return false;
        if (!IsTable(table, key, problems))
            return true;
        Keep(table, [&](const std::string &folder, S_Value &value) {
            const std::string name = key + "." + folder;
            if (!folder.empty() && folder.find('*') >= folder.size() - 1)
                return Check(value, name, MissionFields(), problems);
            Say(problems, value, name, "has to be a folder's name, or its beginning and then a *");
            return false;
        });
        S_Value lower;
        for (S_Entry &entry : table.entries) {
            S_Value one;
            one.entries.push_back({Lower(entry.key), std::move(entry.value)});
            toml_file::Merge(lower, std::move(one));
        }
        table.entries = std::move(lower.entries);
        return true;
    });
}

void CheckCampaigns(S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        if (key != "campaigns")
            return false;
        if (!IsTable(table, key, problems))
            return true;
        Keep(table, [&](const std::string &number, S_Value &campaign) {
            const std::string name = key + "." + number;
            if (EntryNumber(number, CAMPAIGNS) < 0) {
                Say(problems, campaign, name, "is not known");
                return false;
            }
            if (!IsTable(campaign, name, problems))
                return false;
            Keep(campaign, [&](const std::string &part, S_Value &value) {
                if (part == "missions")
                    CheckNumbered(value, name + "." + part, 0, CAMPAIGN_ENTRIES, CampaignMissionFields(), problems);
                else if (part == "operations")
                    CheckNumbered(value, name + "." + part, 0, CAMPAIGN_ENTRIES, CampaignOperationFields(), problems);
                else
                    Say(problems, value, name + "." + part, "is not known");
                return value.kind == toml_file::TABLE && (part == "missions" || part == "operations");
            });
            return true;
        });
        return true;
    });
}

void CheckFireSupport(S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        if (key == "air_attack") {
            Check(table, key, AirAttackFields(), problems);
        } else if (key == "artillery") {
            Check(table, key, ArtilleryFields(), problems);
        } else if (key == "planes") {
            if (!IsTable(table, key, problems))
                return true;
            Keep(table, [&](const std::string &kind, S_Value &value) {
                if (kind == EVERY_KIND || EntryNumber(kind, S_FireSupport::KINDS) >= 0)
                    return Check(value, key + "." + kind, PlanesFields(), problems);
                Say(problems, value, key + "." + kind, "is not known");
                return false;
            });
        } else {
            return false;
        }
        return true;
    });
}

void CheckEffects(S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        return key == "effects" && (Check(table, key, EffectFields(), problems), true);
    });
}

void CheckCameras(S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        if (key == "camera")
            Check(table, key, CameraFields(), problems);
        else if (key == "views")
            CheckNumbered(table, key, 0, CAMERA_VIEW_COUNT, CameraViewFields(), problems);
        else
            return false;
        return true;
    });
}

void CheckVehicles(S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        return key == "rim_sound" && (Check(table, key, RimSoundFields(), problems), true);
    });
}

// --- the tables ------------------------------------------------------------------------------------

// The entries of the numbered table `name` in `values`.
template <class T> std::map<int, T> ReadNumbered(const S_Value &values, const char *name, const Fields<T> &fields)
{
    std::map<int, T> objects;
    if (const S_Value *table = values.Find(name)) {
        for (const S_Entry &entry : table->entries)
            Apply(objects[EntryNumber(entry.key, CAMPAIGN_ENTRIES)], &entry.value, fields);
    }
    return objects;
}

struct S_CampaignTable {
    std::map<int, S_CampaignMission> missions;
    std::map<int, S_CampaignOperation> operations;
};

struct S_MissionPattern {
    std::string start;                                  // in small letters
    bool whole;                                         // the folder's whole name
    S_Value values;
};

void ReadDifficulty(std::map<int, S_Difficulty> &levels, Problems &problems)
{
    levels = ReadNumbered(data_tables::Read("difficulty", &CheckDifficulty, problems), "levels", DifficultyFields());
}

// The patterns, a longer one after a shorter one, whole names last: the later one counts.
void ReadMissions(std::vector<S_MissionPattern> &patterns, Problems &problems)
{
    S_Value values = data_tables::Read("missions", &CheckMissions, problems);
    if (S_Value *table = values.Find("missions")) {
        for (S_Entry &entry : table->entries) {
            const bool whole = entry.key.back() != '*';
            patterns.push_back({entry.key.substr(0, entry.key.size() - (whole ? 0 : 1)), whole, std::move(entry.value)});
        }
    }
    std::stable_sort(patterns.begin(), patterns.end(), [](const S_MissionPattern &a, const S_MissionPattern &b) {
        return std::make_pair(a.whole, a.start.size()) < std::make_pair(b.whole, b.start.size());
    });
}

void ReadCampaigns(std::map<int, S_CampaignTable> &campaigns, Problems &problems)
{
    const S_Value values = data_tables::Read("campaigns", &CheckCampaigns, problems);
    if (const S_Value *table = values.Find("campaigns")) {
        for (const S_Entry &entry : table->entries) {
            S_CampaignTable &campaign = campaigns[EntryNumber(entry.key, CAMPAIGNS)];
            campaign.missions = ReadNumbered(entry.value, "missions", CampaignMissionFields());
            campaign.operations = ReadNumbered(entry.value, "operations", CampaignOperationFields());
        }
    }
}

// Tables\airsupport.tbl (0x004732b0): a chunk per kind; its model (1000) starts it, the values after it are its. The
// original game has no such file. (Fix: values before the first model and kinds past 16 are skipped; the original writes
// them before and past the table.)
void ReadAirSupport(S_Planes (&planes)[S_FireSupport::KINDS])
{
    C_chunk chunk;
    uint16_t id = 0;
    if (!chunk.Open("tables\\airsupport.tbl", false) || !chunk.Descend(id))
        return;
    int index = -1;
    while (!chunk.AtEnd()) {
        if (!chunk.Descend(id))
            return;
        while (!chunk.AtEnd()) {
            uint16_t field = 0;
            if (!chunk.Descend(field))
                return;
            if (field == 1000)
                ++index;
            if (index >= 0 && index < S_FireSupport::KINDS) {
                S_Planes &kind = planes[index];
                switch (field) {
                case 1000: {
                    char model[1000];
                    chunk.ReadString(model, sizeof model);
                    kind.model = model;
                    break;
                }
                case 2000: chunk.Read(kind.speed); break;
                case 3000: chunk.Read(kind.sound); break;
                case 4000: chunk.Read(kind.bombs); break;
                case 5000: chunk.Read(kind.range); break;
                case 6000: chunk.Read(kind.damage); break;
                default: break;
                }
            }
            chunk.Ascend();
        }
        chunk.Ascend();
    }
}

void ReadFireSupport(S_FireSupport &support, Problems &problems)
{
    const S_Value values = data_tables::Read("fire_support", &CheckFireSupport, problems);
    Apply(support.airAttack, values.Find("air_attack"), AirAttackFields());
    // What is said of every kind, then airsupport.tbl, then what is said of one.
    const S_Value *planes = values.Find("planes");
    for (S_Planes &kind : support.planes)
        Apply(kind, planes ? planes->Find(EVERY_KIND) : nullptr, PlanesFields());
    ReadAirSupport(support.planes);
    for (int i = 0; planes && i < S_FireSupport::KINDS; ++i)
        Apply(support.planes[i], planes->Find(std::to_string(i)), PlanesFields());

    // A caller who leaves the game is deleted REMOVAL_DELAY later, and without him an explosion would not know his team
    // mates: the last shell has to hit before (a step of the game's, 100 ms, too).
    S_Artillery &artillery = support.artillery;
    Apply(artillery, values.Find("artillery"), ArtilleryFields());
    const int left = C_ActorsModule::REMOVAL_DELAY - 100 - artillery.arrival;
    const int most = artillery.gap > 1 ? 1 + (left - 1) / (artillery.gap - 1) : artillery.shells;
    if (artillery.shells > most) {
        problems.push_back("fire_support.toml: artillery.shells is " + std::to_string(most) + " and not " +
                           std::to_string(artillery.shells) + ": with this arrival and gap the others would hit later than " +
                           std::to_string(C_ActorsModule::REMOVAL_DELAY / 1000) + " seconds after the call");
        artillery.shells = most;
    }
}

void ReadEffects(S_Effects &effects, Problems &problems)
{
    const S_Value values = data_tables::Read("effects", &CheckEffects, problems);
    Apply(effects, values.Find("effects"), EffectFields());
}

struct S_CameraTable {
    S_Camera camera;
    S_Value values;
};

// (The original's numbers are floats of the exact angles.)
float Radians(float degrees)
{
    return static_cast<float>(static_cast<double>(degrees) * (3.14159265358979323846 / 180.0));
}

void ReadCameras(S_CameraTable &table, Problems &problems)
{
    table.values = data_tables::Read("cameras", &CheckCameras, problems);
    S_Camera &camera = table.camera;
    Apply(camera, table.values.Find("camera"), CameraFields());
    for (float S_Camera::*angle : {&S_Camera::vehicleYaw, &S_Camera::vehiclePitch, &S_Camera::vehicleElevation, &S_Camera::weaponFov})
        camera.*angle = Radians(camera.*angle);
}

void ReadVehicles(S_RimSound &rim, Problems &problems)
{
    const S_Value values = data_tables::Read("vehicles", &CheckVehicles, problems);
    Apply(rim, values.Find("rim_sound"), RimSoundFields());
}

// A table, read once.
template <class T, void (*READ)(T &, Problems &)> class C_Table {
public:
    static const T &Get()
    {
        if (!Place()) {
            auto table = std::make_unique<T>();
            Problems problems;
            READ(*table, problems);
            data_tables::Report(problems);
            Place() = std::move(table);
        }
        return *Place();
    }
    static void Forget() { Place().reset(); }

private:
    static std::unique_ptr<T> &Place()
    {
        static std::unique_ptr<T> table;
        return table;
    }
};
using DifficultyTable = C_Table<std::map<int, S_Difficulty>, &ReadDifficulty>;
using MissionTable = C_Table<std::vector<S_MissionPattern>, &ReadMissions>;
using CampaignTable = C_Table<std::map<int, S_CampaignTable>, &ReadCampaigns>;
using FireSupportTable = C_Table<S_FireSupport, &ReadFireSupport>;
using EffectTable = C_Table<S_Effects, &ReadEffects>;
using CameraTable = C_Table<S_CameraTable, &ReadCameras>;
using VehicleTable = C_Table<S_RimSound, &ReadVehicles>;

template <class T> const T &Entry(const std::map<int, T> &objects, int number)
{
    static const T NONE;
    const auto entry = objects.find(number);
    return entry == objects.end() ? NONE : entry->second;
}

}  // namespace

const S_Difficulty &Difficulty(int level) { return Entry(DifficultyTable::Get(), level); }

S_MissionLook MissionLook(const char *folder)
{
    const std::string name = Lower(folder ? folder : "");
    S_MissionLook look;
    for (const S_MissionPattern &pattern : MissionTable::Get()) {
        if (pattern.whole ? name == pattern.start : name.compare(0, pattern.start.size(), pattern.start) == 0)
            Apply(look, &pattern.values, MissionFields());
    }
    return look;
}

const S_CampaignMission &CampaignMission(int campaign, int mission)
{
    return Entry(Entry(CampaignTable::Get(), campaign).missions, mission);
}

const S_CampaignOperation &CampaignOperation(int campaign, int operation)
{
    return Entry(Entry(CampaignTable::Get(), campaign).operations, operation);
}

const S_CampaignOperation &OperationEnd(int campaign, int operation)
{
    constexpr int END_CAMPAIGNS = 2, END_OPERATIONS = 8;
    const S_CampaignOperation &own = CampaignOperation(campaign, operation);
    const bool hasPlace = campaign >= 0 && campaign < END_CAMPAIGNS && operation >= 0 && operation < END_OPERATIONS;
    return hasPlace || !own.endModel.empty() ? own : CampaignOperation(0, 0);
}

const S_FireSupport &FireSupport() { return FireSupportTable::Get(); }
const S_Effects &Effects() { return EffectTable::Get(); }
const S_Camera &Camera() { return CameraTable::Get().camera; }
const S_RimSound &RimSound() { return VehicleTable::Get(); }

void ChangeCameraViews(S_CameraSettings *views, int count)
{
    const S_Value *table = CameraTable::Get().values.Find("views");
    for (int i = 0; table && i < count; ++i)
        Apply(views[i], table->Find(std::to_string(i)), CameraViewFields());
}

uint32_t Checksum()
{
    C_Fnv sum;
    for (int level = 1; level <= LEVELS; ++level)
        AddTo(sum, Difficulty(level), DifficultyFields());
    const S_FireSupport &support = FireSupport();
    AddTo(sum, support.airAttack, AirAttackFields());
    for (const S_Planes &kind : support.planes)
        AddTo(sum, kind, PlanesFields());
    AddTo(sum, support.artillery, ArtilleryFields());
    return sum.Get();
}

void Forget()
{
    DifficultyTable::Forget();
    MissionTable::Forget();
    CampaignTable::Forget();
    FireSupportTable::Forget();
    EffectTable::Forget();
    CameraTable::Forget();
    VehicleTable::Forget();
}

}  // namespace game_tables
