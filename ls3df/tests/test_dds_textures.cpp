// Test of the .dds files that take the place of pictures (LS3DF.ini DdsTextures: IGraph::LoadTexture, src/igraph/dds_file.h)
// on a software Direct3D device (fake_d3d8.h): which file is taken, that a texture is found again as it was asked for, that
// a file that cannot be used changes nothing, and that a material draws the texture as it would the picture's.
// (The header, the names and the flags alone: tools/tests/test_dds_file.cpp.)
//
// Usage: test_dds_textures.exe        (needs no file of the game)
//
// test-sources: src/igraph/*.cpp src/core/debug.cpp src/core/cpu.cpp src/core/enhance.cpp src/dx/dxerr8.cpp src/i3d/ib_manager.cpp src/i3d/vb_manager.cpp src/dshow/*.cpp
// test-sources: src/gfx/*.cpp src/gfx/d3d8/gfx_d3d8.cpp src/gfx/trace/*.cpp src/gfx/sdlgpu/*.cpp src/gfx/fixed/*.cpp src/gfx/opengl/*.cpp src/audio/dsound/audio_dsound.cpp src/input/dinput/input_dinput.cpp
// test-sources: src/platform/*.cpp src/platform/win32/*.cpp src/platform/std/*.cpp src/platform/sdl3/*.cpp
// test-sources: src/video/win32/*.cpp
// test-sources: src/video/video.cpp src/video/ffmpeg/video_ffmpeg.cpp
// test-sources: src/input/input.cpp src/input/sdl3/input_sdl3.cpp
#include <windows.h>

#include <direct.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

#include "../src/core/enhance.h"
#include "../src/gfx/d3d8/d3d8_device.h"
#include "../src/i3d/driver.h"
#include "../src/i3d/i3d_links.h"
#include "../src/i3d/vb_manager.h"
#include "../src/igraph/igraph.h"
#include "../src/igraph/igraph_state.h"
#include "../src/igraph/ishow.h"
#include "../src/igraph/itexture.h"
#include "fake_d3d8.h"

// ---------------------------------------------------------------- engine parts not linked here

namespace ls3d {
namespace i3d {
I3D_driver *g_driver;
uint32_t g_renderStats[8];
void ReapplyDriverStates() {}
void DrawDebugText(int, int, const char *) {}
bool UseWBuffer() { return false; }
void InvalidateLights() {}
int InitParticleBuffers() { return 0; }
void ReleaseRippleTextures() {}
}  // namespace i3d
namespace snd {
void UpdateVoices() {}
void DrawStats() {}
}  // namespace snd
}  // namespace ls3d

class ISND_driver;
ISND_driver *g_sndDriver;

namespace {

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char *what, const std::string &more = std::string())
{
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("FAILED %s%s%s\n", what, more.empty() ? "" : ": ", more.c_str());
    }
}

// ---------------------------------------------------------------- the files, in a folder of the test's own

std::string g_dir;                              // with its separator
using T_bytes = std::vector<uint8_t>;

void Put(T_bytes &v, uint32_t x, int bytes)
{
    for (int i = 0; i < bytes; ++i)
        v.push_back(static_cast<uint8_t>(x >> (i * 8)));
}

void Save(const std::string &name, const T_bytes &f)
{
    FILE *out = std::fopen((g_dir + name).c_str(), "wb");
    std::fwrite(f.data(), 1, f.size(), out);
    std::fclose(out);
}
void Remove(const std::string &name) { std::remove((g_dir + name).c_str()); }

// Deletes the test's files of these kinds.
void RemoveAll(std::initializer_list<const char *> patterns)
{
    for (const char *pattern : patterns) {
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA((g_dir + pattern).c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE)
            continue;
        do
            DeleteFileA((g_dir + fd.cFileName).c_str());
        while (FindNextFileA(h, &fd));
        FindClose(h);
    }
}

// The compressed copies the engine writes beside the pictures.
void RemoveCaches() { RemoveAll({"*.DX?", "*.565", "*.555"}); }

T_bytes Bmp(int side, int bits)
{
    T_bytes f = {'B', 'M'};
    const int row = (side * bits / 8 + 3) / 4 * 4;
    for (uint32_t x : {0, 0, 0, 40, side, side})
        Put(f, x, 4);
    Put(f, 1, 2);
    Put(f, static_cast<uint32_t>(bits), 2);
    for (uint32_t x : {0, row * side, 0, 0, bits == 8 ? 256 : 0, 0})
        Put(f, x, 4);
    if (bits == 8)
        for (uint32_t i = 0; i < 256; ++i)
            Put(f, i * 0x010101u, 4);
    for (int i = 0; i < row * side; ++i)
        f.push_back(static_cast<uint8_t>(i % 7 ? i * 5 : 0));       // (the palette's first entry too: a key)
    return f;
}

T_bytes Tga(int side, int bits)
{
    T_bytes f(18, 0);
    f[2] = 2;
    f[12] = f[14] = static_cast<uint8_t>(side);
    f[16] = static_cast<uint8_t>(bits);
    for (int i = 0; i < side * side * bits / 8; ++i)
        f.push_back(static_cast<uint8_t>(i * 11));
    return f;
}

enum { BC1, BC2, BC3, BGRA, RGBA, BGRX, RGB565, XRGB1555, ARGB1555, ARGB4444 };
T_bytes Dds(int width, int height, int kind, int levels)
{
    T_bytes f;
    const uint32_t code[] = {D3DFMT_DXT1, D3DFMT_DXT3, D3DFMT_DXT5};
    for (uint32_t x : {0x20534444, 124, 0x1007 | (levels > 1 ? 0x20000 : 0), height, width, 0, 0, levels})
        Put(f, x, 4);
    f.resize(f.size() + 11 * 4, 0);
    Put(f, 32, 4);
    if (kind <= BC3) {
        Put(f, 4, 4);
        Put(f, code[kind], 4);
        f.resize(f.size() + 5 * 4, 0);
    } else {
        static const uint32_t masks[][4] = {{0xff0000, 0xff00, 0xff, 0xff000000}, {0xff, 0xff00, 0xff0000, 0xff000000}, {0xff0000, 0xff00, 0xff, 0},
                                            {0xf800, 0x7e0, 0x1f, 0},             {0x7c00, 0x3e0, 0x1f, 0},              {0x7c00, 0x3e0, 0x1f, 0x8000},
                                            {0xf00, 0xf0, 0xf, 0xf000}};
        const uint32_t(&m)[4] = masks[kind - BGRA];
        Put(f, 0x40 | (m[3] ? 1 : 0), 4);
        Put(f, 0, 4);
        Put(f, kind >= RGB565 ? 16 : 32, 4);
        for (uint32_t x : m)
            Put(f, x, 4);
    }
    Put(f, 0x1000, 4);
    f.resize(128, 0);
    for (int l = 0; l < levels; ++l) {
        const int w = width >> l ? width >> l : 1, h = height >> l ? height >> l : 1;
        const int size = kind <= BC3 ? (w + 3) / 4 * ((h + 3) / 4) * (kind == BC1 ? 8 : 16) : w * h * (kind >= RGB565 ? 2 : 4);
        for (int i = 0; i < size; ++i)
            f.push_back(static_cast<uint8_t>(i * 37 + l * 11 + kind));
    }
    return f;
}

// ---------------------------------------------------------------- loading

struct S_loaded {
    HRESULT hr = -1;
    ITexture *texture = nullptr;
    std::vector<T_bytes> levels;
    T_bytes pixels;
    std::string Text() const
    {
        char t[160];
        if (!texture)
            return "none";
        std::snprintf(t, sizeof t, "%s %dx%d format %x flags %08x levels %d", texture->fileName ? texture->fileName : "-", texture->width,
                      texture->height, static_cast<unsigned>(texture->format), texture->flags, texture->levels);
        return t;
    }
};

S_loaded Load(const char *name, const char *opacity, uint32_t flags)
{
    S_loaded r;
    r.hr = g_pIGraph->LoadTexture(name, opacity, flags, &r.texture);
    if (r.hr >= 0 && r.texture) {
        auto *t = reinterpret_cast<FakeTexture *>(ls3d::gfx::d3d8::D3D(r.texture->deviceTexture));
        for (FakeSurface *s : t->levels)
            r.levels.push_back(s->bits);
        if (r.texture->pixels) {
            const size_t texels = static_cast<size_t>(r.texture->width) * r.texture->height;
            r.pixels.assign(r.texture->pixels, r.texture->pixels + ((r.texture->flags & ITC_PIXEL_MASK) ? (texels + 7) / 8 : texels * 4));
        }
    }
    return r;
}
void Drop(S_loaded &r)
{
    if (r.texture)
        r.texture->Release();
    r = S_loaded();
}

bool Same(const S_loaded &a, const S_loaded &b)
{
    if (a.hr != b.hr || !a.texture != !b.texture)
        return false;
    if (!a.texture)
        return true;
    const ITexture *s = a.texture, *t = b.texture;
    const auto text = [](const char *p) { return std::string(p ? p : ""); };
    return s->width == t->width && s->height == t->height && s->format == t->format && s->flags == t->flags &&
           s->requestedFlags == t->requestedFlags && s->colorKey == t->colorKey && s->levels == t->levels && s->memorySize == t->memorySize &&
           text(s->fileName) == text(t->fileName) && text(s->alphaFileName) == text(t->alphaFileName) && a.levels == b.levels && a.pixels == b.pixels;
}

// Whether the texture's levels are the file's.
bool IsFile(const S_loaded &r, const T_bytes &dds)
{
    size_t at = 128;
    for (const T_bytes &l : r.levels) {
        if (at + l.size() > dds.size() || std::memcmp(l.data(), dds.data() + at, l.size()))
            return false;
        at += l.size();
    }
    return !r.levels.empty() && at == dds.size();
}

void SetOption(bool on)
{
    ls3d::S_enhancements e = {};
    e.ddsTextures = on;
    ls3d::SetEnhancements(e);
}

constexpr uint32_t C = ITC_COMPRESS, M = ITC_MIPMAP, K = ITC_ALPHA_1BIT, KM = ITC_KEY_MIPS, S = ITC_SOURCE_ALPHA, U = ITC_USE_ALPHA;

// ---------------------------------------------------------------- the checks

void TestTaken()
{
    const T_bytes bc1 = Dds(64, 32, BC1, 7), bc3 = Dds(16, 16, BC3, 1), pair = Dds(32, 32, BC2, 6);
    Save("wall.bmp", Bmp(16, 24));
    Save("wall.dds", bc1);
    S_loaded a = Load("wall.bmp", nullptr, C | M);
    Check(IsFile(a, bc1) && a.texture->width == 64 && a.texture->height == 32 && a.texture->levels == 7, "the .dds in the picture's place", a.Text());
    Check(a.texture && !std::strcmp(a.texture->fileName, "wall.bmp") && a.texture->requestedFlags == (C | M), "it keeps the picture's name and flags");
    S_loaded b = Load("WALL.BMP", nullptr, C | M);
    Check(a.texture == b.texture && a.texture && a.texture->refCount == 2, "asked for again: the same texture");
    Drop(b);
    Drop(a);

    Save("own.tga", Tga(16, 32));
    Save("own.dds", bc3);
    a = Load("own.tga", nullptr, S | C);
    Check(IsFile(a, bc3), "for a .tga", a.Text());
    Drop(a);

    // An opacity map: only the file of both names.
    Save("leaf.bmp", Bmp(16, 24));
    Save("leafA.bmp", Bmp(16, 8));
    Save("leaf.dds", bc1);
    a = Load("leaf.bmp", "leafA.bmp", C);
    Check(a.texture && a.texture->width == 16 && !IsFile(a, bc1), "with an opacity map the picture's own .dds is not taken", a.Text());
    Drop(a);
    Save("leaf_leafA.dds", pair);
    a = Load("leaf.bmp", "leafA.bmp", C);
    Check(IsFile(a, pair) && a.texture->alphaFileName && !std::strcmp(a.texture->alphaFileName, "leafA.bmp") && (a.texture->flags & U),
          "with an opacity map the file of both names is", a.Text());
    b = Load("leaf.bmp", "leafA.bmp", C);
    Check(a.texture == b.texture, "a pair asked for again");
    Drop(b);
    b = Load("leaf.bmp", nullptr, C);
    Check(IsFile(b, bc1), "the same picture without the opacity map", b.Text());
    Drop(b);
    Drop(a);

    // 32 bits in the other order, and without an alpha.
    for (const int kind : {RGBA, BGRX}) {
        const T_bytes f = Dds(5, 3, kind, 1);
        Save("wall.dds", f);
        a = Load("wall.bmp", nullptr, 0);
        bool right = a.levels.size() == 1 && a.levels[0].size() == 60;
        for (size_t i = 0; right && i < 60; i += 4) {
            const uint8_t *p = &f[128 + i], *q = &a.levels[0][i];
            right = kind == RGBA ? q[0] == p[2] && q[1] == p[1] && q[2] == p[0] && q[3] == p[3] : q[0] == p[0] && q[2] == p[2] && q[3] == 0xff;
        }
        Check(right, kind == RGBA ? "RGBA is put in order" : "no alpha: opaque", a.Text());
        Drop(a);
    }

    // No picture at all: in Maps.
    _mkdir((g_dir + "Maps").c_str());
    Save("Maps\\only.dds", bc1);
    a = Load("only.bmp", nullptr, C);
    Check(IsFile(a, bc1), "a .dds without a picture, in Maps", a.Text());
    Drop(a);
}

void TestNotTaken()
{
    const T_bytes bc1 = Dds(64, 64, BC1, 7);
    Save("stain.bmp", Bmp(16, 24));
    Save("stain.dds", bc1);
    for (const uint32_t flags : {ITC_NOCACHE | C, static_cast<uint32_t>(ITC_NOCACHE)}) {
        S_loaded a = Load("stain.bmp", nullptr, flags);
        Check(a.texture && a.texture->width == 16, "a texture of the caller's own is made from the picture", a.Text());
        Drop(a);
    }
    SetOption(false);
    S_loaded a = Load("stain.bmp", nullptr, C);
    Check(a.texture && a.texture->width == 16, "not with the option off", a.Text());
    Drop(a);
    SetOption(true);

    // A file that cannot be used: everything as without it.
    const auto edit = [](T_bytes f, size_t at, uint32_t x) {
        for (int i = 0; i < 4; ++i)
            f[at + i] = static_cast<uint8_t>(x >> (8 * i));
        return f;
    };
    T_bytes cut = bc1;
    cut.resize(cut.size() - 1);
    const struct {
        const char *what;
        T_bytes file;
    } bad[] = {{"empty", {}},
               {"a header alone", T_bytes(bc1.begin(), bc1.begin() + 128)},
               {"one byte short", cut},
               {"no .dds", Bmp(16, 24)},
               {"BC7", edit(bc1, 84, 0x30315844)},
               {"a cube map", edit(bc1, 112, 0xfe00)},
               {"an odd size", Dds(18, 16, BC1, 1)},
               {"larger than the device takes", Dds(1024, 4, BC1, 1)}};
    Save("bad.bmp", Bmp(16, 8));
    Save("badA.bmp", Bmp(16, 8));
    for (const uint32_t flags : {C, C | M, C | K, C | K | M, S | C, static_cast<uint32_t>(ITC_KEEP_PIXELS) | C | K, U | C}) {
        const char *const opacity = flags & U ? "badA.bmp" : nullptr;
        const char *const name = flags & U ? "bad_badA.dds" : "bad.dds";
        RemoveCaches();
        S_loaded want = Load("bad.bmp", opacity, flags);
        const std::string text = want.Text();
        Check(want.texture && want.texture->width == 16, "the picture alone", text);
        for (const auto &b : bad) {
            Save(name, b.file);
            RemoveCaches();
            // (Not the texture that is loaded already.)
            S_loaded kept = want;
            const uint32_t asked = kept.texture ? kept.texture->requestedFlags : 0;
            if (kept.texture)
                kept.texture->requestedFlags = 0xffffffff, kept.texture->flags ^= 0x20000000;
            S_loaded got = Load("bad.bmp", opacity, flags);
            if (kept.texture)
                kept.texture->requestedFlags = asked, kept.texture->flags ^= 0x20000000;
            Check(got.texture != want.texture && Same(want, got), b.what, got.Text() + ", without it " + text);
            Drop(got);
        }
        Remove(name);
        Drop(want);
    }
}

// The pixels kept for the collision tests: a bullet flies through where their alpha is under a tenth (AlphaFilter).
void TestKeptPixels()
{
    Save("kept.bmp", Bmp(16, 24));
    const uint32_t KEEP = static_cast<uint32_t>(ITC_KEEP_PIXELS);
    const struct {
        const char *what;
        int kind;
        std::initializer_list<int> pattern;     // repeated over the level
        std::vector<int> alpha;                 // of the first texels
        std::vector<int> bgr;                   // of the first one
    } cases[] = {
        {"5:6:5 is solid", RGB565, {0x00, 0xf8, 0xe0, 0x07}, {255, 255, 255, 255}, {0, 0, 0xf8}},
        {"5:5:5 is solid", XRGB1555, {0x00, 0x7c}, {255, 255, 255, 255}, {0, 0, 0xf8}},
        {"1:5:5:5 has its bit", ARGB1555, {0x00, 0xfc, 0x00, 0x7c}, {255, 0, 255, 0}, {0, 0, 0xf8}},
        {"4:4:4:4 has its alpha", ARGB4444, {0x00, 0xff, 0x00, 0x0f}, {0xf0, 0, 0xf0, 0}, {0, 0, 0xf0}},
        {"32 bits have their alpha", BGRA, {1, 2, 3, 200, 1, 2, 3, 0}, {200, 0, 200, 0}, {1, 2, 3}},
        {"32 bits without alpha are solid", BGRX, {1, 2, 3, 0}, {255, 255, 255, 255}, {1, 2, 3}},
        // (The first colour not above the second: three colours and a hole, the fourth index. The texels' indices: 1, 3, 0, 3.)
        {"BC1 has holes", BC1, {0x00, 0x00, 0x00, 0xf8, 0xcd, 0xcd, 0xcd, 0xcd}, {255, 0, 255, 0}, {}},
        {"BC1 of four colours is solid", BC1, {0x00, 0xf8, 0x00, 0x00, 0xe4, 0xe4, 0xe4, 0xe4}, {255, 255, 255, 255}, {}},
        {"BC2 has its alpha", BC2, {0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0, 0xf8, 0, 0, 0, 0, 0, 0}, {255, 0, 255, 0}, {}},
        {"BC3 has its alpha", BC3, {255, 0, 0x08, 0x82, 0x20, 0x08, 0x82, 0x20, 0, 0xf8, 0, 0, 0, 0, 0, 0}, {255, 0, 255, 0}, {}},
    };
    for (const auto &c : cases) {
        T_bytes f = Dds(16, 16, c.kind, 1);
        for (size_t i = 128; i < f.size(); ++i)
            f[i] = static_cast<uint8_t>(c.pattern.begin()[(i - 128) % c.pattern.size()]);
        Save("kept.dds", f);
        for (const uint32_t flags : {KEEP | C, KEEP | C | K}) {
            S_loaded got = Load("kept.bmp", nullptr, flags);
            std::string text = got.Text() + ", alpha";
            bool right = got.pixels.size() == 16 * 16 * 4;
            for (size_t i = 0; got.pixels.size() == 16 * 16 * 4 && i < c.alpha.size(); ++i) {
                right = right && got.pixels[i * 4 + 3] == c.alpha[i];
                text += " " + std::to_string(got.pixels[i * 4 + 3]);
            }
            for (size_t i = 0; right && i < c.bgr.size(); ++i)
                right = (got.pixels[i] & 0xf8) == (c.bgr[i] & 0xf8);
            Check(right, c.what, text);
            Drop(got);
        }
    }
}

// What a material makes of a texture's flags (I3D_material::SetTexture, for a copy of the material and a new texture).
uint32_t Drawn(uint32_t flags)
{
    enum { ALPHA = 1, KEY = 2 };
    uint32_t m = flags & (S | U) ? ALPHA : 0;
    if (flags & K)
        m |= (flags & M) && !(flags & KM) ? KEY | ALPHA : KEY;
    return m;
}

// The texture of a .dds is drawn as the picture's would be, for every way to ask for it; and its pixels are kept as the
// collision tests want them.
void TestDrawnAlike()
{
    long cases = 0;
    for (const int bits : {8, 16, 24, 32}) {
        Save("any.bmp", Bmp(16, bits));
        Save("anyA.bmp", Bmp(16, 8));
        for (uint32_t set = 0; set < 64; ++set) {
            const uint32_t flags = (set & 1 ? M : 0) | (set & 2 ? KM : 0) | (set & 4 ? K : 0) | (set & 8 ? S : 0) | (set & 16 ? C : 0) |
                                   (set & 32 ? static_cast<uint32_t>(ITC_KEEP_PIXELS) : 0);
            if ((flags & KM) && (flags & (M | K)) != (M | K))
                continue;                       // (never asked for: I3D_material::TextureFlags)
            for (const char *opacity : {static_cast<const char *>(nullptr), "anyA.bmp"}) {
                if (opacity && (flags & (S | K)))
                    continue;                   // (nor an opacity map with these)
                RemoveCaches();
                S_loaded picture = Load("any.bmp", opacity, flags);
                Check(picture.texture != nullptr, "the picture can be loaded");
                const uint32_t want = picture.texture ? Drawn(picture.texture->flags) : 0;
                const size_t kept = picture.pixels.size();
                Drop(picture);
                for (const int kind : {BC1, BC2, BC3, BGRA, RGB565, ARGB1555, ARGB4444}) {
                    for (const int levels : {1, 5}) {
                        const char *const name = opacity ? "any_anyA.dds" : "any.dds";
                        const T_bytes f = Dds(16, 16, kind, levels);
                        Save(name, f);
                        S_loaded got = Load("any.bmp", opacity, flags);
                        char what[120];
                        std::snprintf(what, sizeof what, "%d bits, asked %08x%s, kind %d, %d levels: drawn %u, the picture %u", bits, flags,
                                      opacity ? " with an opacity map" : "", kind, levels, got.texture ? Drawn(got.texture->flags) : 99, want);
                        Check(IsFile(got, f) && got.texture && Drawn(got.texture->flags) == want && got.pixels.size() == kept, what,
                              got.Text() + ", kept " + std::to_string(got.pixels.size()) + " bytes, the picture " + std::to_string(kept));
                        ++cases;
                        Drop(got);
                        Remove(name);
                    }
                }
            }
        }
    }
    std::printf("%ld ways to ask for a texture drawn as the picture's\n", cases);
}

// LS3DF.ini SurfaceMaps: the maps beside a texture (LoadSurfaceMaps; IGraph calls it where the device takes maps, which this
// one does not). They are textures in the list of the shared ones, a reference for each texture that has them.
int Refs(const char *name)
{
    int refs = 0;
    for (int i = ls3d::ig::g_cachedTextures.Size(); i--;) {
        const ITexture *t = ls3d::ig::g_cachedTextures[i];
        if (t->requestedFlags == ITC_SURFACE_MAP && t->fileName && !std::strcmp(t->fileName, name))
            refs += static_cast<int>(t->refCount);
    }
    return refs;
}

void TestSurfaceMaps()
{
    Save("rock.bmp", Bmp(16, 24));
    T_bytes bc5 = Dds(32, 32, BC3, 6);
    for (int i = 0; i < 4; ++i)
        bc5[84 + i] = static_cast<uint8_t>("ATI2"[i]);
    Save("rock_normal.dds", bc5);
    Save("rock_specular.dds", Dds(16, 16, BC3, 5));
    const auto refs = [] { return std::to_string(Refs("rock_normal.dds")) + " " + std::to_string(Refs("rock_specular.dds")); };

    S_loaded a = Load("rock.bmp", nullptr, C), b = Load("rock.bmp", nullptr, C | M);
    Check(a.texture && b.texture && a.texture != b.texture, "one picture, two textures");
    Check(refs() == "0 0", "a device without maps: none loaded", refs());
    a.texture->LoadSurfaceMaps("rock.bmp");
    Check(refs() == "1 1", "both maps", refs());
    b.texture->LoadSurfaceMaps("rock.bmp");
    Check(refs() == "2 2", "shared by the picture's textures", refs());
    for (int i = ls3d::ig::g_cachedTextures.Size(); i--;) {
        const ITexture *t = ls3d::ig::g_cachedTextures[i];
        if (t->fileName && !std::strcmp(t->fileName, "rock_normal.dds"))
            Check(t->format == D3DFMT_ATI2 && t->width == 32 && t->levels == 6, "the normal map is the file's");
        if (t->fileName && !std::strcmp(t->fileName, "rock_specular.dds"))
            Check(t->format == D3DFMT_DXT5 && (t->flags & ITC_SOURCE_ALPHA), "the specular map has its gloss");
    }
    ITexture *copy = g_pIGraph->CreateITexture();
    Check(copy->Duplicate(a.texture) >= 0 && refs() == "3 3", "a duplicate has them too", refs());
    copy->Release();
    Drop(a);
    Check(refs() == "1 1", "let go with their textures", refs());

    // A file of a map's name asked for as a picture is another texture.
    S_loaded named = Load("rock_specular.dds", nullptr, 0);
    Check(named.texture && named.texture->requestedFlags != ITC_SURFACE_MAP && refs() == "1 1", "a map asked for as a texture", refs());
    Drop(named);
    Drop(b);
    Check(refs() == "0 0", "none left", refs());

    // One map alone; one that cannot be used.
    Remove("rock_specular.dds");
    T_bytes cut = bc5;
    cut.resize(cut.size() - 1);
    a = Load("rock.bmp", nullptr, C);
    a.texture->LoadSurfaceMaps("rock.bmp");
    Check(refs() == "1 0", "a normal map alone", refs());
    Drop(a);
    Save("rock_normal.dds", cut);
    a = Load("rock.bmp", nullptr, C);
    a.texture->LoadSurfaceMaps("rock.bmp");
    Check(refs() == "0 0", "a broken map is none", refs());
    Drop(a);
    // Two colors are no picture.
    Save("two.bmp", Bmp(16, 24));
    Save("two.dds", bc5);
    a = Load("two.bmp", nullptr, C);
    Check(a.texture && a.texture->width == 16, "BC5 does not take a picture's place", a.Text());
    Drop(a);

    // What is still held when the engine closes.
    Save("rock_normal.dds", bc5);
    a = Load("rock.bmp", nullptr, C);
    a.texture->LoadSurfaceMaps("rock.bmp");
    ls3d::ig::ReleaseSurfaceMaps();
    Check(refs() == "0 0" && a.texture->refCount == 1, "let go before the textures", refs());
    Drop(a);
}

}  // namespace

int main()
{
    char tmp[MAX_PATH];
    GetTempPathA(MAX_PATH, tmp);
    g_dir = std::string(tmp) + "ls3df_dds\\";
    CreateDirectoryA(g_dir.c_str(), nullptr);
    SetCurrentDirectoryA(g_dir.c_str());
    RemoveAll({"*.bmp", "*.tga", "*.dds", "*.DX?", "*.565", "*.555"});       // (an earlier run's)
    ls3d::g_logDisabled = true;
    g_pIGraph = new IGraph;
    g_pIGraph->AddDir(g_dir.c_str(), false);
    FakeDevice device;
    {
        using namespace ls3d::ig;
        g_pDevice = &device;
        g_fmt16Bit = D3DFMT_R5G6B5;
        g_fmt1BitAlpha = D3DFMT_A1R5G5B5;
        g_fmtAlpha = D3DFMT_A4R4G4B4;
        g_fmtTrueColor = D3DFMT_A8R8G8B8;
        g_fmtDxt1 = D3DFMT_DXT1;
        g_fmtDxt3 = D3DFMT_DXT3;
        g_fmtDxt5 = D3DFMT_DXT5;
        g_fmtBc5 = D3DFMT_ATI2;
        g_caps = IGCAPS_DXT;
        g_maxTextureWidth = g_maxTextureHeight = 512;
    }
    SetOption(true);
    TestTaken();
    TestNotTaken();
    TestKeptPixels();
    TestDrawnAlike();
    TestSurfaceMaps();
    RemoveAll({"*.bmp", "*.tga", "*.dds", "*.DX?", "*.565", "*.555"});
    std::printf("test_dds_textures: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
