// Unit test of the levels of detail that cast in the detailed sun shadows (ls3df/src/i3d/shadow_levels.h; LS3DF.ini
// DetailedShadows): a model with more vertices than a caster holds casts with simpler levels, and with all its meshes.
//
// Usage: test_shadow_levels
#include <cstdio>
#include <vector>

#include "i3d/shadow_levels.h"

using namespace ls3d::i3d;

namespace {

int g_failures = 0;

void Check(bool ok, const char *what)
{
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s\n", what);
    }
}

using Mesh = std::vector<int>;              // the vertices of each level

int Level(const Mesh &m, int drawn, int steps)
{
    return ShadowLevel(drawn, static_cast<int>(m.size()), steps, [&m](int i) { return m[static_cast<size_t>(i)]; });
}

size_t Vertices(const std::vector<Mesh> &model, int steps)
{
    size_t n = 0;
    for (const Mesh &m : model)
        n += static_cast<size_t>(m[static_cast<size_t>(Level(m, 0, steps))]);
    return n;
}

void Levels()
{
    const Mesh wheel = {8366, 1800, 600, 300}, placeholder = {500, 200, 3}, gap = {900, 0, 400}, single = {700};
    Check(Level(wheel, 0, 0) == 0, "no steps: the level drawn");
    Check(Level(wheel, 0, 1) == 1 && Level(wheel, 1, 1) == 2, "a step from the level drawn");
    Check(Level(wheel, 3, 2) == 3 && Level(wheel, 0, 9) == 3, "no further than the last level");
    Check(Level(placeholder, 0, 5) == 1, "not the empty last level");
    Check(Level(placeholder, 2, 0) == 2, "the empty last level when it is the one drawn");
    Check(Level(gap, 0, 2) == 0, "not past a level that is not there");
    Check(Level(single, 0, 3) == 0, "a mesh of one level");
}

void Steps()
{
    const auto steps = [](const std::vector<Mesh> &model) {
        return ShadowSteps(9, [&model](int s) { return Vertices(model, s); });
    };
    Check(steps({{60000, 100}, {5536, 50}}) == 0, "65536 vertices fit as drawn");
    Check(steps({{60000, 100}, {5537, 50}}) == 1, "65537 do not");
    Check(steps({{144336, 70000, 33008}, {400}}) == 2, "two steps");
    Check(steps({{65000}, {65000}}) == 9, "a model that never fits");
}

}  // namespace

int main()
{
    Levels();
    Steps();
    if (g_failures)
        return 1;
    std::printf("ok\n");
    return 0;
}
