// The vehicles' types (src/game/vehicle_types.h): that a block with a type's values is known by them and stays as it is, and what
// a file of the game's folder changes.
//
//   test_vehicle_types             made-up vehicles
//   test_vehicle_types blocks.bin  also that the vehicles of the game's missions, in this file, have the types it says and come out
//                                  as they were. For each: the number of axles (32 bits), the type's name (64 characters; empty:
//                                  none) and the block as the missions have it (vehicle_params.h), unpacked.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "game/car_tables.h"
#include "game/vehicle_params.h"
#include "game/vehicle_types.h"
#include "original_file.h"
#include "table_files.h"

using namespace vehicle_types;

// (The game puts one of its own before those of the file. The missions have the place in this list.)
std::vector<S_TyreType> g_tyreTypes = {{0, "develop", nullptr}, {42, "offroad", nullptr}, {18468, "pasy", nullptr}, {6335, "LKW offroad", nullptr}};

namespace {

bool Same(const S_VehicleParams &a, const S_VehicleParams &b) { return std::memcmp(&a, &b, sizeof a) == 0; }

bool Said(const char *part)
{
    for (const std::string &problem : g_reported) {
        if (problem.find(part) != std::string::npos)
            return true;
    }
    return false;
}

// A mission's vehicle of a built-in type. What the table leaves out has something in it.
S_VehicleParams Block(const std::string &type, int axles)
{
    S_VehicleParams params{};
    for (float &value : params.unknown6B8)
        value = 7.0f;
    std::strcpy(params.sounds1[0], "unused.wav");
    params.unknown004[16] = 100.0f;
    Put(BuiltIn(), BuiltIn().types.at(type), axles, params);
    return params;
}

S_VehicleParams Changed(S_VehicleParams params, int axles, const char *mission = "Africa5", const char *vehicle = "la_tiger_1",
                        const char *model = "LA_Tiger")
{
    S_VehicleParams standard = Block("jeep", axles);
    const std::string type = Change(params, standard, axles, mission, vehicle, model);
    CHECK(type.empty() || Table().types.count(type) == 1);
    return params;
}

void TestBuiltIn()
{
    Use();
    CHECK(BuiltIn().types.size() == 54 && BuiltIn().damage.size() == 9 && BuiltIn().sounds.size() == 35);
    CHECK(Table().types.size() == 54);
    CHECK(g_reported.empty());
    for (const auto &type : BuiltIn().types) {
        const int axles = 4;
        const S_VehicleParams block = Block(type.first, axles);
        const std::string *known = TypeOf(block, axles);
        if (!CHECK(known && *known == type.first))
            std::printf("  %s: %s\n", type.first.c_str(), known ? known->c_str() : "not known");
        CHECK(Same(Changed(block, axles), block));
    }
    for (const auto &model : BuiltIn().models)
        CHECK(!model.second.everywhere);
    const S_VehicleParams tiger = Block("tiger", 7);
    CHECK(tiger.mass == 60000.0f && tiger.unknown004[0] > 0.0f && tiger.axleTyreType[6] == tiger.axleTyreType[1]);
    CHECK(tiger.axleUnknown15C[7] == 0.0f);             // (no eighth axle)
}

void TestChanges()
{
    const S_VehicleParams tiger = Block("tiger", 7), second = Block("tiger_2", 7);
    // A value of a type, for all that have it, and for those that are like it.
    Use("vehicle_types", "[types.tiger]\nengine.power = 777\naxles.spring = [300, 200]\n");
    S_VehicleParams changed = Changed(tiger, 7);
    CHECK(g_reported.empty());
    CHECK(changed.unknown004[0] == 777.0f && changed.axleUnknown15C[0] == 300.0f && changed.axleUnknown15C[6] == 200.0f);
    CHECK(changed.mass == tiger.mass && changed.unknown6B8[0] == 7.0f && std::strcmp(changed.sounds1[0], "unused.wav") == 0);
    CHECK(Changed(second, 7).unknown004[0] == (second.unknown004[0] == tiger.unknown004[0] ? 777.0f : second.unknown004[0]));
    const S_VehicleParams jeep = Block("jeep", 2);
    CHECK(Same(Changed(jeep, 2), jeep));

    // A type of its own, for a model everywhere and for one vehicle.
    const std::string own = "[types.\"my_mod:fast\"]\nlike = \"tiger\"\nengine.power = 900\nsounds = \"my_mod:loud\"\n"
                            "[sounds.\"my_mod:loud\"]\nlike = \"tiger\"\nrange = [10, 300]\n"
                            "pull.5 = { sound = \"mine.wav\", pitch = [0.6, 1.5] }\n";
    Use("vehicle_types", own + "[models.La_Tiger]\ntype = \"my_mod:fast\"\n");
    CHECK(Same(Changed(tiger, 7), tiger));              // (only for one that no mission has)
    CHECK(Table().models.at("la_tiger").type == "my_mod:fast");
    Use("vehicle_types", own + "[models.La_Tiger]\neverywhere = true\ntype = \"my_mod:fast\"\n");
    changed = Changed(second, 7);
    CHECK(g_reported.empty());
    CHECK(changed.unknown004[0] == 900.0f && changed.unknown11A0[3] == 300.0f && std::strcmp(changed.layers2A[4], "mine.wav") == 0);
    CHECK(changed.layers2AValues[1][4] == 1.5f);
    CHECK(Same(Changed(second, 7, "Africa5", "la_tiger_1", "la_other"), second));
    Use("vehicle_types", own + "[missions.AFRICA5.La_Tiger_1]\ntype = \"my_mod:fast\"\n");
    CHECK(Changed(tiger, 7).unknown004[0] == 900.0f);
    CHECK(Same(Changed(tiger, 7, "Africa5", "la_tiger_2"), tiger));
    CHECK(Same(Changed(tiger, 7, "Africa4"), tiger));
    // The one vehicle counts before its model.
    Use("vehicle_types", own + "[models.la_tiger]\neverywhere = true\ntype = \"my_mod:fast\"\n[missions.africa5.la_tiger_1]\ntype = \"tiger_2\"\n");
    CHECK(Changed(tiger, 7).unknown004[0] == second.unknown004[0]);

    // The gears: their number is that of the list.
    Use("vehicle_types", "[types.jeep]\ngears.forward = [20, 10]\ngears.shift_up = 90\n");
    changed = Changed(jeep, 2);
    CHECK(changed.unknown004[18] == 2.0f && changed.gearRatios[1] == 20.0f && changed.gearRatios[2] == 10.0f);
    CHECK(changed.shiftUpPercent[1] == 90.0f && changed.shiftUpPercent[2] == 90.0f);

    // A type for a vehicle with more axles than it knows: one of them is driven.
    Use("vehicle_types", "[types.jeep]\naxles.driven = [9]\n");
    changed = Changed(jeep, 2);
    CHECK(changed.axleFlag2[0] == 0 && changed.axleFlag2[1] == 1);
}

void TestHeadlights()
{
    Use();
    const S_Headlights &standard = HeadlightsOf("tiger");
    // (As the original's code has it: 0.5 for all of its colours, 12 m to each side, 40 m ahead.)
    CHECK(standard.beam.power == 0.5f && standard.beam.color[2] == 1.0f && standard.beam.width == 24.0f && standard.beam.reach == 40.0f);
    CHECK(standard.light.power == 1.3f && standard.light.color[0] == 0.769f && standard.light.reach == 60.0f && standard.light.fade == 0.03f);
    CHECK(standard.glow.color[0] == 1.0f && &HeadlightsOf("") == &standard && &HeadlightsOf("none_such") == &standard);

    // One of its own, for a type and those that are like it.
    const std::string yellow = "[headlights.\"my_mod:yellow\"]\nbeam = { color = [1, 0.8, 0.3], power = 0.9 }\nlight.reach = 80\n";
    Use("vehicle_types", yellow + "[types.tiger]\nheadlights = \"my_mod:yellow\"\n[types.\"my_mod:fast\"]\nlike = \"tiger\"\n");
    const S_Headlights &own = HeadlightsOf("my_mod:fast");
    CHECK(g_reported.empty() && &own == &HeadlightsOf("tiger"));
    CHECK(own.beam.color[1] == 0.8f && own.beam.power == 0.9f && own.beam.reach == 40.0f && own.light.reach == 80.0f && own.light.power == 1.3f);
    CHECK(HeadlightsOf("jeep").beam.power == 0.5f && HeadlightsOf("").beam.power == 0.5f);
    // For all: those without a type too.
    Use("vehicle_types", "[headlights.standard]\nglow.color = [1, 0, 0]\n");
    CHECK(HeadlightsOf("").glow.color[1] == 0.0f && HeadlightsOf("jeep").glow.color[1] == 0.0f);

    Use("vehicle_types", "[types.tiger]\nheadlights = \"none_such\"\n[headlights.standard]\nbeam = { power = 2, colour = [1, 1, 1] }\nlamp = 1\n");
    CHECK(HeadlightsOf("tiger").beam.power == 0.5f);
    CHECK(Said("types.tiger.headlights") && Said("headlights.standard.beam.power") && Said("headlights.standard.beam.colour") &&
          Said("headlights.standard.lamp"));
}

void TestUnknownBlocks()
{
    S_VehicleParams other = Block("tiger", 7);
    other.mass = 61234.0f;
    std::strcpy(other.sounds1[1], "own.wav");
    // (Garbage, as the old blocks of some missions.)
    S_VehicleParams garbage;
    std::memset(&garbage, 0xCD, sizeof garbage);
    Use("vehicle_types", "[types.tiger]\nengine.power = 777\n");
    CHECK(TypeOf(other, 7) == nullptr && Same(Changed(other, 7), other));
    CHECK(TypeOf(garbage, 7) == nullptr && Same(Changed(garbage, 7), garbage));
    Use("vehicle_types", "[models.la_tiger]\neverywhere = true\n");
    const S_VehicleParams changed = Changed(garbage, 7);
    CHECK(changed.mass == 60000.0f && std::strcmp(changed.sounds1[0], "unused.wav") == 0 && changed.unknown6B8[1] == 7.0f);
    CHECK(Changed(other, 7).mass == 60000.0f);
}

void TestWrong()
{
    Use("vehicle_types", "[types.tiger]\nmass = \"heavy\"\nengine.pover = 3\nwings.span = 4\naxles.spring = []\n");
    CHECK(Table().types.at("tiger").body.mass == 60000.0f);
    CHECK(g_reported.size() == 4 && Said("types.tiger.mass") && Said("types.tiger.engine.pover") && Said("types.tiger.wings") &&
          Said("types.tiger.axles.spring"));

    Use("vehicle_types", "[types.a]\nlike = \"b\"\n[types.b]\nlike = \"a\"\n[types.c]\nlike = \"nobody\"\nsounds = \"none_such\"\n"
                         "[models.x]\ntype = \"nothing\"\n[missions.m.v]\ntype = \"nothing\"\n");
    Table();
    CHECK(Said("circle") && Said("\"nobody\" is not there") && Said("\"none_such\" is not there") && Said("models.x.type") &&
          Said("missions.m.v.type"));
    CHECK(Table().models.count("x") == 0 && Table().missions.empty());

    // Values that do not go together, which would stop the vehicle's setup half way.
    Use("vehicle_types", "[types.jeep]\nengine.idle_revs = 5000\nengine.limit_revs = 2000\nsteering.split = 50\nsteering.angle = 20\n"
                         "axles.squeal_from = 80\naxles.squeal_to = 20\nair.drag = [5, 1]\n");
    const S_Type &jeep = Table().types.at("jeep");
    const S_Engine &e = jeep.engine;
    CHECK(e.idleRevs < e.torqueRevs[0] && e.torqueRevs[0] <= e.torqueRevs[1] && e.torqueRevs[1] < e.powerRevs && e.powerRevs < e.limitRevs);
    CHECK(jeep.gears.clutchRevs[1] <= e.powerRevs && jeep.steering.split <= jeep.steering.angle);
    CHECK(jeep.axles.squealFrom[0] <= jeep.axles.squealTo[0] && jeep.air.drag[0] <= 1.331f);
    CHECK(Said("engine.torque_revs") && Said("steering.split") && Said("squeal_to") && Said("air"));

    Use("vehicle_types", "[sounds.tiger]\npull.6 = { sound = \"a.wav\" }\nstart = \"a_name_that_is_too_long.wav\"\npull.1 = { pitch = [1.5, 0.6] }\n");
    Table();
    CHECK(Said("sounds.tiger.pull.6") && Said("sounds.tiger.start") && Said("sounds.tiger.pull.1.pitch"));
}

void TestChecksum()
{
    const auto sum = [](const std::string &text) {
        Use("vehicle_types", text);
        return game_tables::Checksum();
    };
    const uint32_t none = sum("");
    CHECK(sum("[types.tiger]\nmass = 50000\n") != none);
    CHECK(sum("[damage.standard]\nroof = { health = 5 }\n") != none);
    CHECK(sum("[models.la_tiger]\neverywhere = true\n") != none);
    CHECK(sum("[missions.africa5.la_tiger_1]\ntype = \"jeep\"\n") != none);
    CHECK(sum("[sounds.tiger]\nrange = [1, 500]\n") != none);
    // What is only seen and heard.
    CHECK(sum("[types.tiger]\nexhaust.effect = 0\nsteering.wheel = 5\n") == none);
    CHECK(sum("[sounds.tiger]\nstart = \"other.wav\"\n") == none);
    CHECK(sum("[models.la_tiger]\ntype = \"jeep\"\n") == none);
    CHECK(sum("[headlights.red]\nbeam.color = [1, 0, 0]\n[types.tiger]\nheadlights = \"red\"\n") == none);
}

void TestMissions(const char *path)
{
    Use();
    std::FILE *file = std::fopen(path, "rb");
    if (!CHECK(file != nullptr))
        return;
    int count = 0, unknown = 0;
    for (;; ++count) {
        int32_t axles = 0;
        char name[64];
        std::vector<uint8_t> blob(VEHICLE_PARAMS_BLOB_SIZE);
        if (std::fread(&axles, sizeof axles, 1, file) != 1)
            break;
        if (!CHECK(std::fread(name, sizeof name, 1, file) == 1 && std::fread(blob.data(), blob.size(), 1, file) == 1))
            break;
        S_VehicleParams params{};
        ReadVehicleParams(blob.data(), params, false);
        // (As the only one: no other type has these values.)
        int types = 0;
        for (const auto &type : BuiltIn().types) {
            S_VehicleParams put;
            std::memcpy(&put, &params, sizeof put);
            Put(BuiltIn(), type.second, axles, put);
            types += Same(put, params);
        }
        const std::string *type = TypeOf(params, axles);
        if (!CHECK((type ? *type : std::string()) == name && types == (type ? 1 : 0)))
            std::printf("  vehicle %d: %s, not %s (%d)\n", count, type ? type->c_str() : "none", name, types);
        CHECK(Same(Changed(params, axles), params));
        unknown += type == nullptr;
    }
    std::fclose(file);
    std::printf("%d vehicles, %d without a type\n", count, unknown);
}

}  // namespace

int main(int argc, char **argv)
{
    TestBuiltIn();
    TestChanges();
    TestHeadlights();
    TestUnknownBlocks();
    TestWrong();
    TestChecksum();
    if (argc > 1)
        TestMissions(argv[1]);
    if (g_failed)
        std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
