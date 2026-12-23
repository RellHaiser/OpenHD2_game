// Unit test of the moving textures' speed and place (src/i3d/tex_scroll.h; "uvscroll" in a frame's user properties).
//
// Usage: test_tex_scroll.exe
#include <cmath>
#include <cstdio>
#include <initializer_list>

#include "../src/i3d/tex_scroll.h"

using ls3d::i3d::S_texScroll;
using ls3d::i3d::ScrollOffset;

namespace {

int g_failures = 0;

void Check(bool ok, const char *what)
{
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s\n", what);
    }
}

bool Is(const char *props, float u, float v)
{
    S_texScroll s;
    return s.Read(props) && s.u == u && s.v == v;
}

bool None(const char *props)
{
    S_texScroll s;
    return !s.Read(props);
}

bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

void Keys()
{
    Check(Is("uvscroll 0.04 -0.01", 0.04f, -0.01f), "both axes");
    Check(Is("uvscroll -0.2 0", -0.2f, 0.0f), "u alone");
    Check(Is("uvscroll 0 5", 0.0f, 5.0f), "v alone");
    Check(Is("uvscroll 0.25", 0.25f, 0.0f), "one number: u");
    Check(Is("matid5 uvscroll 1 2", 1.0f, 2.0f), "after another key");
    Check(Is("uvscroll 1 2 matid5", 1.0f, 2.0f), "before another key");

    Check(None(nullptr), "no properties");
    Check(None(""), "empty properties");
    Check(None("SEAT14, name13"), "other keys");
    Check(None("uvscroll"), "no number");
    Check(None("uvscroll fast"), "no number but a word");
    Check(None("uvscroll 0 0"), "no movement");
    Check(None("uvscroll nan 1"), "not a number");
    Check(None("uvscroll 1 inf"), "infinite");
}

void Places()
{
    Check(ScrollOffset(0.25f, 0) == 0.0f, "at the start");
    Check(Near(ScrollOffset(0.25f, 1000), 0.25f), "after a second");
    Check(Near(ScrollOffset(0.25f, 5000), 0.25f), "past a whole texture");
    Check(Near(ScrollOffset(-0.25f, 1000), 0.75f), "backwards");
    Check(ScrollOffset(5.0f, 200) < 1e-5f || ScrollOffset(5.0f, 200) > 1.0f - 1e-5f, "a whole texture");

    // Within the texture, and 16 ms' step the same after ten hours.
    bool inside = true, even = true;
    for (int start : {0, 36000000})
        for (int i = 0; i < 1000; ++i) {
            const float a = ScrollOffset(-0.2f, start + i * 16), b = ScrollOffset(-0.2f, start + i * 16 + 16);
            inside = inside && a >= 0.0f && a <= 1.0f;
            const float step = b - a > 0.5f ? b - a - 1.0f : b - a;
            even = even && Near(step, -0.0032f);
        }
    Check(inside, "between 0 and 1");
    Check(even, "even steps, after ten hours too");
}

}  // namespace

int main()
{
    Keys();
    Places();
    std::printf("test_tex_scroll: %s\n", g_failures ? "FAILED" : "all passed");
    return g_failures ? 1 : 0;
}
