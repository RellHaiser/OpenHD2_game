// The belt in a drum (src/game/belt_drum.h): the rounds along their way, and the drum that a reload changes.
#include <cmath>
#include <cstdio>

#include "game/belt_drum.h"

namespace {

int g_failures = 0;

void Check(bool ok, const char *what)
{
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s\n", what);
    }
}

bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

S_DrumWay Way()
{
    // 4 cm out of the gun to the opening, then 6 cm down.
    S_DrumWay way;
    way.points = {S_vector(0.0f, 0.0f, 0.0f), S_vector(-0.02f, 0.0f, 0.0f), S_vector(-0.04f, 0.0f, 0.0f), S_vector(-0.04f, -0.06f, 0.0f)};
    way.opening = 2;
    return way;
}

} // namespace

int main()
{
    const S_DrumWay way = Way();
    std::vector<S_BeltRound> rounds;
    Check(Near(way.GetLength(way.opening), 0.04f) && Near(way.GetLength(3), 0.10f), "the way's length");

    way.GetRounds(rounds, 0.01f, 0.0f, 0, 50, true);
    Check(rounds.size() == 11, "as many as the way has room for");
    Check(rounds.size() == 11 && Near(rounds[0].at.x, 0.0f) && Near(rounds[3].at.x, -0.03f) && Near(rounds[7].at.x, -0.04f) && Near(rounds[7].at.y, -0.03f),
          "a pitch apart along it");
    Check(rounds.size() == 11 && Near(rounds[1].out.x, -1.0f) && Near(rounds[8].out.y, -1.0f) && Near(rounds[8].ahead.z, 1.0f), "and turned with it");
    float apart = 0.0f;
    for (std::size_t i = 1; i < rounds.size(); ++i)
        apart = std::max(apart, (rounds[i].at - rounds[i - 1].at).Magnitude());
    Check(apart < 0.0101f, "none farther from the next than that");

    way.GetRounds(rounds, 0.01f, 0.0f, 0, 50, false);
    Check(rounds.size() == 7 && Near(rounds[0].at.x, -0.04f) && Near(rounds[0].at.y, 0.0f), "off the gun only those in the drum");

    way.GetRounds(rounds, 0.01f, 20.5f, 21, 50, true);
    Check(!rounds.empty() && Near(rounds[0].at.x, -0.005f), "half a round on after half the time of a shot");
    way.GetRounds(rounds, 0.01f, 47.0f, 47, 50, true);
    Check(rounds.size() == 3, "the last three");
    way.GetRounds(rounds, 0.01f, 47.0f, 47, 50, false);
    Check(rounds.empty(), "which are all in the gun: the drum is empty");
    way.GetRounds(rounds, 0.01f, 50.0f, 50, 50, true);
    Check(rounds.empty(), "none when all are fired");
    S_DrumWay().GetRounds(rounds, 0.01f, 0.0f, 0, 50, true);
    Check(rounds.empty(), "nor without a way");

    // A reload with 12 rounds left: the weapon has 50 from its start.
    C_DrumChange change;
    change.Update(12, false, 0.3f);
    Check(change.GetLeft() == 12 && change.IsAtGun(), "no reload: at the gun, wherever the first frame has it");
    change.Update(50, true, 0.0f);
    Check(change.GetLeft() == 12 && change.IsAtGun(), "the old drum is still at the gun");
    change.Update(50, true, 0.02f);
    Check(change.GetLeft() == 12 && !change.IsAtGun(), "it comes off with its rounds");
    change.Update(50, true, 0.019f);
    change.Update(50, true, 0.005f);
    Check(change.GetLeft() == 12, "and is not a new one for being shaken");
    for (const float away : {0.1f, 0.3f, 0.57f, 0.57f, 0.565f})
        change.Update(50, true, away);
    Check(change.GetLeft() == 12, "nor while it is out of sight");
    change.Update(50, true, 0.5f);
    Check(change.GetLeft() == 50 && !change.IsAtGun(), "what comes back is the new one");
    change.Update(50, true, 0.001f);
    Check(change.GetLeft() == 50 && change.IsAtGun(), "and it is hooked in");
    change.Update(50, false, 0.0f);
    change.Update(49, false, 0.0f);
    Check(change.GetLeft() == 49, "it is fired from");
    change.Update(50, true, 0.0f);
    Check(change.GetLeft() == 49, "and the next reload begins with the old one again");

    std::printf("test_belt_drum: %d failed\n", g_failures);
    return g_failures != 0;
}
