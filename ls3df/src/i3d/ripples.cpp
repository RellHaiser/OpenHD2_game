// (Port enhancement.) The ripples' bump maps: see ripples.h.
#include "i3d/ripples.h"

#include <vector>

#include "gfx/gfx.h"
#include "i3d/material.h"
#include "i3d/render_helpers.h"
#include "igraph/igraph_state.h"

namespace ls3d::i3d {

using gfx::g_pGfx;

namespace {

// A tile for each growth and speed asked for (a map has one or two), as it was drawn last.
struct S_tile {
    float growth, speed;
    int time;
    gfx::Texture *texture;
};
std::vector<S_tile> s_tiles;

bool Fill(gfx::Texture *texture, const S_ripples &ripples, int time)
{
    S_rippleTexel texels[RIPPLE_SIZE * RIPPLE_SIZE];
    RippleTile(ripples, time, texels);
    gfx::Surface *surface;
    if (g_pGfx->GetSurfaceLevel(texture, 0, &surface) < 0)
        return false;
    D3DLOCKED_RECT locked;
    const bool ok = g_pGfx->LockRect(surface, &locked, nullptr, 0) >= 0;
    if (ok) {
        for (int y = 0; y < RIPPLE_SIZE; ++y)
            std::memcpy(static_cast<uint8_t *>(locked.pBits) + y * locked.Pitch, texels + y * RIPPLE_SIZE,
                        RIPPLE_SIZE * sizeof *texels);
        g_pGfx->UnlockRect(surface);
    }
    g_pGfx->Release(surface);
    return ok;
}

}  // namespace

gfx::Texture *RippleTexture(const S_ripples &ripples)
{
    S_tile *tile = nullptr;
    for (S_tile &t : s_tiles)
        if (t.growth == ripples.growth && t.speed == ripples.speed)
            tile = &t;
    if (tile && tile->time == g_driverTime)
        return tile->texture;
    if (!tile) {
        gfx::Texture *texture;
        if (g_pGfx->CreateTexture(RIPPLE_SIZE, RIPPLE_SIZE, 1, 0, ig::g_fmtBump, D3DPOOL_MANAGED, &texture) < 0)
            return nullptr;
        s_tiles.push_back({ripples.growth, ripples.speed, ~g_driverTime, texture});     // (any other time: not drawn yet)
        tile = &s_tiles.back();
    }
    if (!Fill(tile->texture, ripples, g_driverTime))
        return nullptr;
    tile->time = g_driverTime;
    return tile->texture;
}

void ReleaseRippleTextures()
{
    for (const S_tile &t : s_tiles)
        g_pGfx->Release(t.texture);
    s_tiles.clear();
}

}  // namespace ls3d::i3d
