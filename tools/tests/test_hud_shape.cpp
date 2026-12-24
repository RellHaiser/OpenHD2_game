// The HUD's shape (game/hud_shape_size.h): untouched on a screen up to 4:3; on a wider one the layout's 0..1 is a 4:3 band in the
// middle and its edges, Side() past it, are the screen's.
#include <cmath>
#include <cstdio>

#include "game/hud_shape_size.h"
#include "game/improved_options.h"

namespace {

int g_failed;

void Check(bool ok, const char *what, int width, int height)
{
    std::printf("%s %dx%d: %s\n", ok ? "ok    " : "FAILED", width, height, what);
    g_failed += !ok;
}

bool Near(float a, float b, float by) { return std::fabs(a - b) <= by; }

} // namespace

int main()
{
    const int narrow[][2] = {{800, 600}, {1024, 768}, {1280, 1024}, {1080, 1920}, {0, 0}, {640, 0}};
    for (const auto &size : narrow) {
        const hud_shape::S_Shape shape = hud_shape::ShapeOf(size[0], size[1]);
        Check(shape.side == 0.0f && shape.widen == 1.0f && shape.width == 0, "as the original", size[0], size[1]);
    }
    const struct {
        int width, height;
        float widen;
    } wide[] = {{1280, 720, 1.33333f}, {1920, 1080, 1.33333f}, {1680, 1050, 1.2f},    {1366, 768, 1.33398f},
                {3440, 1440, 1.79167f}, {5120, 1440, 2.66667f}, {1281, 960, 1.00078f}};
    for (const auto &size : wide) {
        const hud_shape::S_Shape shape = hud_shape::ShapeOf(size.width, size.height);
        Check(Near(shape.widen, size.widen, 0.0001f) && Near(shape.side, (size.widen - 1.0f) / 2.0f, 0.0001f),
              "as wide as the screen", size.width, size.height);
        Check(shape.width == size.height * 4 / 3, "the band is 4:3", size.width, size.height);
        // The layout's edges in pixels, as ToPixels has them (the band's sides are whole pixels: up to 2 off).
        const float band = static_cast<float>(shape.width);
        const float first = static_cast<float>(improved::BandLeft(shape.width, size.width));
        Check(Near(-shape.side * band + first, 0.0f, 2.0f) &&
                  Near((1.0f + shape.side) * band + first, static_cast<float>(size.width), 2.0f),
              "the layout's edges are the screen's", size.width, size.height);
    }
    // The panels' size: what is asked for as long as the lower panel's parts fit beside each other and the texts can be
    // read.
    const struct {
        int percent, width, height;
        float size;
    } sizes[] = {{100, 1920, 1080, 1.0f}, {70, 1920, 1080, 0.7f}, {125, 1920, 1080, 1.25f}, {125, 1680, 1050, 1.2f},
                 {115, 1680, 1050, 1.15f}, {125, 1024, 768, 1.0f}, {85, 1024, 768, 0.85f}, {125, 1280, 1024, 1.0f},
                 {70, 1280, 720, 0.83333f}, {70, 1024, 768, 0.78125f}, {70, 800, 600, 1.0f}, {70, 640, 480, 1.0f}};
    for (const auto &size : sizes) {
        const float widen = hud_shape::ShapeOf(size.width, size.height).widen;
        Check(Near(hud_shape::SizeFor(size.percent, widen, size.height), size.size, 0.0001f), "the panels' size",
              size.width, size.height);
    }
    Check(hud_shape::SizeFor(100, 1.0f, 768) == 1.0f && hud_shape::FromCorner(0.3f, -0.75f, 1.0f) == 0.3f,
          "100: as without it", 1024, 768);
    Check(Near(hud_shape::FromCorner(1.1667f, 1.1667f, 0.7f), 1.1667f, 0.0001f), "a panel's corner stays", 1280, 720);
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
