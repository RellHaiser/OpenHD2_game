// The 1.12-compatible build (game/compat_112.h): with every option on in the settings, single player has them and a network
// game has none and says so to nobody. The options are read from a real HD2_Improved.ini, as the dedicated server's.
// MinGW; build.bat; run compat_112_test.exe ("compat_112: N checks, 0 failures").
#include <cstdint>
#include <cstdio>
#include <string>

#include "game/compat_112.h"
#include "game/host_options.h"
#include "game/improved_options.h"
#include "game/pending.h"
#include "game/profile.h"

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
                                                  host_options::DISGUISE};

bool WriteSettings(const std::string &program)
{
    const std::string path = program.substr(0, program.find_last_of("\\/") + 1) + "HD2_Improved.ini";
    std::FILE *file = std::fopen(path.c_str(), "w");
    if (!file)
        return false;
    std::fputs("[Fixes]\nSimulation=1\n[Game]\nKnifeTakedown=1\nCarryBodies=1\nCoopDisguise=1\n", file);
    return std::fclose(file) == 0;
}

void TestSettings()
{
    CHECK(improved::KnifeTakedown() && improved::CarryBodies() && improved::CoopDisguise());
}

// Asked in a network game first: the option is read once, the game's kind each time.
void TestSimulation()
{
    for (const uint32_t role : NETWORK_ROLES) {
        g_gameRole = role;
        CHECK(!improved::SimulationFixes());
        g_gameRole = GAME_ROLE_LOCAL;
        CHECK(improved::SimulationFixes());
    }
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
                    CHECK(!host_options::IsOn(option));
            }
            // An original host's rule keeps its value.
            for (const int value : {0, 1, 7, -1})
                CHECK(host_options::ReadRule(value) == value);
        }
        g_gameRole = GAME_ROLE_LOCAL;
        for (const host_options::E_HostOption option : OPTIONS)
            CHECK(host_options::IsOn(option));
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
    TestHostOptions();
    std::printf("compat_112: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
