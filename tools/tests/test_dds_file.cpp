// .dds files that take the place of the game's pictures (ls3df/src/igraph/dds_file.h): the header read and checked, the
// replacement's name and the flags of its texture. The loading itself needs a device: ls3df/tests/test_dds_textures.cpp.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "igraph/dds_file.h"
#include "igraph/itexture.h"

namespace {

using namespace ls3d;

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char *what, const std::string &got = std::string())
{
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("FAILED %s%s%s\n", what, got.empty() ? "" : ": ", got.c_str());
    }
}

constexpr uint32_t Code(const char (&c)[5])
{
    return static_cast<uint32_t>(c[0]) | static_cast<uint32_t>(c[1]) << 8 | static_cast<uint32_t>(c[2]) << 16 |
           static_cast<uint32_t>(c[3]) << 24;
}

struct S_test {
    uint32_t dds[0x20] = {};
    int64_t size = 1 << 30;
    S_test(uint32_t width, uint32_t height, int levels)     // (levels -1: no count given)
    {
        dds[0] = Code("DDS ");
        dds[1] = 124;
        dds[2] = 0x1007 | (levels >= 0 ? 0x20000 : 0);
        dds[3] = height;
        dds[4] = width;
        dds[7] = levels >= 0 ? static_cast<uint32_t>(levels) : 0;
        dds[19] = 32;
        dds[27] = 0x1000;
    }
    S_test &Four(const char (&code)[5]) { dds[20] = 4, dds[21] = Code(code); return *this; }
    S_test &Rgb(uint32_t bits, uint32_t r, uint32_t g, uint32_t b, uint32_t a)
    {
        dds[20] = 0x40 | (a ? 1 : 0), dds[22] = bits, dds[23] = r, dds[24] = g, dds[25] = b, dds[26] = a;
        return *this;
    }
    S_test &Set(int at, uint32_t value) { dds[at] = value; return *this; }
    S_test &Size(int64_t bytes) { size = bytes; return *this; }
    const char *Read(bool replacement, dds::S_file *out) const
    {
        uint8_t bytes[dds::kHeaderSize];
        std::memcpy(bytes, dds, sizeof bytes);
        return dds::ReadHeader(bytes, size, replacement, out);
    }
};

// Taken by both, with these values.
void Taken(const char *what, const S_test &t, dds::E_pixels pixels, uint32_t levels, bool swap = false, bool noAlpha = false)
{
    for (const bool replacement : {false, true}) {
        dds::S_file f;
        const char *why = t.Read(replacement, &f);
        Check(!why, what, why ? why : "");
        if (!why)
            // (Read as a material names it, 32 bits are taken as they are.)
            Check(f.pixels == pixels && f.levels == levels && f.swapRedBlue == (swap && replacement) &&
                      f.noAlpha == (noAlpha && (replacement || pixels != dds::PIXELS_BGRA)) && f.width == t.dds[4] &&
                      f.height == t.dds[3],
                  what, "other values, levels " + std::to_string(f.levels));
    }
}

// Refused in a picture's place; `named`: whether a material may name it itself, as the original.
void Refused(const char *what, const S_test &t, bool named)
{
    dds::S_file f;
    Check(t.Read(true, &f) != nullptr, what, "taken in a picture's place");
    Check((t.Read(false, &f) == nullptr) == named, what, named ? "refused by its own name" : "taken by its own name");
}

void TestHeader()
{
    Taken("BC1, all levels", S_test(256, 128, 9).Four("DXT1"), dds::PIXELS_BC1, 9);
    Taken("BC2, no count", S_test(64, 64, -1).Four("DXT3"), dds::PIXELS_BC2, 1);
    Taken("BC3, some levels", S_test(1024, 4, 3).Four("DXT5"), dds::PIXELS_BC3, 3);
    Taken("a count of 0", S_test(64, 64, 0).Four("DXT1"), dds::PIXELS_BC1, 1);
    Taken("more levels than the size has", S_test(64, 16, 40).Four("DXT1"), dds::PIXELS_BC1, 7);
    Taken("32 bits, BGRA", S_test(5, 3, -1).Rgb(32, 0xff0000, 0xff00, 0xff, 0xff000000), dds::PIXELS_BGRA, 1);
    Taken("32 bits, RGBA", S_test(8, 8, 4).Rgb(32, 0xff, 0xff00, 0xff0000, 0xff000000), dds::PIXELS_BGRA, 4, true);
    Taken("32 bits without alpha", S_test(8, 8, 1).Rgb(32, 0xff0000, 0xff00, 0xff, 0), dds::PIXELS_BGRA, 1, false, true);
    Taken("5:6:5", S_test(8, 8, 1).Rgb(16, 0xf800, 0x7e0, 0x1f, 0), dds::PIXELS_565, 1, false, true);
    Taken("5:5:5", S_test(8, 8, 1).Rgb(16, 0x7c00, 0x3e0, 0x1f, 0), dds::PIXELS_X1555, 1, false, true);
    Taken("1:5:5:5", S_test(8, 8, 1).Rgb(16, 0x7c00, 0x3e0, 0x1f, 0x8000), dds::PIXELS_1555, 1);
    Taken("4:4:4:4", S_test(8, 8, 1).Rgb(16, 0xf00, 0xf0, 0xf, 0xf000), dds::PIXELS_4444, 1);

    // Two channels, for a normal map: not as a texture that a material names itself.
    for (const char *code : {"ATI2", "BC5U"}) {
        const char four[5] = {code[0], code[1], code[2], code[3], 0};
        const S_test t = S_test(16, 8, 5).Four(four);
        dds::S_file f;
        Check(!t.Read(true, &f) && f.pixels == dds::PIXELS_BC5 && f.levels == 5, "BC5", code);
        Check(dds::LevelSize(f, 0) == 128 && dds::LevelSize(f, 4) == 16 && !dds::HasAlpha(f), "BC5's levels", code);
        Check(t.Read(false, &f) != nullptr, "BC5 named by a material", code);
        Check(S_test(6, 8, 1).Four(four).Read(true, &f) != nullptr, "BC5 with an odd width", code);
    }

    Refused("no .dds", S_test(8, 8, 1).Four("DXT1").Set(0, 0x4d42), false);
    Refused("no width", S_test(0, 8, 1).Four("DXT1"), false);
    Refused("too high", S_test(8, 0x10000, 1).Four("DXT1"), false);
    Refused("BC7", S_test(8, 8, 1).Four("DX10"), false);
    Refused("24 bits", S_test(8, 8, 1).Rgb(24, 0xff0000, 0xff00, 0xff, 0), false);
    Refused("16 bits, another alpha", S_test(8, 8, 1).Rgb(16, 0xf000, 0xf00, 0xf0, 0xf), false);
    Refused("a luminance", S_test(8, 8, 1).Set(20, 0x20000).Set(22, 8), false);
    Refused("BC1 with an odd width", S_test(6, 8, 1).Four("DXT1"), true);
    Refused("BC3 with an odd height", S_test(8, 2, 1).Four("DXT5"), true);
    Refused("a cube map", S_test(8, 8, 1).Four("DXT1").Set(28, 0xfe00), true);
    Refused("a volume", S_test(8, 8, 1).Four("DXT1").Set(28, 0x200000), true);
    Refused("a header of another size", S_test(8, 8, 1).Four("DXT1").Set(1, 100), true);
    Refused("32 bits, another order", S_test(8, 8, 1).Rgb(32, 0xff000000, 0xff0000, 0xff00, 0xff), true);
    Refused("5:6:5, red and blue the other way", S_test(8, 8, 1).Rgb(16, 0x1f, 0x7e0, 0xf800, 0), true);
    Refused("5:5:5, red and blue the other way", S_test(8, 8, 1).Rgb(16, 0x1f, 0x3e0, 0x7c00, 0), true);
    Refused("1:5:5:5, red and blue the other way", S_test(8, 8, 1).Rgb(16, 0x1f, 0x3e0, 0x7c00, 0x8000), true);
    Refused("4:4:4:4, red and blue the other way", S_test(8, 8, 1).Rgb(16, 0xf, 0xf0, 0xf00, 0xf000), true);
    Refused("larger than 32 bits can count", S_test(0x8000, 0x8000, 1).Rgb(32, 0xff0000, 0xff00, 0xff, 0xff000000).Size(128 + 4096), true);
    Refused("a bump map", S_test(8, 8, 1).Set(20, 0x80000).Set(22, 16).Set(23, 0xff).Set(24, 0xff00), true);
    Refused("a bump map said to be RGB", S_test(8, 8, 1).Rgb(16, 0xff, 0xff00, 0, 0), true);

    // The bytes it needs: 8 x 8 in BC1 with all its levels is 32 + 8 + 8 + 8.
    dds::S_file f;
    Check(!S_test(8, 8, 4).Four("DXT1").Size(128 + 56).Read(true, &f), "whole file");
    Refused("one byte short", S_test(8, 8, 4).Four("DXT1").Size(128 + 55), true);
    Check(dds::LevelSize(f, 0) == 32 && dds::LevelSize(f, 1) == 8 && dds::LevelSize(f, 3) == 8, "level sizes, BC1");
    S_test(16, 4, 5).Four("DXT5").Read(true, &f);
    Check(dds::LevelSize(f, 0) == 64 && dds::LevelSize(f, 2) == 16, "level sizes, BC3");
    S_test(5, 3, 3).Rgb(32, 0xff0000, 0xff00, 0xff, 0xff000000).Read(true, &f);
    Check(dds::LevelSize(f, 0) == 60 && dds::LevelSize(f, 1) == 8 && dds::LevelSize(f, 2) == 4, "level sizes, 32 bits");
}

std::string Name(const char *picture, const char *opacity, size_t size = 0x100)
{
    std::string out(0x400, '#');
    if (!dds::ReplacementName(picture, opacity, out.data(), size))
        return "-";
    const size_t end = out.find('\0');
    return end < size && out[size] == '#' ? out.substr(0, end) : "written past its end";
}

void TestName()
{
    Check(Name("Maps\\Wall.bmp", nullptr) == "Maps\\Wall.dds", "a picture");
    Check(Name("Maps\\WALL.TGA", nullptr) == "Maps\\WALL.dds", "a .TGA");
    Check(Name("Maps\\a.b\\wall.1.bmp", nullptr) == "Maps\\a.b\\wall.1.dds", "only the last extension");
    Check(Name("Maps\\wall.bmp", "Maps_U\\wallA.bmp") == "Maps\\wall_wallA.dds", "with an opacity map, its name alone");
    Check(Name("Maps\\wall.bmp", "wallA") == "Maps\\wall_wallA.dds", "an opacity map without an extension");
    Check(Name("Maps\\wall.bmp", "") == "Maps\\wall.dds", "an empty opacity map is none");
    Check(Name("Maps/wall.bmp", "Maps/wallA.tga") == "Maps/wall_wallA.dds", "the other separator");
    Check(Name("Maps\\Snow.dds", nullptr) == "-", "a .dds is itself");
    Check(Name("Maps\\wall", nullptr) == "-", "no extension");
    Check(Name("Maps\\wall.bmpx", nullptr) == "-", "another extension");
    Check(Name(nullptr, nullptr) == "-", "no name");
    Check(Name("wall.bmp", nullptr, 9) == "wall.dds", "just fits");
    Check(Name("wall.bmp", nullptr, 8) == "-", "one too long");
    Check(Name("wall.bmp", "A.bmp", 11) == "wall_A.dds" && Name("wall.bmp", "A.bmp", 10) == "-", "a pair's length");
}

void TestMapName()
{
    const auto name = [](const char *picture, const char *map, size_t size = 0x100) {
        std::string out(0x400, '#');
        if (!dds::SurfaceMapName(picture, map, out.data(), size))
            return std::string("-");
        const size_t end = out.find('\0');
        return end < size && out[size] == '#' ? out.substr(0, end) : std::string("written past its end");
    };
    Check(name("Maps\\Wall.bmp", dds::kNormalMap) == "Maps\\Wall_normal.dds", "a normal map's name");
    Check(name("Maps\\a.b\\WALL.TGA", dds::kSpecularMap) == "Maps\\a.b\\WALL_specular.dds", "a specular map's name");
    Check(name("Maps\\Snow.dds", dds::kNormalMap) == "Maps\\Snow_normal.dds", "a .dds has maps too");
    Check(name("Maps\\wall_normal.dds", dds::kSpecularMap) == "-" && name("wall_SPECULAR.bmp", dds::kNormalMap) == "-", "a map has none");
    Check(name("normal.bmp", dds::kNormalMap) == "normal_normal.dds", "only the whole suffix is a map's");
    Check(name("Maps\\wall", dds::kNormalMap) == "-" && name(nullptr, dds::kNormalMap) == "-", "no picture");
    Check(name("wall.bmp", dds::kNormalMap, 16) == "wall_normal.dds" && name("wall.bmp", dds::kNormalMap, 15) == "-", "a map's name, just fits");
}

void TestFlags()
{
    dds::S_file bc1, bc1Levels, bc3, bc3Levels, bgra, xrgb;
    S_test(64, 64, 1).Four("DXT1").Read(true, &bc1);
    S_test(64, 64, 7).Four("DXT1").Read(true, &bc1Levels);
    S_test(64, 64, 1).Four("DXT5").Read(true, &bc3);
    S_test(64, 64, 7).Four("DXT5").Read(true, &bc3Levels);
    S_test(64, 64, 1).Rgb(32, 0xff0000, 0xff00, 0xff, 0xff000000).Read(true, &bgra);
    S_test(64, 64, 1).Rgb(32, 0xff0000, 0xff00, 0xff, 0).Read(true, &xrgb);
    const auto is = [](const char *what, uint32_t got, uint32_t want) {
        char text[40];
        std::snprintf(text, sizeof text, "%08x, not %08x", got, want);
        Check(got == want, what, text);
    };
    const uint32_t C = ITC_COMPRESS, M = ITC_MIPMAP, K = ITC_ALPHA_1BIT, KM = ITC_KEY_MIPS, S = ITC_SOURCE_ALPHA, U = ITC_USE_ALPHA;

    // How the picture would be converted does not count; the file's format and levels do.
    is("opaque, one level", dds::ReplacementFlags(M | C | ITC_DITHER | ITC_HALF, 24, false, bc1), C);
    is("opaque, levels", dds::ReplacementFlags(C, 24, false, bc1Levels), C | M);
    is("32 bits", dds::ReplacementFlags(C | M, 24, false, bgra), ITC_TRUECOLOR);
    is("what is not about the format is kept", dds::ReplacementFlags(ITC_KEEP_PIXELS | 0x80000 | C, 24, false, bc1), ITC_KEEP_PIXELS | 0x80000 | C);

    // Colour keys: how it is drawn follows what was asked for, not the file's levels.
    for (const dds::S_file *f : {&bc1, &bc1Levels, &bc3, &bc3Levels}) {
        const uint32_t levels = f->levels > 1 ? M : 0;
        is("key, levels wanted and tested", dds::ReplacementFlags(K | M | KM | C, 8, false, *f), K | M | KM | C);
        is("key, levels wanted: blended", dds::ReplacementFlags(K | M | C, 8, false, *f), K | M | C);
        is("key alone: tested", dds::ReplacementFlags(K | C, 8, false, *f), K | KM | levels | C);
    }

    // An alpha of the picture's own.
    is("own alpha, 32 bits", dds::ReplacementFlags(S, 32, false, bc3), S | C);
    is("own alpha, 24 bits: has none", dds::ReplacementFlags(S, 24, false, bc3), C);
    is("own alpha, 8 bits: has none", dds::ReplacementFlags(S, 8, false, bc3), C);
    is("own alpha, 16 bits: a key", dds::ReplacementFlags(S, 16, false, bc3), S | K | KM | C);
    is("own alpha, no picture, BC3", dds::ReplacementFlags(S, 0, false, bc3), S | C);
    is("own alpha, no picture, BC1", dds::ReplacementFlags(S, 0, false, bc1), C);
    is("own alpha, no picture, 32 bits without", dds::ReplacementFlags(S, 0, false, xrgb), ITC_TRUECOLOR);

    // An opacity map: with its name only.
    is("opacity map", dds::ReplacementFlags(U, 24, true, bc3), U | C);
    is("opacity map without a name", dds::ReplacementFlags(U, 24, false, bc3), C);
}

}  // namespace

int main()
{
    TestHeader();
    TestName();
    TestMapName();
    TestFlags();
    std::printf("test_dds_file: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
