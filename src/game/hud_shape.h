// (1.12-improved, [Graphics] HudShape) The HUD's shape on a screen wider than 4:3.
//
// The interface's scene is laid out for a 4:3 screen: x 0..1 across, y 0..-0.75 down. The original draws it over the
// whole screen, so a wider one stretches it. With HudShape its camera sees more at the sides instead: the layout's 0..1
// is a 4:3 band in the middle, as tall as the screen, and x goes on past it to the screen's edges (Left .. Right). The
// panels at the sides move out to the edges (Side), what covers the screen is widened (Widen).
//
// Taken once for each interface (C_Interface::Init .. Done), so its frames, texts and cursor always agree. Off, at 4:3 and
// on a narrower screen: Side 0, Widen 1 and the band the whole screen, everything as in the original.
#pragma once

#include "game/improved_options.h"
#include "ls3d/igraph.h"

class I3D_scene;

namespace hud_shape {

namespace detail {
inline const I3D_scene *g_scene = nullptr;      // the interface's, while its HUD keeps its shape
inline float g_side = 0.0f;
inline float g_widen = 1.0f;
inline int g_width = 0;                         // the band's, in pixels (0: the whole screen)
} // namespace detail

inline void End()
{
    detail::g_scene = nullptr;
    detail::g_side = 0.0f;
    detail::g_widen = 1.0f;
    detail::g_width = 0;
}

inline void Begin(const I3D_scene *scene, int screenWidth, int screenHeight)
{
    End();
    if (!improved::HudShape() || screenHeight <= 0 || screenWidth * 3 <= screenHeight * 4)
        return;
    detail::g_scene = scene;
    detail::g_widen = static_cast<float>(screenWidth) * 3.0f / (static_cast<float>(screenHeight) * 4.0f);
    detail::g_side = (detail::g_widen - 1.0f) * 0.5f;
    detail::g_width = screenHeight * 4 / 3;
}

inline bool IsOn() { return detail::g_scene != nullptr; }
// Whether `scene` is the interface's and its texts are placed in the band (C_TextBox::AttachTo).
inline bool IsBandOf(const I3D_scene *scene) { return scene && scene == detail::g_scene; }

// How far the screen goes past the layout at each side, in the layout's units; the screen's edges; its width.
inline float Side() { return detail::g_side; }
inline float Left() { return -detail::g_side; }
inline float Right() { return 1.0f + detail::g_side; }
inline float Widen() { return detail::g_widen; }

// The band's width and left edge in pixels.
inline int BandWidth() { return detail::g_width ? detail::g_width : GetIGraph()->ScrnX(); }
inline int BandLeft() { return improved::BandLeft(BandWidth(), GetIGraph()->ScrnX()); }

// The layout's x and the screen's.
inline float ToPixels(float x) { return x * static_cast<float>(BandWidth()) + static_cast<float>(BandLeft()); }
inline float FromPixels(float pixels)
{
    return (pixels - static_cast<float>(BandLeft())) / static_cast<float>(BandWidth());
}

} // namespace hud_shape
