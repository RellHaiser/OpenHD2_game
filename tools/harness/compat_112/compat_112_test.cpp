// The 1.12-compatible build (game/compat_112.h): with every option on in the settings, single player has them and a network
// game has none, but for climbing onto vehicles by the player's own setting, and says so to nobody. The options are
// read from a real settings file.
// MinGW; build.bat; run compat_112_test.exe ("compat_112: N checks, 0 failures").
#include <cstdint>
#include <cstdio>
#include <string>

#include "game/compat_112.h"
#include "game/host_options.h"
#include "game/improved_options.h"
#include "game/pending.h"
#include "game/profile.h"
#include "ls3d/win_types.h"

namespace {

int checks, failures;
#define CHECK(cond)                                                                 \
    do {                                                                            \
        ++checks;                                                                   \
        if (!(cond)) {                                                              \
            ++failures;                                                             \
            std::printf("FAIL %s:%d: %s\n", __func__, __LINE__, #cond);             \
        }                                                                           \
    } while (0)

bool g_cooperative;

constexpr uint32_t SEARCHING = 0x12;                    // (net/net_search.cpp's, before a session is joined)
constexpr uint32_t NETWORK_ROLES[] = {GAME_ROLE_SERVER, GAME_ROLE_CLIENT, GAME_ROLE_CLIENT_TEST,
                                      GAME_ROLE_SERVER | GAME_ROLE_CLIENT, SEARCHING};
constexpr host_options::E_HostOption OPTIONS[] = {host_options::KNIFE_TAKEDOWN, host_options::CARRY_BODIES,
                                                  host_options::DISGUISE, host_options::COMPASS,
                                                  host_options::SIMULATION_FIXES};

// The file the build reads (ls3d::platform::SettingsPath): the server and the 32-bit Windows game have no settings.ini.
#if LS3D_PORTABLE && !defined(HD2_DEDICATED)
constexpr char SETTINGS_FILE[] = "settings.ini";
#else
constexpr char SETTINGS_FILE[] = "HD2_Improved.ini";
#endif

bool WriteSettings(const std::string &program, bool climb = true)
{
    const std::string path = program.substr(0, program.find_last_of("\\/") + 1) + SETTINGS_FILE;
    std::FILE *file = std::fopen(path.c_str(), "w");
    if (!file)
        return false;
    std::fprintf(file, "[Fixes]\nSimulation=1\n[Game]\nKnifeTakedown=1\nCoopKnifeTakedown=1\nCarryBodies=1\nCoopDisguise=1\nCompass=1\n"
               "ClimbVehicles=%d\n[Graphics]\nFrameLimit=144\n", climb);
    return std::fclose(file) == 0;
}

void TestSettings()
{
    CHECK(improved::KnifeTakedown() && improved::CoopKnifeTakedown() && improved::CarryBodies() && improved::CoopDisguise() &&
          improved::Compass() && improved::ClimbVehicles());
}

// Asked in a network game first: the option is read once, the game's kind each time.
void TestSimulation()
{
    for (const uint32_t role : NETWORK_ROLES) {
        g_gameRole = role;
        CHECK(!host_options::SimulationFixes());
        // (Nor with a host of the other build, which has them on.)
        CHECK(host_options::ReadRule(0x4B00 | host_options::SIMULATION_FIXES) == 1 && !host_options::SimulationFixes());
        g_gameRole = GAME_ROLE_LOCAL;
        CHECK(host_options::SimulationFixes());
    }
}

// The chosen limit in single player, the original's in a network game. (The test is built as the server for its settings
// file, and the server's limit is its maxfreq: build.bat builds it a second time as the game for this.)
void TestFrameLimit()
{
#ifndef HD2_DEDICATED
    for (const uint32_t role : NETWORK_ROLES) {
        g_gameRole = role;
        CHECK(improved::FrameLimit() == 100);
        g_gameRole = GAME_ROLE_LOCAL;
        CHECK(improved::FrameLimit() == 144);
    }
#endif
}

void TestHostOptions()
{
    for (const bool cooperative : {false, true}) {
        g_cooperative = cooperative;
        for (const uint32_t role : NETWORK_ROLES) {
            g_gameRole = role;
            // The rule as the original sends it, whatever it is.
            for (const int value : {0, 1, 7, -1})
                CHECK(host_options::WriteRule(value, cooperative) == value);
            // A host of the other build's counts for nothing, and its mark does not stay in the rules to be sent on.
            for (int bits = 0; bits < 0x100; ++bits) {
                CHECK(host_options::ReadRule(0x4B00 | bits) == 1);
                for (const host_options::E_HostOption option : OPTIONS)
                    CHECK(!host_options::IsOn(option) && !host_options::Get(option));
            }
            // An original host's rule keeps its value.
            for (const int value : {0, 1, 7, -1})
                CHECK(host_options::ReadRule(value) == value);
        }
        g_gameRole = GAME_ROLE_LOCAL;
        for (const host_options::E_HostOption option : OPTIONS)
            CHECK(host_options::IsOn(option));
    }
    // What a console sets (this build's has no such command) is not sent either.
    for (const host_options::E_HostOption option : OPTIONS) {
        host_options::Set(option, true);
        for (const uint32_t role : NETWORK_ROLES) {
            g_gameRole = role;
            CHECK(host_options::WriteRule(1, true) == 1 && host_options::WriteRule(1, false) == 1);
            CHECK(!host_options::IsOn(option) && !host_options::Get(option) && !host_options::SimulationFixes());
        }
    }
}

// Climbing onto vehicles: the player's own setting in every game, whatever a host's mark says; nothing is sent.
void TestClimbVehicles(const std::string &program)
{
    for (const bool on : {true, false, true}) {
        CHECK(WriteSettings(program, on));
        improved::Reload();
        g_gameRole = GAME_ROLE_LOCAL;
        CHECK(host_options::IsOn(host_options::CLIMB_VEHICLES) == on);
        for (const bool cooperative : {false, true}) {
            g_cooperative = cooperative;
            for (const uint32_t role : NETWORK_ROLES) {
                g_gameRole = role;
                for (const int rule : {1, 0x4B00, 0x4B20, 0x4BFF}) {
                    CHECK(host_options::ReadRule(rule) == 1);
                    CHECK(host_options::IsOn(host_options::CLIMB_VEHICLES) == on);
                }
                CHECK(host_options::WriteRule(1, cooperative) == 1);
            }
        }
    }
}

}  // namespace

bool C_GameProfile::IsCooperativeGame() const { return g_cooperative; }

int main(int, char **argv)
{
    static_assert(HD2_COMPAT_112 == 1, "this branch builds the 1.12-compatible game unless told otherwise");
    CHECK(WriteSettings(argv[0]));
    TestSettings();
    TestSimulation();
    TestFrameLimit();
    TestHostOptions();
    TestClimbVehicles(argv[0]);
    std::printf("compat_112: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
