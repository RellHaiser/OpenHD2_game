// The free part of an ammunition belt (game/belt_chain.h): it keeps its length, hangs by its weight, moves alike at every frame
// rate, comes to rest, runs out, and does not pass through what is in its way.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

#include "game/belt_chain.h"

namespace {

constexpr float PITCH = 0.0155f;
constexpr float DEGREE = 0.0174533f;
int g_failed;

void Check(bool ok, const char *what, double value)
{
    std::printf("%s %s: %g\n", ok ? "ok    " : "FAILED", what, value);
    g_failed += !ok;
}

// About the crouching gunner's M1919A4: the feed 30 cm above the box, which stands 20 cm to the left. The gun is turned by `side`
// and tilted by `up` (radians) about its pin.
S_BeltEnds Gun(float side, float up, float fed, int rounds, bool box = true)
{
    const auto turned = [&](S_vector p) {
        p = S_vector(p.x, p.y * std::cos(up) + p.z * std::sin(up), p.z * std::cos(up) - p.y * std::sin(up));
        return S_vector(p.x * std::cos(side) + p.z * std::sin(side), p.y, p.z * std::cos(side) - p.x * std::sin(side));
    };
    S_BeltEnds ends;
    const S_vector way[] = {{-0.006f, 0.062f, -0.046f}, {-0.046f, 0.062f, -0.046f}, {-0.058f, 0.0588f, -0.046f}};
    for (const S_vector &p : way)
        ends.way.push_back(turned(p));
    ends.ahead = turned(S_vector(0.0f, 0.0f, 1.0f));
    ends.aheads.assign(ends.way.size(), ends.ahead);
    ends.box = box;
    ends.opening = S_vector(-0.26f, -0.24f, -0.046f);
    ends.boxUp = S_vector(0.0f, 1.0f, 0.0f);
    ends.boxAhead = S_vector(0.0f, 0.0f, 1.0f);
    ends.slack = 1.05f;
    ends.fed = fed;
    ends.rounds = rounds;
    return ends;
}

// The same with the box and the legs where the model has them (OpenHD2_mod, tools/build_belts.py), from the pin.
S_BeltEnds GunWithBox(float side, float up)
{
    S_BeltEnds ends = Gun(side, up, 0.0f, 250);
    ends.opening = S_vector(-0.205f, -0.297f, -0.046f);
    ends.slack = 1.06f;
    return ends;
}

std::vector<S_BeltCapsule> Legs(float side, float up)
{
    const auto turned = [&](S_vector p) {
        p = S_vector(p.x, p.y * std::cos(up) + p.z * std::sin(up), p.z * std::cos(up) - p.y * std::sin(up));
        return S_vector(p.x * std::cos(side) + p.z * std::sin(side), p.y, p.z * std::cos(side) - p.x * std::sin(side));
    };
    return {{S_vector(-0.049f, -0.079f, -0.026f), S_vector(-0.170f, -0.344f, -0.136f), 0.020f},                 // the tripod's
            {S_vector(-0.170f, -0.229f, -0.094f), S_vector(-0.170f, -0.229f, 0.002f), 0.004f},                  // the box's edge
            {turned(S_vector(-0.010f, 0.010f, -0.140f)), turned(S_vector(-0.010f, 0.010f, 0.020f)), 0.022f}};   // the gun
}

struct S_Worst {
    float stretch = 0.0f;                               // the farthest that two neighbours are from a pitch apart, of it
    float fan = 0.0f;                                   // the largest angle between two rounds across the belt
    bool finite = true;
};

void Measure(const std::vector<S_BeltRound> &rounds, S_Worst &worst)
{
    for (std::size_t i = 0; i < rounds.size(); ++i) {
        worst.finite = worst.finite && std::fabs(rounds[i].at.Square()) < 100.0f;
        if (i == 0)
            continue;
        const S_BeltRound &a = rounds[i - 1], &b = rounds[i];
        const S_vector between = b.at - a.at;
        const float apart = between.Magnitude();
        worst.stretch = std::max(worst.stretch, std::fabs(apart / PITCH - 1.0f));
        if (apart > 0.0f)
            worst.fan = std::max(worst.fan, std::fabs((b.ahead - a.ahead).Dot(between * (1.0f / apart))));
    }
}

float Farthest(const std::vector<S_BeltRound> &a, const std::vector<S_BeltRound> &b)
{
    // (What has been drawn out of the box may differ by a round.)
    float farthest = a.size() > b.size() + 1 || b.size() > a.size() + 1 ? 1.0f : 0.0f;
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i)
        farthest = std::max(farthest, (a[i].at - b[i].at).Magnitude());
    return farthest;
}

} // namespace

int main()
{
    std::vector<S_BeltRound> rounds, others;
    C_BeltChain chain;

    // Left alone, without a box: straight down, and as long as its rounds.
    chain.Init(S_BeltShape());
    S_BeltEnds ends = Gun(0.0f, 0.0f, 0.0f, 24, false);
    chain.Reset(ends);
    for (int i = 0; i < 600; ++i)
        chain.Update(ends, 1.0f / 60.0f);
    chain.GetRounds(rounds, 0);
    S_Worst worst;
    Measure(rounds, worst);
    Check(rounds.size() == 24, "all rounds are there", static_cast<double>(rounds.size()));
    Check(worst.stretch < 0.05f, "keeps its length", worst.stretch);
    const S_vector low = rounds[23].at, mid = rounds[14].at;
    Check(std::fabs(low.x - mid.x) < 0.001f && std::fabs(low.z - mid.z) < 0.001f, "hangs straight down", low.x - mid.x);
    Check(std::fabs(mid.y - low.y - 9.0f * PITCH) < 0.002f, "at its full length", mid.y - low.y);
    Check(std::fabs(rounds[20].ahead.z) > 0.999f, "its rounds lie level", rounds[20].ahead.z);
    Check(chain.IsResting(), "comes to rest", 0);
    chain.Update(ends, 1.0f / 60.0f);
    chain.GetRounds(others, 0);
    Check(Farthest(rounds, others) == 0.0f, "and stays there", Farthest(rounds, others));

    // From a box, at every aim: turned, tilted, held for a while.
    worst = S_Worst();
    bool rested = true;
    for (const float side : {-45.0f, 0.0f, 45.0f}) {
        for (const float up : {-35.0f, 0.0f, 30.0f}) {
            chain.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
            for (int i = 1; i <= 60; ++i) {             // in a second
                const float t = static_cast<float>(i) / 60.0f;
                chain.Update(Gun(side * DEGREE * t, up * DEGREE * t, 0.0f, 250), 1.0f / 60.0f);
                chain.GetRounds(rounds, 0);
                Measure(rounds, worst);
            }
            int frames = 0;
            while (!chain.IsResting() && frames < 1200) {
                chain.Update(Gun(side * DEGREE, up * DEGREE, 0.0f, 250), 1.0f / 60.0f);
                ++frames;
            }
            rested = rested && frames < 1200;
            if (frames >= 1200)
                std::printf("  does not rest at %g, %g\n", side, up);
        }
    }
    Check(worst.finite && worst.stretch < 0.10f, "keeps its length at every aim", worst.stretch);
    Check(worst.fan < 0.10f, "does not bend to its side", worst.fan);
    Check(rested, "rests at every aim", 0);
    {
        C_GunBelt belt;
        belt.Init(S_BeltShape());
        belt.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
        // Torn from one corner to the next, it draws a good deal more.
        float out = 0.0f;
        for (int i = 0; i < 240; ++i) {
            belt.Update(Gun(i / 30 % 2 ? -0.75f : 0.75f, i / 60 % 2 ? -0.5f : 0.5f, 0.0f, 250), 1.0f / 60.0f);
            out = std::max(out, belt.GetFreeLength());
        }
        for (int i = 0; i < 900; ++i)
            belt.Update(Gun(0.0f, 0.0f, 0.0f, 250), 1.0f / 60.0f);
        const float back = belt.GetFreeLength();
        belt.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
        std::printf("       %g m hang out at most, %g in the end, %g at first\n", static_cast<double>(out), static_cast<double>(back),
                    static_cast<double>(belt.GetFreeLength()));
        Check(back < 1.15f * belt.GetFreeLength(), "what it drew out of the box goes back (times)", back / belt.GetFreeLength());
        Check(out > 1.2f * back, "(and it did draw)", out / back);
    }

    // The same movement at several frame rates: the gun turns and tilts, fires every 200 ms, or both.
    for (const int mode : {1, 2, 3}) {
        std::vector<std::vector<S_BeltRound>> reference;
        for (const int rate : {240, 30, 60, 100, 300, 1000}) {
            chain.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
            float off = 0.0f;
            std::size_t at = 0;
            for (int i = 1; i <= 2 * rate; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(rate);
                const float shot = std::max(0.0f, std::floor((t - 0.03f) / 0.2f));
                const float fed = mode & 1 ? shot + std::clamp((t - 0.03f - shot * 0.2f) / 0.08f, 0.0f, 1.0f) : 0.0f;
                const float turn = mode & 2 ? std::sin(t * 4.0f) * 20.0f * DEGREE : 0.0f;
                chain.Update(Gun(turn, 0.5f * turn, fed, 250), 1.0f / static_cast<float>(rate));
                if (i * 10 % rate != 0)                 // (ten times a second)
                    continue;
                chain.GetRounds(rounds, static_cast<int>(std::ceil(fed)));
                if (rate == 240)
                    reference.push_back(rounds);
                else
                    off = std::max(off, Farthest(rounds, reference[at]));
                ++at;
            }
            if (rate == 240)
                continue;
            const char *const what[] = {"fires", "turns", "fires and turns"};
            std::printf("       %d frames a second, it %s:\n", rate, what[mode - 1]);
            Check(off < (mode == 3 ? 0.020f : 0.010f), "the same way, but for so many m", off);
        }
    }

    // All of a belt, at 200 and at 100 ms a shot: nothing jumps, and the last rounds go up into the gun.
    for (const int delay : {200, 100}) {
        chain.ClearFloor();
        chain.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
        worst = S_Worst();
        float jump = 0.0f, swing = 0.0f;
        bool counted = true;
        float longest = 0.0f;
        const float free = chain.GetFreeLength();
        int freeFrom = 0;
        others.clear();
        int firedBefore = 0;
        for (int ms = 0; ms < 250 * delay + 500; ms += 10) {
            const int fired = std::min(250, ms / delay);
            const float fed = std::min(static_cast<float>(fired), std::max(0.0f, static_cast<float>(fired) - 1.0f + static_cast<float>(ms % delay) / 80.0f));
            const float fedNow = fired == 0 ? 0.0f : ms >= 250 * delay ? 250.0f : fed;
            chain.Update(Gun(0.0f, 0.0f, fedNow, 250), 0.010f);
            chain.GetRounds(rounds, fired);
            Measure(rounds, worst);
            longest = std::max(longest, chain.GetFreeLength() / free);
            counted = counted && static_cast<int>(rounds.size()) <= 250 - fired && (fired < 245 || static_cast<int>(rounds.size()) == 250 - fired);
            if (!chain.IsInBox() && !freeFrom)
                freeFrom = fired;
            // (The same round in two frames: `fired` of them are gone at the front.)
            for (std::size_t i = 0; i < rounds.size(); ++i) {
                const std::size_t was = i + static_cast<std::size_t>(fired - firedBefore);
                if (was < others.size())
                    jump = std::max(jump, (rounds[i].at - others[was].at).Magnitude());
            }
            if (!chain.IsInBox() && !rounds.empty())
                swing = std::max(swing, rounds.back().at.x);
            others = rounds;
            firedBefore = fired;
        }
        Check(worst.finite && worst.stretch < 0.15f, "keeps its length while firing, a shot every ms", delay);
        std::printf("       %g of a pitch at most\n", static_cast<double>(worst.stretch));
        Check(longest < 1.15f, "no more hangs out than before (times)", longest);
        Check(jump < 0.040f, "nothing jumps (m in 10 ms)", jump);
        Check(freeFrom > 200 && freeFrom < 240, "the end leaves the box after shots", freeFrom);
        Check(swing > -0.08f, "and swings below the gun", swing);
        Check(counted && rounds.empty(), "the rounds left are shown to the last", static_cast<double>(rounds.size()));
    }

    // Something in its way, and the ground.
    {
        const S_BeltCapsule leg = {S_vector(-0.17f, -0.05f, -0.3f), S_vector(-0.17f, -0.05f, 0.3f), 0.012f};
        chain.SetObstacles({leg});
        chain.SetFloor(-0.15f);
        S_BeltEnds hanging = Gun(0.0f, 0.0f, 0.0f, 30, false);
        chain.Reset(hanging);
        float inside = 0.0f, below = 0.0f;
        for (int i = 0; i < 240; ++i) {
            const float side = std::sin(static_cast<float>(i) * 0.05f) * 30.0f * DEGREE;
            hanging = Gun(side, 0.0f, 0.0f, 30, false);
            chain.Update(hanging, 1.0f / 60.0f);
            chain.GetRounds(rounds, 0);
            for (std::size_t k = 5; k < rounds.size(); ++k) {
                const S_vector &p = rounds[k].at;
                inside = std::max(inside, 0.018f - std::hypot(p.x - leg.from.x, p.y - leg.from.y));
                below = std::max(below, -0.15f + 0.006f - p.y);
            }
        }
        Check(inside < 0.003f, "goes around what is in its way (m inside)", inside);
        Check(below < 0.002f, "lies on the ground (m below)", below);
        chain.SetObstacles({});
        chain.ClearFloor();
    }

    // Beside the tripod's leg, swept through the limits of aim and back: wherever it was caught, it hangs as before in the end.
    {
        C_GunBelt belt;
        belt.Init(S_BeltShape());
        belt.SetObstacles(Legs(0.0f, 0.0f));
        belt.SetFloor(-0.392f);
        belt.Reset(GunWithBox(0.0f, 0.0f));
        const float free = belt.GetFreeLength();
        std::vector<S_BeltRound> hung, last;
        belt.GetRounds(hung, 0);
        float jump = 0.0f;
        const float corners[][2] = {{0.75f, 0.48f}, {-0.75f, 0.48f}, {-0.75f, -0.55f}, {0.75f, -0.55f}, {0.0f, 0.0f}};
        float most = 0.0f, shape = 0.0f, level = 1.0f;
        bool resting = true;
        int caught = 0;
        for (const int frames : {20, 40, 90}) {
            for (int order = 0; order < 16; ++order) {
                const float *from = corners[4];
                for (const float *to : {corners[order % 4], corners[order / 4], corners[4]}) {
                    for (int i = 1; i <= frames; ++i) {
                        const float t = static_cast<float>(i) / static_cast<float>(frames);
                        const float side = from[0] + (to[0] - from[0]) * t, up = from[1] + (to[1] - from[1]) * t;
                        belt.SetObstacles(Legs(side, up));
                        belt.Update(GunWithBox(side, up), 1.0f / 60.0f);
                    }
                    from = to;
                }
                belt.GetRounds(last, 0);
                for (int i = 0; i < 480; ++i) {
                    belt.Update(GunWithBox(0.0f, 0.0f), 1.0f / 60.0f);
                    belt.GetRounds(rounds, 0);
                    for (std::size_t k = 0; k < rounds.size() && k < last.size(); ++k)
                        jump = std::max(jump, (rounds[k].at - last[k].at).Magnitude());
                    last = rounds;
                }
                shape = std::max(shape, Farthest(rounds, hung));
                for (const S_BeltRound &round : rounds)
                    level = std::min(level, round.ahead.z);
                resting = resting && belt.IsResting();
                most = std::max(most, belt.GetFreeLength() / free);
                caught += belt.GetFreeLength() > 1.15f * free;
            }
        }
        std::printf("       still caught after %d of 48 sweeps\n", caught);
        Check(most < 1.15f, "does not stay caught on the tripod (times)", most);
        // (It may sag to its other side.)
        Check(shape < 0.08f, "hangs about as before (m off)", shape);
        Check(level > 0.6f, "and is not turned about itself", level);
        Check(resting, "and rests", 0);
        Check(jump < 0.08f, "without a jump (m in a frame)", jump);
    }

    // A long pause in one frame, and a jump of the gun.
    chain.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
    chain.Update(Gun(0.7f, 0.5f, 3.0f, 250), 1.0f);
    worst = S_Worst();
    for (int i = 0; i < 300; ++i) {
        chain.Update(Gun(0.7f, 0.5f, 3.0f, 250), 1.0f / 60.0f);
        chain.GetRounds(rounds, 3);
        if (i > 30)
            Measure(rounds, worst);
    }
    Check(worst.finite && worst.stretch < 0.25f, "holds together after a second's pause", worst.stretch);

    // A loaded game's belt, all but used up, hangs still at once.
    chain.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
    chain.Update(Gun(0.0f, 0.0f, 230.0f, 250), 1.0f / 60.0f);
    chain.GetRounds(rounds, 230);
    Check(rounds.size() == 20, "only the rounds that are left", static_cast<double>(rounds.size()));
    others = rounds;
    for (int i = 0; i < 120; ++i) {
        chain.Update(Gun(0.0f, 0.0f, 230.0f, 250), 1.0f / 60.0f);
        chain.GetRounds(rounds, 230);
    }
    Check(Farthest(rounds, others) < 0.010f, "and they hang still", Farthest(rounds, others));

    // The last rounds are all in the gun: none hangs free, but they go along with it. (Who shows them leaves out a belt that rests.)
    chain.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
    for (int i = 1; i <= 247; ++i)
        chain.Update(Gun(0.0f, 0.0f, static_cast<float>(i), 250), 1.0f / 60.0f);
    for (int i = 0; i < 120; ++i)
        chain.Update(Gun(0.0f, 0.0f, 247.0f, 250), 1.0f / 60.0f);
    chain.GetRounds(others, 247);
    Check(others.size() == 3 && chain.IsResting(), "the last rounds rest in the gun", static_cast<double>(others.size()));
    for (const int rate : {10, 60, 300, 1000}) {
        bool follows = true;
        for (int i = 1; i <= 10; ++i) {
            chain.Update(Gun(0.05f * static_cast<float>(i), 0.02f * static_cast<float>(i), 247.0f, 250), 1.0f / static_cast<float>(rate));
            follows = follows && !chain.IsResting();
        }
        Check(follows, "and do not rest while it turns, at so many frames a second", rate);
        for (int i = 0; i < 2 * rate; ++i)
            chain.Update(Gun(0.5f, 0.2f, 247.0f, 250), 1.0f / static_cast<float>(rate));
        chain.GetRounds(rounds, 247);
        Check(chain.IsResting() && Farthest(rounds, others) > 0.01f, "but have gone with it then (m)", Farthest(rounds, others));
    }

    // In a vehicle: its space goes along, and a push for what makes it faster is the same as if the gun moved off in the world.
    {
        C_BeltChain there;
        there.Init(S_BeltShape());
        there.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
        chain.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
        const S_vector still(0.0f, 0.0f, 0.0f);
        S_vector speed = still, all = still;
        float off = 0.0f, swung = 0.0f;
        chain.GetRounds(others, 0);
        const std::vector<S_BeltRound> hung = others;
        for (int i = 1; i <= 90; ++i) {
            const S_vector faster = i <= 8 ? S_vector(0.0f, 0.0f, 0.04f) : i <= 16 ? S_vector(0.0f, 0.0f, -0.04f) : still;
            speed += faster;
            all += speed * (1.0f / 60.0f);
            S_BeltEnds moved = Gun(0.0f, 0.0f, 0.0f, 250);
            for (S_vector &p : moved.way)
                p += all;
            moved.opening += all;
            there.Update(moved, 1.0f / 60.0f);
            if (i <= 16)
                chain.Push(faster);
            chain.Update(Gun(0.0f, 0.0f, 0.0f, 250), 1.0f / 60.0f);
            there.GetRounds(others, 0);
            chain.GetRounds(rounds, 0);
            for (S_BeltRound &round : others)
                round.at -= all;
            off = std::max(off, Farthest(rounds, others));
            swung = std::max(swung, Farthest(rounds, hung));
        }
        Check(swung > 0.003f, "swings when a vehicle jerks (m)", swung);
        Check(off < 0.010f, "as it does in the world (m off)", off);
        for (int i = 0; i < 900; ++i)
            chain.Update(Gun(0.0f, 0.0f, 0.0f, 250), 1.0f / 60.0f);
        chain.GetRounds(rounds, 0);
        Check(chain.IsResting(), "and rests while it drives on", 0);
    }

    // Through a guide that does not tilt with the gun: the rounds turn between the two, and leave the guide as it points them.
    {
        float turn = 0.0f, last = 1.0f;
        for (const float up : {-0.5f, 0.0f, 0.5f}) {
            S_BeltEnds guided = Gun(0.0f, up, 3.25f, 250);
            const S_vector guide[] = {{-0.20f, 0.07f, -0.02f}, {-0.23f, 0.06f, -0.02f}, {-0.24f, 0.03f, -0.02f}};
            for (const S_vector &p : guide) {
                guided.way.push_back(p);
                guided.aheads.push_back(S_vector(0.0f, 0.0f, 1.0f));
            }
            guided.ahead = guided.aheads.back();
            guided.opening = S_vector(-0.30f, -0.35f, 0.0f);
            chain.Reset(guided);
            chain.GetRounds(rounds, 3);
            for (std::size_t i = 1; i < rounds.size(); ++i)
                turn = std::max(turn, std::acos(std::min(1.0f, rounds[i].ahead.Dot(rounds[i - 1].ahead))));
            const S_vector &first = rounds.front().ahead;
            last = std::min(last, first.Dot(guided.aheads.front()));
            for (std::size_t i = 20; i < 24; ++i)
                last = std::min(last, rounds[i].ahead.z);
        }
        Check(turn < 0.10f, "turns little by little to a guide (radians a round)", turn);
        Check(last > 0.98f, "and points as each of them holds it (cosine)", last);
    }

    // What it costs (for the eye: no limit, as machines differ).
    chain.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 600; ++i)
        chain.Update(Gun(std::sin(static_cast<float>(i) * 0.05f) * 0.5f, 0.0f, static_cast<float>(i) * 0.08f, 250), 1.0f / 60.0f);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    const auto settle = std::chrono::steady_clock::now();
    chain.Reset(Gun(0.0f, 0.0f, 0.0f, 250));
    std::printf("       %.3f ms for a frame at 60 a second, %.2f ms for a new belt\n", ms / 600.0,
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - settle).count());

    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
