// (Port enhancement.) A reflection that stays where it is in the world while the camera turns: environment coordinates'
// source 1. Nothing here needs the engine (tests/test_env_world.cpp).
#pragma once

namespace ls3d::i3d {

// The texture matrix from the device's reflection vector, which is in the camera's space, to u, v from the vector's x
// and z in the world: g_texProjectXZ behind the camera's turn. `camera`: the camera's world matrix, whose first three
// rows are its axes (S_matrix, D3DMATRIX: anything with m[4][4]).
template <class Out, class Camera>
void WorldReflectionMatrix(Out &out, const Camera &camera)
{
    for (int r = 0; r < 3; ++r) {
        out.m[r][0] = 0.5f * camera.m[r][0];
        out.m[r][1] = -0.5f * camera.m[r][2];
        out.m[r][2] = out.m[r][3] = 0.0f;
    }
    out.m[3][0] = 0.5f;
    out.m[3][1] = -0.5f;
    out.m[3][2] = out.m[3][3] = 0.0f;
}

}  // namespace ls3d::i3d
