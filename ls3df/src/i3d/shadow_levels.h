// (Port) Which level of detail of a mesh casts in the detailed sun shadows (shadow.cpp; LS3DF.ini DetailedShadows).
// A caster has 16-bit indices, so all of its meshes together have at most 65536 vertices. A model with more casts with
// simpler levels than the ones drawn, the same number of steps for each mesh, instead of losing the meshes that no
// longer fit.
#pragma once

#include <cstddef>

namespace ls3d::i3d {

constexpr size_t kMaxShadowVertices = 65536;

// A level with fewer vertices is no simpler shape of the mesh but an empty one, to end its drawing with.
constexpr int kLeastShadowLevel = 16;

// The level `steps` simpler than `drawn` (or the simplest that still has a shape). `vertices(i)`: level i's vertices,
// 0 for none.
template <class Vertices>
int ShadowLevel(int drawn, int levels, int steps, Vertices vertices)
{
    int level = drawn;
    for (int i = drawn + 1; i < levels && steps > 0; ++i, --steps) {
        if (vertices(i) < kLeastShadowLevel)
            break;
        level = i;
    }
    return level;
}

// The fewest steps with which the whole model fits; `measure(steps)`: its vertices with that many. (`most`: it does
// not fit with any.)
template <class Measure>
int ShadowSteps(int most, Measure measure)
{
    int steps = 0;
    while (steps < most && measure(steps) > kMaxShadowVertices)
        ++steps;
    return steps;
}

}  // namespace ls3d::i3d
