// (1.12-improved, [Graphics] HudShape) The HUD's shape on a screen wider than 4:3.
//
// The interface's scene is laid out for a 4:3 screen: x 0..1 across, y 0..-0.75 down. The original draws it over the
// whole screen, so a wider one stretches it. With HudShape its camera sees more at the sides instead: the layout's 0..1
// is a 4:3 band in the middle, as tall as the screen, and x goes on past it to the screen's edges (Left .. Right). The
// panels at the sides move out to the edges (Side), what covers the screen is widened (Widen).
//
// The panels' size (HudSize): each scaled about its own corner of the screen (SetPanelSize), its texts by as much
// (SizeOf). What aims or covers the screen is not: the crosshair, the scopes, the maps, the pages, the command map.
//
// Taken once for each interface (C_Interface::Init .. Done), so its frames, texts and cursor always agree. Off, at 4:3 and
// on a narrower screen: Side 0, Widen 1 and the band the whole screen, everything as in the original.
#pragma once

#include "game/hud_shape_size.h"
#include "game/improved_options.h"
#include "ls3d/igraph.h"

class I3D_scene;

namespace hud_shape {

namespace detail {
inline const I3D_scene *g_scene = nullptr;      // the interface's, while its HUD keeps its shape
inline S_Shape g_shape = {0.0f, 1.0f, 0};
inline float g_size = 1.0f;
// The panels of another size than the original's.
struct S_Panel {
    const I3D_frame *frame;
    float size;
};
inline S_Panel g_panels[16];
inline int g_panelCount = 0;
} // namespace detail

inline void End()
{
    detail::g_scene = nullptr;
    detail::g_shape = {0.0f, 1.0f, 0};
    detail::g_size = 1.0f;
    detail::g_panelCount = 0;
}

inline void Begin(const I3D_scene *scene, int screenWidth, int screenHeight)
{
    End();
    if (!improved::HudShape())
        return;
    detail::g_shape = ShapeOf(screenWidth, screenHeight);
    if (detail::g_shape.width != 0)
        detail::g_scene = scene;
    detail::g_size = SizeFor(improved::HudSize(), detail::g_shape.widen, screenHeight);
}

inline bool IsOn() { return detail::g_scene != nullptr; }
// Whether `scene` is the interface's and its texts are placed in the band (C_TextBox::AttachTo).
inline bool IsBandOf(const I3D_scene *scene) { return scene && scene == detail::g_scene; }

// How far the screen goes past the layout at each side, in the layout's units; the screen's edges; its width.
inline float Side() { return detail::g_shape.side; }
inline float Left() { return -detail::g_shape.side; }
inline float Right() { return 1.0f + detail::g_shape.side; }
inline float Widen() { return detail::g_shape.widen; }

// The panels' size.
inline float Size() { return detail::g_size; }

// A panel to `size` times the original's (its place is the caller's).
inline void SetPanelSize(I3D_frame *frame, float size)
{
    detail::S_Panel *const end = detail::g_panels + detail::g_panelCount;
    detail::S_Panel *panel = detail::g_panels;
    while (panel != end && panel->frame != frame)
        ++panel;
    if (panel == end) {
        if (size == 1.0f || detail::g_panelCount == static_cast<int>(sizeof detail::g_panels / sizeof *detail::g_panels))
            return;
        ++detail::g_panelCount;
        *panel = {frame, 1.0f};
    }
    if (panel->size == size)
        return;
    const S_vector scale = frame->GetScale();
    const float change = size / panel->size;
    frame->SetScale(S_vector(scale.x * change, scale.y * change, scale.z * change));
    panel->size = size;
}

// The size of the panel `frame` is or is in (1: none).
inline float SizeOf(const I3D_frame *frame)
{
    if (detail::g_panelCount == 0)
        return 1.0f;
    for (; frame; frame = frame->GetParent()) {
        for (int i = 0; i < detail::g_panelCount; ++i) {
            if (detail::g_panels[i].frame == frame)
                return detail::g_panels[i].size;
        }
    }
    return 1.0f;
}

// The band's width and left edge in pixels.
inline int BandWidth() { return detail::g_shape.width ? detail::g_shape.width : GetIGraph()->ScrnX(); }
inline int BandLeft() { return improved::BandLeft(BandWidth(), GetIGraph()->ScrnX()); }

// The layout's x and the screen's.
inline float ToPixels(float x) { return x * static_cast<float>(BandWidth()) + static_cast<float>(BandLeft()); }
inline float FromPixels(float pixels)
{
    return (pixels - static_cast<float>(BandLeft())) / static_cast<float>(BandWidth());
}

} // namespace hud_shape
