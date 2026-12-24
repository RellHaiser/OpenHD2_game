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

} // namespace hud_shape
