// The size of the HUD's shape (hud_shape.h), without the engine: tools/tests/test_hud_shape.cpp takes it alone.
#pragma once

namespace hud_shape {

// The shape on a screen of that size: how far it goes past the layout at each side (in the layout's units), its width in
// layouts, the band's width in pixels (0: the whole screen).
struct S_Shape {
    float side;
    float widen;
    int width;
};

inline S_Shape ShapeOf(int screenWidth, int screenHeight)
{
    if (screenHeight <= 0 || screenWidth * 3 <= screenHeight * 4)
        return {0.0f, 1.0f, 0};
    const float widen = static_cast<float>(screenWidth) * 3.0f / (static_cast<float>(screenHeight) * 4.0f);
    return {(widen - 1.0f) * 0.5f, widen, screenHeight * 4 / 3};
}

// The panels' size (1: the original's) for HudSize's per cent on a screen `widen` layouts wide and `screenHeight` pixels
// high. No larger than leaves the lower panel's parts beside each other: six soldiers and the weapon are as wide as the
// layout. No smaller in pixels than the original's at 800 x 600: the fonts lose their thin strokes below that.
inline float SizeFor(int percent, float widen, int screenHeight)
{
    const float size = static_cast<float>(percent) / 100.0f;
    const float largest = widen > 1.0f ? widen : 1.0f;
    const float smallest = screenHeight > 600 ? 600.0f / static_cast<float>(screenHeight) : 1.0f;
    if (size > largest)
        return largest;
    return size < smallest ? smallest : size;
}

// A place `size` times as far from `corner` (a panel's, kept in its corner of the screen).
inline float FromCorner(float place, float corner, float size)
{
    return size == 1.0f ? place : corner + (place - corner) * size;
}

} // namespace hud_shape
