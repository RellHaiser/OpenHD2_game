// ITexture (0x10073720 - 0x100775f0): textures from .dds, .bmp / .tga files (with opacity maps,
// colour keys, mip maps, DXT compression and a compressed-file cache next to the source), memory
// images or nothing.
#include "igraph/itexture.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <new>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>

#include "core/debug.h"
#include "core/enhance.h"
#include "core/text.h"
#include "core/i3d_result.h"
#include "external/rw_data.h"
#include "igraph/dds_file.h"
#include "igraph/igraph.h"
#include "igraph/igraph_state.h"
#include "igraph/mip_filter.h"

using namespace ls3d;
using namespace ls3d::ig;

namespace {

// Pre-transformed vertices (x, y, z, rhw, diffuse, specular, u, v) of Preload (a point), Draw and
// DrawRect (quads drawn as strips); positions and colours are filled in per call
// (0x100a8c00, 0x100a8c20, 0x100a8ca0).
struct S_tlVertex {
    float x, y, z, rhw;
    D3DCOLOR diffuse, specular;
    float u, v;
};
S_tlVertex g_preloadPoint = {0, 0, 0, 1, 0, 0, 0, 0};
S_tlVertex g_drawQuad[4] = {
    {0, 0, 0, 1, 0xffffffff, 0, 0, 0},
    {0, 0, 0, 1, 0xffffffff, 0, 1, 0},
    {0, 0, 0, 1, 0xffffffff, 0, 0, 1},
    {0, 0, 0, 1, 0xffffffff, 0, 1, 1},
};
S_tlVertex g_rectQuad[4] = {
    {0, 0, 0, 1, 0xffffffff, 0, 0, 0},
    {0, 0, 0, 1, 0xffffffff, 0, 1, 0},
    {0, 0, 0, 1, 0xffffffff, 0, 0, 1},
    {0, 0, 0, 1, 0xffffffff, 0, 1, 1},
};

// Versions of the compressed-file caches (0x1009dc30 / 0x1009dc32).
constexpr uint16_t kDxtCacheVersion = 9;
constexpr uint16_t kTexCacheVersion = 1;

// A copy of the part of `path` after its last '\'; nothing for an empty name.
bool CopyBaseName(const char *path, char **out)
{
    const char *slash = std::strrchr(path, '\\');
    const char *base = slash ? slash + 1 : path;
    const size_t len = std::strlen(base);
    if (!len)
        return true;
    char *copy = static_cast<char *>(::operator new(len + 1, std::nothrow));
    *out = copy;
    if (!copy)
        return false;
    std::memcpy(copy, base, len + 1);
    return true;
}

void AddToList(C_vector<ITexture *> &list, ITexture *texture)
{
    list.PushBack(texture);
}

// The texture size for an image: halved with ITC_HALF, scaled down to the device maximum (both
// sides by the same factor), then rounded up to powers of two (at least 4 with DXT support).
void FitTextureSize(uint16_t width, uint16_t height, uint32_t flags, uint16_t *outWidth, uint16_t *outHeight)
{
    uint16_t w = width, h = height;
    if (flags & ITC_HALF) {
        w >>= 1;
        h >>= 1;
    }
    float scaleX = 1.0f;
    if (static_cast<uint32_t>(w) > static_cast<uint32_t>(g_maxTextureWidth))
        scaleX = static_cast<float>(static_cast<uint32_t>(g_maxTextureWidth)) / static_cast<float>(w);
    float scaleY = 1.0f;
    if (static_cast<uint32_t>(h) > static_cast<uint32_t>(g_maxTextureHeight))
        scaleY = static_cast<float>(static_cast<uint32_t>(g_maxTextureHeight)) / static_cast<float>(h);
    const float scale = scaleX < scaleY ? scaleX : scaleY;
    const uint16_t fitW = static_cast<uint16_t>(static_cast<int>(static_cast<float>(w) * scale));
    const uint16_t fitH = static_cast<uint16_t>(static_cast<int>(static_cast<float>(h) * scale));
    const uint32_t minSize = (g_caps & IGCAPS_DXT) ? 4 : 1;
    uint32_t tw = minSize, th = minSize;
    while (fitW > static_cast<uint16_t>(tw))
        tw <<= 1;
    while (fitH > static_cast<uint16_t>(th))
        th <<= 1;
    *outWidth = static_cast<uint16_t>(tw);
    *outHeight = static_cast<uint16_t>(th);
}

// The name of a texture's cache file: the source path without its extension, the opacity map's
// name (DXT3), the level count, 'L' for ITC_HALF, 'A' and 'G' for the port's improved mip levels of a colour
// key that blends, 'G' for those of any other, 'K' after it for ITC_KEY_MIPS, and ".DX<kind>" / ".565" / ".555".
void CacheFileName(const ITexture *texture, const char *fileName, const char *alphaFileName, int kind,
                   bool dxt, char *out)
{
    char buf[0xff] = {};
    std::strncpy(buf, fileName, std::strlen(fileName) - 4);
    if (dxt && alphaFileName && kind == 3) {
        std::strcat(buf, "_");
        std::strncat(buf, alphaFileName, std::strlen(alphaFileName) - 4);
    }
    char levels[0x20];
    ls3d::IntToText(texture->levels, levels);
    std::strcat(buf, "_");
    std::strcat(buf, levels);
    if (texture->flags & ITC_HALF)
        std::strcat(buf, "L");
    // (Port enhancement: levels from tex::DownsampleMip are cached apart from the original's.)
    // ('A': such levels once had their alpha scaled down, which made them fade with distance; the old
    // files are not read.)
    if (Enhancements().mipmaps && texture->levels > 1 && (texture->flags & ITC_ALPHA_1BIT) &&
        !(texture->flags & ITC_KEY_MIPS))
        std::strcat(buf, "A");
    if (Enhancements().mipmaps && texture->levels > 1)
        std::strcat(buf, "G");
    if ((texture->flags & ITC_KEY_MIPS) && texture->levels > 1)
        std::strcat(buf, "K");
    std::strcat(buf, ".");
    const size_t n = std::strlen(buf);
    if (dxt) {
        buf[n] = 'D';
        buf[n + 1] = 'X';
        buf[n + 2] = static_cast<char>('0' + kind);
        buf[n + 3] = 0;
    } else {
        buf[n] = '5';
        buf[n + 1] = texture->format == D3DFMT_R5G6B5 ? '6' : '5';
        buf[n + 2] = '5';
        buf[n + 3] = 0;
    }
    std::strcpy(out, buf);
}

// Reads every level of the texture from an open cache file positioned at its data.
void ReadLevels(ITexture *texture, int file)
{
    texture->memorySize = 0;
    for (int level = 0; level < texture->levels; ++level) {
        gfx::Surface *surface;
        gfx::g_pGfx->GetSurfaceLevel(texture->deviceTexture, level, &surface);
        D3DSURFACE_DESC desc;
        gfx::g_pGfx->GetDesc(surface, &desc);
        texture->memorySize += desc.Size;
        D3DLOCKED_RECT lr;
        gfx::g_pGfx->LockRect(surface, &lr, nullptr, 0);
        dtaRead(file, lr.pBits, desc.Size);
        gfx::g_pGfx->UnlockRect(surface);
        gfx::g_pGfx->Release(surface);
    }
}

// The DXT cache file of an earlier load (0x10076600). The stored source time stamps are read
// but not compared: a cache file is used as long as it has the texture's size.
bool LoadDxtCache(ITexture *texture, const char *fileName, const char *alphaFileName, int kind)
{
    char name[0x100];
    CacheFileName(texture, fileName, alphaFileName, kind, true, name);
    const int file = dtaOpen(name, false);
    if (file == -1)
        return false;
    char magic[4] = {};
    dtaRead(file, magic, 4);
    uint16_t version = 0xffff;
    uint32_t size[2] = {};
    FILETIME times[2];
    if (magic[0] == 'D' && magic[1] == 'X' && magic[2] == 'T' && (dtaRead(file, &version, 2), version >= kDxtCacheVersion)) {
        dtaRead(file, size, 8);
        if (size[0] == texture->width && size[1] == texture->height) {
            dtaRead(file, &times[0], 8);
            if (kind == 3)
                dtaRead(file, &times[1], 8);
            ReadLevels(texture, file);
            dtaClose(file);
            return true;
        }
    }
    dtaClose(file);
    return false;
}

// The 16-bit cache file of an earlier load (0x100768a0).
bool LoadTexCache(ITexture *texture, const char *fileName)
{
    char name[0x100];
    CacheFileName(texture, fileName, nullptr, 0, false, name);
    const int file = dtaOpen(name, false);
    if (file == -1)
        return false;
    char magic[4] = {};
    dtaRead(file, magic, 4);
    uint16_t version = 0xffff;
    uint32_t size[2] = {};
    FILETIME time;
    if (magic[0] == 'T' && magic[1] == 'E' && magic[2] == 'X' && (dtaRead(file, &version, 2), version == kTexCacheVersion)) {
        dtaRead(file, size, 8);
        if (size[0] == texture->width && size[1] == texture->height) {
            dtaRead(file, &time, 8);
            ReadLevels(texture, file);
            dtaClose(file);
            return true;
        }
    }
    dtaClose(file);
    return false;
}

// Writes the texture's levels to a cache file (the end of Create). Failures are only logged.
void WriteCache(ITexture *texture, const char *name, const char magic[4], uint16_t version, const FILETIME *time,
                const FILETIME *alphaTime)
{
    const int file = dtaOpenWrite(name, 0x10000);
    if (file == -1) {
        dbgPrintf("ITexture::Create() - Can't create %s !!!", name);
        return;
    }
    dtaWrite(file, magic, 4);
    dtaWrite(file, &version, 2);
    const uint32_t size[2] = {texture->width, texture->height};
    dtaWrite(file, size, 8);
    dtaWrite(file, time, 8);
    if (alphaTime)
        dtaWrite(file, alphaTime, 8);
    for (int level = 0; level < texture->levels; ++level) {
        gfx::Surface *surface;
        D3DSURFACE_DESC desc;
        D3DLOCKED_RECT lr;
        if (gfx::g_pGfx->GetSurfaceLevel(texture->deviceTexture, level, &surface) < 0) {
            dtaClose(file);
            dbgPrintf("ITexture::Create() - Can't create %s !!!", name);
            return;
        }
        if (gfx::g_pGfx->GetDesc(surface, &desc) < 0 || gfx::g_pGfx->LockRect(surface, &lr, nullptr, 0) < 0) {
            gfx::g_pGfx->Release(surface);      // (the original leaks the surface here)
            dtaClose(file);
            dbgPrintf("ITexture::Create() - Can't create %s !!!", name);
            return;
        }
        dtaWrite(file, lr.pBits, desc.Size);
        gfx::g_pGfx->UnlockRect(surface);
        gfx::g_pGfx->Release(surface);
    }
    dtaClose(file);
}

// The 32-bit copy of a DDS level 0 (ITC_KEEP_PIXELS).
void DecodeDdsPixels(D3DFORMAT format, const uint8_t *src, uint8_t *dst, uint32_t width, uint32_t height)
{
    uint32_t *out = reinterpret_cast<uint32_t *>(dst);
    const uint16_t *p16 = reinterpret_cast<const uint16_t *>(src);
    switch (format) {
    case D3DFMT_DXT1:
        tex::DecodeDxt1(src, out, width, height);
        break;
    case D3DFMT_DXT3:
        tex::DecodeDxt3(src, out, width, height);
        break;
    case D3DFMT_DXT5:
        tex::DecodeDxt5(src, out, width, height);
        break;
    case D3DFMT_A8R8G8B8:
        std::memcpy(dst, src, width * height * 4);
        break;
    case D3DFMT_A1R5G5B5:
        for (uint32_t i = 0; i < width * height; ++i) {
            const uint32_t p = p16[i];
            out[i] = (((p & 0x7c00) << 3 | (p & 0x3e0)) << 3 | (p & 0x1f)) << 3 | ((p & 0x8000) ? 0xff000000u : 0);
        }
        break;
    case D3DFMT_A4R4G4B4:
        for (uint32_t i = 0; i < width * height; ++i) {
            const uint32_t p = p16[i];
            out[i] = ((((p & 0xfffff000) << 4 | (p & 0xf00)) << 4 | (p & 0xf0)) << 4 | (p & 0xf)) << 4;
        }
        break;
    case D3DFMT_R5G6B5:                         // (Fix: not decoded by the original, whose copy stays as allocated: bullets went
                                                // through such a texture or not by what the memory held)
        for (uint32_t i = 0; i < width * height; ++i) {
            const uint32_t p = p16[i];
            out[i] = 0xff000000u | (p & 0xf800) << 8 | (p & 0x7e0) << 5 | (p & 0x1f) << 3;
        }
        break;
    default:
        break;                                  // (the copy stays as allocated)
    }
}

// A 1-bit mask of a BGRA image: bit i set where pixel i has alpha (ITC_PIXEL_MASK).
uint8_t *MakeAlphaMask(const uint8_t *bgra, int count)
{
    const int bytes = (count + 7) / 8;
    uint8_t *mask = static_cast<uint8_t *>(::operator new(bytes, std::nothrow));
    if (!mask)
        return nullptr;
    std::memset(mask, 0, bytes);
    for (int i = 0; i < count; ++i) {
        if (bgra[i * 4 + 3] >= 1)
            mask[i / 8] |= static_cast<uint8_t>(1 << (i % 8));
    }
    return mask;
}

// The mip filter of Create: a 2x2 block to one pixel with weights 3/8 for the pixels right of and
// below the block's first one, 1/8 for the other two; every term truncated, summed in 8 bits.
// Rows of the destination are half the source row bytes apart (for even widths: its width).
void Downsample(const uint8_t *src, int width, int height, int rowBytes, uint8_t *dst)
{
    if (height - 1 <= 0)
        return;
    const int rows = ((height - 2) >> 1) + 1;
    const int cols = width - 1 > 0 ? ((width - 2) >> 1) + 1 : 0;
    const int dstRowBytes = rowBytes >> 1;
    for (int y = 0; y < rows; ++y) {
        const uint8_t *r0 = src + y * 2 * rowBytes;
        const uint8_t *r1 = r0 + rowBytes;
        uint8_t *d = dst + y * dstRowBytes;
        for (int x = 0; x < cols; ++x) {
            const uint8_t *p00 = r0 + x * 8, *p10 = p00 + 4;
            const uint8_t *p01 = r1 + x * 8, *p11 = p01 + 4;
            for (int c = 0; c < 4; ++c)
                d[x * 4 + c] = static_cast<uint8_t>((3 * p10[c] >> 3) + (3 * p01[c] >> 3) + (p11[c] >> 3) +
                                                    (p00[c] >> 3));
        }
    }
}

// Palette entry / pixel in the bits of a 16-bit texture format, for the colour-key compare.
uint32_t KeyColor(D3DFORMAT format, uint8_t r, uint8_t g, uint8_t b, bool *known)
{
    *known = true;
    switch (format) {
    case D3DFMT_A8R8G8B8: return static_cast<uint32_t>(r) << 16 | static_cast<uint32_t>(g) << 8 | b;
    case D3DFMT_R5G6B5: return ((static_cast<uint32_t>(r & 0xf8) << 5 | (g & 0xfc)) << 3) | (b >> 3);
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A1R5G5B5:
    case D3DFMT_DXT1: return ((static_cast<uint32_t>(r & 0xf8) << 5 | (g & 0xf8)) << 2) | (b >> 3);
    case D3DFMT_A4R4G4B4:
    case D3DFMT_DXT3: return (static_cast<uint32_t>(r & 0xf0) << 4 | (g & 0xf0)) | (b >> 4);
    default: *known = false; return 0;
    }
}

// (Port enhancement, LS3DF.ini SurfaceMaps) The textures' normal and specular maps, a reference to each: beside the textures,
// whose layout is the original's. (The texture thread may let textures go: the lock.)
struct S_surfaceMaps {
    ITexture *normal = nullptr, *specular = nullptr;
    bool gloss = false;                         // the specular map's alpha is its gloss
};
std::unordered_map<const ITexture *, S_surfaceMaps> g_surfaceMaps;
std::mutex g_surfaceMapsLock;

S_surfaceMaps FindSurfaceMaps(const ITexture *texture, bool take)
{
    std::lock_guard<std::mutex> lock(g_surfaceMapsLock);
    const auto found = g_surfaceMaps.find(texture);
    if (found == g_surfaceMaps.end())
        return {};
    const S_surfaceMaps maps = found->second;
    if (take)
        g_surfaceMaps.erase(found);
    return maps;
}

// Gives `texture` these maps, whose references become its.
void GiveSurfaceMaps(const ITexture *texture, const S_surfaceMaps &maps)
{
    {
        std::lock_guard<std::mutex> lock(g_surfaceMapsLock);
        g_surfaceMaps[texture] = maps;
    }
    gfx::g_pGfx->SetSurfaceMaps(texture->deviceTexture, maps.normal ? maps.normal->deviceTexture : nullptr,
                                maps.specular ? maps.specular->deviceTexture : nullptr, maps.gloss);
}

void DropSurfaceMaps(const ITexture *texture)
{
    const S_surfaceMaps maps = FindSurfaceMaps(texture, true);
    if (!maps.normal && !maps.specular)
        return;
    if (texture->deviceTexture)
        gfx::g_pGfx->SetSurfaceMaps(texture->deviceTexture, nullptr, nullptr, false);
    if (maps.normal)
        maps.normal->Release();
    if (maps.specular)
        maps.specular->Release();
}

}  // namespace

bool ls3d::ig::HasSurfaceMaps(const ITexture *texture)
{
    const S_surfaceMaps maps = FindSurfaceMaps(texture, false);
    return maps.normal || maps.specular;
}

void ls3d::ig::ReleaseSurfaceMaps()
{
    for (;;) {
        const ITexture *texture;
        {
            std::lock_guard<std::mutex> lock(g_surfaceMapsLock);
            if (g_surfaceMaps.empty())
                return;
            texture = g_surfaceMaps.begin()->first;
        }
        DropSurfaceMaps(texture);
    }
}

// 0x10073720 (The original leaves the size, format, color key, level count and stream record
// unset until Create; the port starts them at 0.)
ITexture::ITexture()
    : id(0), pad06(0), deviceTexture(nullptr), lockedSurface(nullptr), loaded(false), refCount(1), fileName(nullptr),
      alphaFileName(nullptr), width(0), height(0), format(D3DFMT_UNKNOWN), flags(0), requestedFlags(0), colorKey(0),
      pixels(nullptr), levels(0), pad3A(0), memorySize(0), stream(nullptr)
{
    pad11[0] = pad11[1] = pad11[2] = 0;
}

// 0x10073760
int __stdcall ITexture::Release()
{
    const int refs = --refCount;
    if (refs < 0) {
        dbgPrintf("!! m_RefCount  ITexture this:0x%x", this);
        ReportError(I3DERR_NOTINITIALIZED, kSevError, "ITexture: m_refCount<0", reinterpret_cast<uintptr_t>(this));
        return 0;
    }
    if (!refs) {
        Close();
        ::operator delete(this);
    }
    return refs;
}

// 0x100737c0
HRESULT __stdcall ITexture::Duplicate(const ITexture *source)
{
    Close();
    if (!source || !source->loaded)
        return 0;
    flags = source->flags;
    requestedFlags = source->requestedFlags;
    if (source->fileName) {
        ::operator delete(fileName);
        const size_t len = std::strlen(source->fileName) + 1;
        fileName = static_cast<char *>(::operator new(len, std::nothrow));
        if (!fileName) {
            ReportError(I3DERR_OUTOFMEM, kSevFatal);
            return I3DERR_OUTOFMEM;
        }
        std::memcpy(fileName, source->fileName, len);
    }
    if (source->alphaFileName) {
        ::operator delete(alphaFileName);
        const size_t len = std::strlen(source->alphaFileName) + 1;
        alphaFileName = static_cast<char *>(::operator new(len, std::nothrow));
        if (!alphaFileName) {
            ReportError(I3DERR_OUTOFMEM, kSevFatal);
            return I3DERR_OUTOFMEM;
        }
        std::memcpy(alphaFileName, source->alphaFileName, len);
    }
    width = source->width;
    height = source->height;
    colorKey = source->colorKey;
    if (source->pixels) {
        const size_t size = (flags & ITC_PIXEL_MASK) ? (width * height + 7) / 8 : static_cast<size_t>(width) * height * 4;
        pixels = static_cast<uint8_t *>(::operator new(size, std::nothrow));
        if (!pixels)
            return I3DERR_OUTOFMEM;
        std::memcpy(pixels, source->pixels, size);
    }
    levels = source->levels;
    memorySize = source->memorySize;
    // (format is not copied, as in the original.)
    D3DSURFACE_DESC desc;
    gfx::g_pGfx->GetLevelDesc(source->deviceTexture, 0, &desc);
    gfx::g_pGfx->CreateTexture(width, height, levels, 0, desc.Format, D3DPOOL_MANAGED, &deviceTexture);
    for (int level = levels; level--;) {
        gfx::Surface *from, *to;
        gfx::g_pGfx->GetSurfaceLevel(source->deviceTexture, level, &from);
        gfx::g_pGfx->GetSurfaceLevel(deviceTexture, level, &to);
        gfx::g_pGfx->CopyRects(from, nullptr, 0, to, nullptr);
        gfx::g_pGfx->Release(from);
        gfx::g_pGfx->Release(to);
    }
    if (S_surfaceMaps maps = FindSurfaceMaps(source, false); deviceTexture && (maps.normal || maps.specular)) {
        if (maps.normal)
            ++maps.normal->refCount;
        if (maps.specular)
            ++maps.specular->refCount;
        GiveSurfaceMaps(this, maps);
    }
    AddToList(g_uncachedTextures, this);
    loaded = true;
    Preload();
    return 0;
}

// 0x10073a60
HRESULT __stdcall ITexture::Reload()
{
    dbgPrintf("ITexture::Reload() - WAS NOT IMPLEMENTED !");
    return I3DERR_UNSUPPORTED;
}

// 0x10073a80
HRESULT __stdcall ITexture::Create(const char *name, const char *alphaName, uint32_t createFlags, int widthParam,
                                   int heightParam, int levelsParam)
{
    Close();
    flags = createFlags;
    requestedFlags = createFlags;

    // ---- streamed: only a record for the texture thread
    if (flags & ITC_STREAMED) {
        if (name && !CopyBaseName(name, &fileName))
            goto out_of_memory;
        if (alphaName && !CopyBaseName(alphaName, &alphaFileName))
            goto out_of_memory;
        if (!tex::StreamAdd(this, name, flags))
            return I3DERR_GENERIC;
        loaded = true;
        AddToList(g_cachedTextures, this);
        return 0;
    }

    // ---- .dds: the file's own format and levels
    if (name) {
        const char *ext = std::strrchr(name, '.');
        if (ext && (ext[1] == 'd' || ext[1] == 'D'))
            return CreateFromDds(name);
    }
    return CreateFromImage(name, alphaName, widthParam, heightParam, levelsParam);

out_of_memory:
    ReportError(I3DERR_OUTOFMEM, kSevFatal);
    return I3DERR_OUTOFMEM;
}

// 0x10076ae0
HRESULT __stdcall ITexture::Close()
{
    Unlock();
    DropSurfaceMaps(this);
    if (flags & ITC_STREAMED) {
        tex::StreamRemove(this);
        stream = nullptr;
        deviceTexture = nullptr;                // (a staging texture of the thread's pools)
    }
    ::operator delete(pixels);
    pixels = nullptr;
    width = 0;
    height = 0;
    format = D3DFMT_UNKNOWN;
    flags = 0;
    colorKey = 0;
    memorySize = 0;
    ::operator delete(fileName);
    fileName = nullptr;
    ::operator delete(alphaFileName);
    alphaFileName = nullptr;
    g_cachedTextures.RemoveSwap(this);
    g_uncachedTextures.RemoveSwap(this);
    HRESULT refs = 0;
    if (deviceTexture) {
        refs = static_cast<HRESULT>(gfx::g_pGfx->Release(deviceTexture));
        deviceTexture = nullptr;
    }
    loaded = false;
    return refs;
}

// 0x10076c20
void *__stdcall ITexture::Lock(const RECT *rect, int *pitch, int level)
{
    if (lockedSurface)
        return nullptr;
    gfx::g_pGfx->GetSurfaceLevel(deviceTexture, level & 0xffff, &lockedSurface);
    D3DLOCKED_RECT lr;
    gfx::g_pGfx->LockRect(lockedSurface, &lr, rect, 0);
    *pitch = lr.Pitch;
    return lr.pBits;
}

// 0x10076c80
HRESULT __stdcall ITexture::Unlock()
{
    if (lockedSurface) {
        gfx::g_pGfx->UnlockRect(lockedSurface);
        gfx::g_pGfx->Release(lockedSurface);
        lockedSurface = nullptr;
    }
    return 0;
}

// 0x10076cb0
HRESULT __stdcall ITexture::Preload()
{
    const bool scene = g_inScene;
    if (!scene)
        gfx::g_pGfx->BeginScene();
    if (g_rs.vertexShader != 6) {
        g_rs.vertexShader = 6;
        gfx::g_pGfx->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1);
    }
    gfx::g_pGfx->SetTexture(0, deviceTexture);
    gfx::g_pGfx->DrawPrimitiveUP(D3DPT_POINTLIST, 1, &g_preloadPoint, sizeof(S_tlVertex));
    if (!scene)
        gfx::g_pGfx->EndScene();
    return 0;
}

// 0x10076d90
bool __stdcall ITexture::Fill(const RECT *rect, D3DCOLOR color, int level)
{
    D3DSURFACE_DESC desc;
    if (gfx::g_pGfx->GetLevelDesc(deviceTexture, level & 0xffff, &desc) < 0)
        return false;
    int pitch;
    uint8_t *bits = static_cast<uint8_t *>(Lock(rect, &pitch, level));
    if (!bits)
        return false;
    const uint32_t w = rect ? rect->right - rect->left : desc.Width;
    const uint32_t h = rect ? rect->bottom - rect->top : desc.Height;
    switch (format) {
    case D3DFMT_R8G8B8:
        // (Written R, G, B: the reverse of the format's byte order, as in the original.)
        for (uint32_t y = 0; y < h; ++y, bits += pitch) {
            for (uint32_t x = 0; x < w; ++x) {
                bits[x * 3] = static_cast<uint8_t>(color >> 16);
                bits[x * 3 + 1] = static_cast<uint8_t>(color >> 8);
                bits[x * 3 + 2] = static_cast<uint8_t>(color);
            }
        }
        break;
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
        for (uint32_t y = 0; y < h; ++y, bits += pitch) {
            for (uint32_t x = 0; x < w; ++x)
                reinterpret_cast<uint32_t *>(bits)[x] = color;
        }
        break;
    case D3DFMT_R5G6B5:
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A1R5G5B5:
    case D3DFMT_A4R4G4B4:
        // (The low 16 bits of the colour as they are.)
        for (uint32_t y = 0; y < h; ++y, bits += pitch) {
            for (uint32_t x = 0; x < w; ++x)
                reinterpret_cast<uint16_t *>(bits)[x] = static_cast<uint16_t>(color);
        }
        break;
    case D3DFMT_L8:
        // The original writes red, green and blue into three planes of desc.Width * desc.Height
        // bytes, the last two past the end of the 8-bit surface; the port writes the first only.
        for (uint32_t i = 0; i < w * h; ++i)
            bits[i] = static_cast<uint8_t>(color >> 16);
        break;
    default:
        Unlock();
        return false;
    }
    Unlock();
    return true;
}

// 0x10077160
bool __stdcall ITexture::DrawRect(int left, int top, int right, int bottom, D3DCOLOR topLeft, D3DCOLOR topRight,
                                  D3DCOLOR bottomLeft, D3DCOLOR bottomRight)
{
    const RECT screen = {0, 0, g_pIGraph->ScrnX(), g_pIGraph->ScrnY()};
    const RECT rc = {left, top, right, bottom};
    RECT visible;
    if (!IntersectRect(&visible, &rc, &screen))
        return true;                        // (off the screen: nothing to draw, which succeeds)
    g_rectQuad[0].x = static_cast<float>(left);
    g_rectQuad[0].y = static_cast<float>(top);
    g_rectQuad[0].diffuse = topLeft;
    g_rectQuad[1].x = static_cast<float>(right);
    g_rectQuad[1].y = g_rectQuad[0].y;
    g_rectQuad[1].diffuse = topRight;
    g_rectQuad[2].x = g_rectQuad[0].x;
    g_rectQuad[2].y = static_cast<float>(bottom);
    g_rectQuad[2].diffuse = bottomLeft;
    g_rectQuad[3].x = g_rectQuad[1].x;
    g_rectQuad[3].y = g_rectQuad[2].y;
    g_rectQuad[3].diffuse = bottomRight;
    g_pIGraph->SetTexture(this, 0);
    gfx::g_pGfx->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    gfx::g_pGfx->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    if (g_pIGraph->DrawPrimitive(IGP_TRIANGLESTRIP, 2, g_rectQuad, IGV_TRANSFORMED) < 0)
        return false;
    gfx::g_pGfx->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    gfx::g_pGfx->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    return true;
}

// 0x10076fe0
bool __stdcall ITexture::Draw(int x, int y)
{
    const RECT rc = {x, y, x + width, y + height};
    const RECT screen = {0, 0, g_pIGraph->ScrnX(), g_pIGraph->ScrnY()};
    RECT visible;
    if (!IntersectRect(&visible, &rc, &screen))
        return true;                        // (off the screen: nothing to draw, which succeeds)
    g_drawQuad[0].x = static_cast<float>(x);
    g_drawQuad[0].y = static_cast<float>(y);
    g_drawQuad[1].x = static_cast<float>(width) + g_drawQuad[0].x;
    g_drawQuad[1].y = g_drawQuad[0].y;
    g_drawQuad[2].x = g_drawQuad[0].x;
    g_drawQuad[2].y = static_cast<float>(height) + g_drawQuad[0].y;
    g_drawQuad[3].x = static_cast<float>(width) + g_drawQuad[0].x;
    g_drawQuad[3].y = static_cast<float>(height) + g_drawQuad[0].y;
    g_pIGraph->SetTexture(this, 0);
    gfx::g_pGfx->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    gfx::g_pGfx->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    if (g_pIGraph->DrawPrimitive(IGP_TRIANGLESTRIP, 2, g_drawQuad, IGV_TRANSFORMED) < 0)
        return false;
    gfx::g_pGfx->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    gfx::g_pGfx->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    return true;
}

// 0x100772e0
bool __stdcall ITexture::SaveToTGA(const char *name)
{
    if (format == D3DFMT_DXT1 || format == D3DFMT_DXT2 || format == D3DFMT_DXT3 || format == D3DFMT_DXT4 ||
        format == D3DFMT_DXT5) {
        dbgPrintf("!! ITexture::SaveToTGA() - Cannot create file %s  Compresed pixel format isn't supported", name);
        return false;
    }
    uint8_t header[0x12] = {};
    header[2] = 2;
    switch (format) {
    case D3DFMT_R8G8B8:
    case D3DFMT_L8: header[0x10] = 24; break;
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    case D3DFMT_A4R4G4B4: header[0x10] = 32; break;
    case D3DFMT_R5G6B5:
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A1R5G5B5: header[0x10] = 16; break;
    default: break;
    }
    const int16_t w = static_cast<int16_t>(width), h = static_cast<int16_t>(height);
    std::memcpy(header + 0xc, &w, 2);
    std::memcpy(header + 0xe, &h, 2);
    const int file = dtaOpenWrite(name, 0x10000);
    if (file < 0) {
        dbgPrintf("!! ITexture::SaveToTGA() - Cannot create file %s", name);
        return false;
    }
    dtaWrite(file, header, sizeof header);
    int pitch;
    const uint8_t *bits = static_cast<const uint8_t *>(Lock(nullptr, &pitch, 0));
    if (!bits) {
        dbgPrintf("!! ITexture::SaveToTGA() - Cannot lock texture");
        dtaClose(file);                         // (left open by the original)
        return false;
    }
    const int rowBytes = (static_cast<int8_t>(header[0x10]) / 8) * w;
    const uint8_t *row = bits + (h - 1) * pitch;
    if (format == D3DFMT_R5G6B5) {
        uint16_t *line = static_cast<uint16_t *>(::operator new(w * 2));
        for (int y = h; y; --y, row -= pitch) {
            const uint16_t *p = reinterpret_cast<const uint16_t *>(row);
            for (int x = w; x--;)
                line[x] = static_cast<uint16_t>((p[x] >> 1 & 0x7fe0) | (p[x] & 0x1f));
            dtaWrite(file, line, rowBytes);
        }
        ::operator delete(line);
    } else if (format == D3DFMT_A4R4G4B4) {
        uint32_t *line = static_cast<uint32_t *>(::operator new(w * 4));
        for (int y = h; y; --y, row -= pitch) {
            const uint16_t *p = reinterpret_cast<const uint16_t *>(row);
            for (int x = w; x--;) {
                const uint32_t v = p[x];
                line[x] = ((((v & 0xfffff000) << 4 | (v & 0xf00)) << 4 | (v & 0xf0)) << 4 | (v & 0xf)) << 4;
            }
            dtaWrite(file, line, rowBytes);
        }
        ::operator delete(line);
    } else {
        for (int y = h; y; --y, row -= pitch)
            dtaWrite(file, row, rowBytes);
    }
    dtaClose(file);
    Unlock();
    return true;
}

// ---------------------------------------------------------------- Create, .dds

HRESULT ITexture::CreateFromDds(const char *name)
{
    if (!CopyBaseName(name, &fileName)) {
        ReportError(I3DERR_OUTOFMEM, kSevFatal);
        return I3DERR_OUTOFMEM;
    }
    const int file = dtaOpen(name, false);
    if (file < 0)
        return I3DERR_NOFILE;
    uint8_t header[dds::kHeaderSize] = {};
    dtaRead(file, header, sizeof header);
    if (std::memcmp(header, "DDS ", 4)) {
        dtaClose(file);
        return I3DERR_FILECORRUPTED;
    }
    dds::S_file dds;
    if (dds::ReadHeader(header, 0, false, &dds)) {
        dtaClose(file);
        return I3DERR_BADTEXTUREFORMAT;
    }
    // The flags as the original leaves them for a file that is asked for by its own name.
    uint32_t f = flags & 0xfffe197f;
    f = dds.levelsGiven ? f | ITC_MIPMAP : f & ~ITC_MIPMAP;
    if ((f & ITC_ALPHA_1BIT) && (f & ITC_KEEP_PIXELS))
        f |= ITC_PIXEL_MASK;
    switch (dds.pixels) {
    case dds::PIXELS_BGRA:
        f |= ITC_TRUECOLOR;
        break;
    case dds::PIXELS_BUMP:
        f &= 0xfeffeff7;
        [[fallthrough]];
    case dds::PIXELS_565:
    case dds::PIXELS_X1555:
        f &= ~(ITC_SOURCE_ALPHA | ITC_USE_ALPHA | ITC_ALPHA_1BIT);
        break;
    case dds::PIXELS_4444:
        f &= ~ITC_ALPHA_1BIT;
        break;
    case dds::PIXELS_BC1:
        f |= ITC_COMPRESS;
        break;
    case dds::PIXELS_BC2:
    case dds::PIXELS_BC3:
        f = (f | ITC_COMPRESS) & ~ITC_ALPHA_1BIT;
        break;
    default:
        break;
    }
    flags = f;
    const char *why;
    return FillFromDds(file, dds, false, &why);
}

// (Port enhancement, LS3DF.ini DdsTextures) The .dds that takes the place of the picture `picture` (dds_file.h): the texture
// has the picture's names, so that it is found again as it was asked for. I3DERR_NOFILE when there is no such file; every
// failure leaves the texture to be created from the picture.
HRESULT ITexture::CreateReplacement(const char *picture, const char *opacity, uint32_t asked)
{
    char name[0x200];
    if (!dds::ReplacementName(picture, opacity, name, sizeof name))
        return I3DERR_NOFILE;
    const int file = dtaOpen(name, false);
    if (file < 0) {
        // (One for the picture alone is not taken: its alpha need not be this opacity map.)
        char alone[0x200];
        static std::set<std::string> said;
        if (opacity && dds::ReplacementName(picture, nullptr, alone, sizeof alone)) {
            const int other = dtaOpen(alone, false);
            if (other >= 0) {
                dtaClose(other);
                if (said.insert(name).second)
                    EnhancementLog("DdsTextures: %s is not used with the opacity map %s: that takes %s", alone, opacity, name);
            }
        }
        return I3DERR_NOFILE;
    }
    const char *why = nullptr;
    uint8_t header[dds::kHeaderSize] = {};
    dds::S_file dds;
    const int size = dtaSeek(file, 0, SEEK_END);
    dtaSeek(file, 0, SEEK_SET);
    if (dtaRead(file, header, sizeof header) != static_cast<int>(sizeof header))
        why = "it is shorter than its header says";
    else
        why = dds::ReadHeader(header, size, true, &dds);
    if (!why && (dds.width > static_cast<uint32_t>(g_maxTextureWidth) || dds.height > static_cast<uint32_t>(g_maxTextureHeight)))
        why = "the graphics card takes no texture of its size";
    if (!why && dds.pixels == dds::PIXELS_BC5)
        why = "BC5 has two colors only: it is for normal maps";
    HRESULT hr = I3DERR_BADTEXTUREFORMAT;
    if (why) {
        dtaClose(file);
    } else {
        Close();
        // (The picture's bits a pixel: an alpha of its own is asked for of pictures that have none.)
        uint16_t w, h;
        uint8_t bits = 0;
        if ((asked & ITC_SOURCE_ALPHA) && g_pIGraph->GetImageInfo(picture, &w, &h, &bits, 0, nullptr) < 0)
            bits = 0;
        requestedFlags = asked;
        flags = dds::ReplacementFlags(asked, bits, opacity != nullptr, dds);
        if (!CopyBaseName(picture, &fileName) || (opacity && !CopyBaseName(opacity, &alphaFileName))) {
            dtaClose(file);
            Close();
            ReportError(I3DERR_OUTOFMEM, kSevFatal);
            return I3DERR_OUTOFMEM;
        }
        hr = FillFromDds(file, dds, true, &why);
        if (hr >= 0) {
            // (BC1 has one bit of alpha: enough for a map that is only black and white.)
            if (opacity && !dds::HasAlpha(dds) && dds.pixels != dds::PIXELS_BC1)
                EnhancementLog("DdsTextures: %s has no alpha, but its picture has an opacity map: it is drawn solid", name);
            return hr;
        }
        Close();
    }
    EnhancementLog("DdsTextures: %s is not used, but its picture: %s", name, why);
    return hr;
}

// (Port enhancement, LS3DF.ini SurfaceMaps) The texture as the map in the file `name`; I3DERR_NOFILE when there is none.
// `alpha`: whether the file has one.
HRESULT ITexture::CreateSurfaceMap(const char *name, bool *alpha)
{
    const int file = dtaOpen(name, false);
    if (file < 0)
        return I3DERR_NOFILE;
    const char *why = nullptr;
    uint8_t header[dds::kHeaderSize] = {};
    dds::S_file dds;
    const int size = dtaSeek(file, 0, SEEK_END);
    dtaSeek(file, 0, SEEK_SET);
    if (dtaRead(file, header, sizeof header) != static_cast<int>(sizeof header))
        why = "it is shorter than its header says";
    else
        why = dds::ReadHeader(header, size, true, &dds);
    if (!why && (dds.width > static_cast<uint32_t>(g_maxTextureWidth) || dds.height > static_cast<uint32_t>(g_maxTextureHeight)))
        why = "the graphics card takes no texture of its size";
    HRESULT hr = I3DERR_BADTEXTUREFORMAT;
    if (why) {
        dtaClose(file);
    } else {
        flags = requestedFlags = ITC_SURFACE_MAP;
        if (!CopyBaseName(name, &fileName)) {
            dtaClose(file);
            ReportError(I3DERR_OUTOFMEM, kSevFatal);
            return I3DERR_OUTOFMEM;
        }
        *alpha = dds::HasAlpha(dds);
        hr = FillFromDds(file, dds, true, &why);
        if (hr >= 0)
            return hr;
    }
    static std::set<std::string> said;
    if (said.insert(name).second)
        EnhancementLog("SurfaceMaps: %s is not used: %s", name, why);
    return hr;
}

void ITexture::LoadSurfaceMaps(const char *picture)
{
    if (!deviceTexture)
        return;
    const auto load = [picture](const char *map, bool *alpha) -> ITexture * {
        char name[0x200];
        if (!dds::SurfaceMapName(picture, map, name, sizeof name))
            return nullptr;
        // (Shared by the textures made from the same picture in different ways.)
        const char *const slash = std::strrchr(name, '\\');
        for (int i = g_cachedTextures.Size(); i--;) {
            ITexture *const t = g_cachedTextures[i];
            if (t->requestedFlags == ITC_SURFACE_MAP && t->fileName && !StrICmp(t->fileName, slash ? slash + 1 : name)) {
                ++t->refCount;
                *alpha = (t->flags & ITC_SOURCE_ALPHA) != 0;
                return t;
            }
        }
        ITexture *const t = g_pIGraph->CreateITexture();
        if (!t)
            return nullptr;
        if (t->CreateSurfaceMap(name, alpha) < 0) {
            t->Release();
            return nullptr;
        }
        if (*alpha)
            t->flags |= ITC_SOURCE_ALPHA;
        return t;
    };
    S_surfaceMaps maps;
    bool unused = false;
    maps.normal = load(dds::kNormalMap, &unused);
    maps.specular = load(dds::kSpecularMap, &maps.gloss);
    if (maps.normal || maps.specular)
        GiveSurfaceMaps(this, maps);
}

// The texture and its levels from the file, whose header has been read; closes it. `complete`: every level has to be read
// whole. On failure `why` says what it was.
HRESULT ITexture::FillFromDds(int file, const dds::S_file &dds, bool complete, const char **why)
{
    width = static_cast<uint16_t>(dds.width);
    height = static_cast<uint16_t>(dds.height);
    levels = static_cast<uint16_t>(dds.levels);
    colorKey = 0;
    switch (dds.pixels) {
    case dds::PIXELS_BUMP_LUMINANCE:
    case dds::PIXELS_BUMP: format = g_fmtBump; break;
    case dds::PIXELS_BGRA: format = g_fmtTrueColor; break;
    case dds::PIXELS_565: format = g_fmt16Bit; break;
    case dds::PIXELS_X1555:
    case dds::PIXELS_1555: format = g_fmt1BitAlpha; break;
    case dds::PIXELS_4444: format = g_fmtAlpha; break;
    case dds::PIXELS_BC1: format = g_fmtDxt1; break;
    case dds::PIXELS_BC2: format = g_fmtDxt3; break;
    case dds::PIXELS_BC3: format = g_fmtDxt5; break;
    case dds::PIXELS_BC5: format = g_fmtBc5; break;
    }
    *why = "the graphics card does not take its format";
    // (The device's formats may be others than the file's: 16 bits a pixel in another order.)
    if (complete && ((dds.pixels == dds::PIXELS_565 && format != D3DFMT_R5G6B5) ||
                     ((dds.pixels == dds::PIXELS_1555 || dds.pixels == dds::PIXELS_X1555) && format != D3DFMT_A1R5G5B5) ||
                     (dds.pixels == dds::PIXELS_4444 && format != D3DFMT_A4R4G4B4) || format == D3DFMT_UNKNOWN)) {
        dtaClose(file);
        return I3DERR_BADTEXTUREFORMAT;
    }
    if (gfx::g_pGfx->CreateTexture(width, height, levels, 0, format, D3DPOOL_MANAGED, &deviceTexture) < 0) {
        dtaClose(file);
        return I3DERR_GENERIC;
    }
    *why = "it cannot be read";
    memorySize = 0;
    for (int level = 0; level < levels; ++level) {
        gfx::Surface *surface;
        D3DSURFACE_DESC desc;
        D3DLOCKED_RECT lr;
        if (gfx::g_pGfx->GetSurfaceLevel(deviceTexture, level, &surface) < 0) {
            dtaClose(file);
            Close();
            return I3DERR_GENERIC;
        }
        if (gfx::g_pGfx->GetDesc(surface, &desc) < 0 || gfx::g_pGfx->LockRect(surface, &lr, nullptr, 0) < 0) {
            gfx::g_pGfx->Release(surface);      // (leaked by the original)
            dtaClose(file);
            Close();
            return I3DERR_GENERIC;
        }
        memorySize += desc.Size;
        auto *const bits = static_cast<uint8_t *>(lr.pBits);
        const int read = dtaRead(file, bits, desc.Size);
        if (complete && (read != static_cast<int>(desc.Size) || desc.Size != dds::LevelSize(dds, level))) {
            gfx::g_pGfx->UnlockRect(surface);
            gfx::g_pGfx->Release(surface);
            dtaClose(file);
            Close();
            return I3DERR_FILECORRUPTED;
        }
        if (dds.pixels == dds::PIXELS_BGRA && (dds.swapRedBlue || dds.noAlpha)) {
            for (uint32_t i = 0; i + 4 <= desc.Size; i += 4) {
                if (dds.swapRedBlue)
                    std::swap(bits[i], bits[i + 2]);
                if (dds.noAlpha)
                    bits[i + 3] = 0xff;
            }
        } else if (complete && dds.pixels == dds::PIXELS_X1555) {
            for (uint32_t i = 1; i < desc.Size; i += 2)
                bits[i] |= 0x80;
        }
        if (level == 0 && (flags & ITC_KEEP_PIXELS)) {
            pixels = static_cast<uint8_t *>(::operator new(static_cast<size_t>(width) * height * 4, std::nothrow));
            if (!pixels) {
                gfx::g_pGfx->UnlockRect(surface);
                gfx::g_pGfx->Release(surface);
                dtaClose(file);
                Close();
                return I3DERR_OUTOFMEM;
            }
            std::memset(pixels, 0, static_cast<size_t>(width) * height * 4);   // (uninitialised for other formats)
            DecodeDdsPixels(format, bits, pixels, width, height);
            if (flags & ITC_PIXEL_MASK) {
                uint8_t *mask = MakeAlphaMask(pixels, width * height);
                if (!mask) {
                    gfx::g_pGfx->UnlockRect(surface);
                    gfx::g_pGfx->Release(surface);
                    dtaClose(file);
                    Close();
                    return I3DERR_OUTOFMEM;
                }
                ::operator delete(pixels);
                pixels = mask;
            }
        }
        gfx::g_pGfx->UnlockRect(surface);
        gfx::g_pGfx->Release(surface);
    }
    dtaClose(file);
    AddToList((flags & ITC_NOCACHE) ? g_uncachedTextures : g_cachedTextures, this);
    loaded = true;
    Preload();
    return 0;
}

// ---------------------------------------------------------------- Create, images

HRESULT ITexture::CreateFromImage(const char *name, const char *alphaName, int widthParam, int heightParam,
                                  int levelsParam)
{
    // The loaded images (globals of the original, 0x100d2600 / 0x100d2b80 / 0x100d2bb8 ...).
    BITMAPINFOHEADER info = {};                 // .biXPelsPerMeter holds the row pitch
    BITMAPINFOHEADER alphaInfo = {};
    uint8_t *bits = nullptr;
    uint32_t *palette = nullptr;
    uint8_t *alphaBits = nullptr;
    uint32_t *alphaPalette = nullptr;
    uint8_t *gray = nullptr;                    // the opacity map, 8 bits per pixel
    int grayBack = 0;                           // bytes back from the end of a gray row to the previous one
    int rowBack = 0;                            // the same for the image rows
    FILETIME fileTime = {}, alphaTime = {};
    auto freeImages = [&]() {
        ::operator delete(bits);
        ::operator delete(palette);
        ::operator delete(alphaBits);
        ::operator delete(alphaPalette);
        ::operator delete(gray);
        bits = alphaBits = gray = nullptr;
        palette = alphaPalette = nullptr;
    };

    if (flags & ITC_FROM_MEMORY) {
        flags |= ITC_NOCACHE;
        if (!name)
            return I3DERR_INVALIDPARAMS;
        const BITMAPINFOHEADER *src = static_cast<const BITMAPINFOHEADER *>(static_cast<const void *>(name));
        width = static_cast<uint16_t>(static_cast<uint16_t>(widthParam) ? widthParam : src->biWidth);
        height = static_cast<uint16_t>(static_cast<uint16_t>(heightParam) ? heightParam : src->biHeight);
        FitTextureSize(width, height, flags, &width, &height);
        if (!tex::LoadImage(name, 0, 0, flags, &bits, &palette, &info, true, nullptr, -1))
            return I3DERR_FILECORRUPTED;
    } else if (name) {
        flags &= ~ITC_EMPTY;
        if (!CopyBaseName(name, &fileName)) {
            ReportError(I3DERR_OUTOFMEM, kSevFatal);
            return I3DERR_OUTOFMEM;
        }
        int handle = -1;
        uint8_t bitDepth = 0;
        const HRESULT hr = g_pIGraph->GetImageInfo(name, &width, &height, &bitDepth, 0, &handle);
        if (hr < 0) {
            Close();
            return hr;
        }
        if (flags & ITC_SOURCE_ALPHA) {
            if (bitDepth == 8 || bitDepth == 24)
                flags &= ~ITC_SOURCE_ALPHA;
            if (bitDepth == 16)
                flags |= ITC_ALPHA_1BIT;
        }
        if (static_cast<uint16_t>(widthParam))
            width = static_cast<uint16_t>(widthParam);
        if (static_cast<uint16_t>(heightParam))
            height = static_cast<uint16_t>(heightParam);
        if (!(flags & ITC_NORESIZE))
            FitTextureSize(width, height, flags, &width, &height);
        if (!tex::LoadImage(name, 0, 0, flags, &bits, &palette, &info, false, &fileTime, handle)) {
            Close();
            return I3DERR_FILECORRUPTED;
        }
    } else {
        if (!(flags & ITC_EMPTY)) {
            dbgPrintf("ITexture::Create() - Warning! Neither Texture nor Alpha was specified, but ITC_EMPTY wasn't used!");
            flags |= ITC_EMPTY;
        }
        width = static_cast<uint16_t>(widthParam);
        height = static_cast<uint16_t>(heightParam);
        if (!(flags & ITC_NORESIZE))
            FitTextureSize(width, height, flags, &width, &height);
    }
    rowBack = (info.biBitCount >> 3) * info.biWidth + info.biXPelsPerMeter;

    // ---- the opacity map, as 8-bit gray
    if (alphaName && *alphaName && !(flags & ITC_USE_ALPHA)) {
        dbgPrintf("ITexture::Create() - Warning! AlphaName was specified, but ITC_USE_ALPHA wasn't! (%s, %s)", name,
                  alphaName);
        flags |= ITC_USE_ALPHA;
    }
    if (flags & ITC_USE_ALPHA) {
        if (alphaName) {
            if (!CopyBaseName(alphaName, &alphaFileName)) {
                ReportError(I3DERR_OUTOFMEM, kSevFatal);
                return I3DERR_OUTOFMEM;
            }
            if (!tex::LoadImage(alphaName, info.biWidth, info.biHeight, flags, &alphaBits, &alphaPalette, &alphaInfo,
                                false, &alphaTime, -1)) {
                Close();
                freeImages();
                return I3DERR_NOADDITIONALFILE;
            }
            grayBack = alphaInfo.biXPelsPerMeter * 2;
            gray = static_cast<uint8_t *>(::operator new(alphaInfo.biHeight * alphaInfo.biXPelsPerMeter, std::nothrow));
            if (!gray) {
                Close();
                freeImages();
                return I3DERR_OUTOFMEM;
            }
            // Luminance (77 R + 154 G + 25 B) / 256, read without row padding.
            auto luma = [](uint8_t r, uint8_t g, uint8_t b) {
                return static_cast<uint8_t>(((r + g * 2) * 0x4d + b * 0x19) >> 8);
            };
            const int count = alphaInfo.biWidth * alphaInfo.biHeight;
            switch (alphaInfo.biBitCount >> 3) {
            case 1: {
                const uint8_t *pal = reinterpret_cast<const uint8_t *>(alphaPalette);
                for (int i = 0; i < count; ++i) {
                    const uint8_t *e = pal + alphaBits[i] * 4;
                    gray[i] = luma(e[2], e[1], e[0]);
                }
                break;
            }
            case 3:
                for (int i = 0; i < count; ++i)
                    gray[i] = luma(alphaBits[i * 3 + 2], alphaBits[i * 3 + 1], alphaBits[i * 3]);
                break;
            default:
                // (The message shows the colour image's numbers, as in the original.)
                dbgPrintf("IImage::Create() - Unsuppoted ALPHA source file %i bit [ %i(%i), %i ] format. Only 8,24 bit "
                          "are supported ! : %s",
                          info.biBitCount, info.biWidth, info.biBitCount * info.biWidth / 8, info.biHeight, alphaName);
                Close();
                freeImages();
                return I3DERR_BADTEXTUREFORMAT;
            }
            alphaInfo.biBitCount = 8;
            alphaInfo.biXPelsPerMeter = alphaInfo.biWidth;
            grayBack = alphaInfo.biWidth * 2;
            ::operator delete(alphaBits);
            alphaBits = nullptr;
            ::operator delete(alphaPalette);
            alphaPalette = nullptr;
        } else if (!(flags & ITC_EMPTY)) {
            flags &= ~ITC_USE_ALPHA;
            dbgPrintf("ITexture::Create() - Warning! ITC_USE_ALPHA specified, but ( AlphaName == NULL ) !!  %s", name);
        }
    }

    // (Port enhancement, LS3DF.ini TrueColorTextures: a texture from an image file in A8R8G8B8.
    // Not empty or memory textures: their owners may write pixels in the format they asked for.)
    if (Enhancements().trueColorTextures && name && !(flags & ITC_FROM_MEMORY))
        flags |= ITC_TRUECOLOR;

    // ---- the texture format; `kind`: 0 uncompressed, 1 DXT1, 2 DXT1 with 1-bit alpha, 3 DXT3
    D3DFORMAT staging = D3DFMT_UNKNOWN;         // the uncompressed format compressed from
    int kind = 0;
    D3DFORMAT fmt;
    auto alphaFormat = [&]() {
        if ((flags & ITC_COMPRESS) && g_fmtDxt3) {
            staging = g_fmtAlpha;
            kind = 3;
            return g_fmtDxt3;
        }
        return g_fmtAlpha;
    };
    if ((flags & ITC_TRUECOLOR) && g_fmtTrueColor) {
        fmt = g_fmtTrueColor;
    } else {
        flags &= ~ITC_TRUECOLOR;
        const bool oneBit = (flags & ITC_ALPHA_1BIT) != 0;
        if ((flags & (ITC_SOURCE_ALPHA | ITC_USE_ALPHA)) && !oneBit) {
            fmt = alphaFormat();
        } else if (oneBit) {
            if (flags & ITC_MIPMAP) {
                fmt = alphaFormat();            // filtered levels need more than one alpha bit
            } else if ((flags & ITC_COMPRESS) && g_fmtDxt1) {
                staging = g_fmt1BitAlpha;
                kind = 2;
                fmt = g_fmtDxt1;
            } else {
                fmt = g_fmt1BitAlpha;
            }
        } else if ((flags & ITC_COMPRESS) && g_fmtDxt1) {
            staging = g_fmt1BitAlpha;
            kind = 1;
            fmt = g_fmtDxt1;
        } else {
            fmt = g_fmt16Bit;
        }
    }
    format = fmt;
    const int wantLevels = static_cast<uint16_t>((flags & ITC_MIPMAP) ? levelsParam : 1);
    // (The original does not check this call.)
    if (gfx::g_pGfx->CreateTexture(width, height, wantLevels, 0, fmt, D3DPOOL_MANAGED, &deviceTexture) < 0 ||
        !deviceTexture) {
        Close();
        freeImages();
        return I3DERR_GENERIC;
    }
    levels = static_cast<uint16_t>(gfx::g_pGfx->GetLevelCount(deviceTexture));

    auto finishFromCache = [&]() {
        loaded = true;
        AddToList((flags & ITC_NOCACHE) ? g_uncachedTextures : g_cachedTextures, this);
        ::operator delete(bits);
        ::operator delete(palette);
        bits = nullptr;
        palette = nullptr;
        Preload();
        return 0;
    };
    // An earlier load's compressed / converted levels. (The DXT3 file name uses the opacity map's
    // path here and only its name below, as in the original.)
    if (!(flags & (ITC_FROM_MEMORY | ITC_KEEP_PIXELS | ITC_EMPTY))) {
        bool cached = false;
        if (kind == 1)
            cached = LoadDxtCache(this, name, nullptr, 1);
        else if (kind > 1)
            cached = LoadDxtCache(this, name, alphaName, kind);
        else if (fmt == D3DFMT_R5G6B5 || fmt == D3DFMT_X1R5G5B5 || fmt == D3DFMT_A1R5G5B5)
            cached = LoadTexCache(this, name);
        if (cached) {
            ::operator delete(gray);            // (leaked by the original)
            return finishFromCache();
        }
    }

    // ---- the image as 32-bit BGRA, top row first (the sources are bottom-up)
    if (!(flags & ITC_EMPTY)) {
        pixels = static_cast<uint8_t *>(::operator new(static_cast<size_t>(info.biHeight) * info.biWidth * 4,
                                                       std::nothrow));
        if (!pixels) {
            Close();
            freeImages();
            return I3DERR_OUTOFMEM;
        }
        colorKey = 0;
        const int w = info.biWidth, h = info.biHeight;
        const int pitch = info.biXPelsPerMeter;
        uint8_t *out = pixels;
        const uint8_t *alpha = gray ? gray + (alphaInfo.biHeight - 1) * alphaInfo.biWidth : nullptr;
        switch (info.biBitCount) {
        case 8: {
            const uint8_t *pal = reinterpret_cast<const uint8_t *>(palette);
            bool known;
            const uint32_t key = KeyColor(fmt, pal[2], pal[1], pal[0], &known);
            if (known)
                colorKey = key;
            const uint8_t *src = bits + (h - 1) * pitch;
            for (int y = h; y; --y) {
                for (int x = 0; x < w; ++x, ++src, out += 4) {
                    const uint8_t *e = pal + *src * 4;
                    out[0] = e[0];
                    out[1] = e[1];
                    out[2] = e[2];
                    if (alpha) {
                        out[3] = *alpha++;
                    } else if (flags & ITC_ALPHA_1BIT) {
                        const uint32_t c = KeyColor(fmt, e[2], e[1], e[0], &known);
                        out[3] = c == colorKey ? 0 : 0xff;
                    } else {
                        out[3] = 0xff;
                    }
                }
                src -= rowBack;
                if (alpha)
                    alpha -= grayBack;
            }
            break;
        }
        case 16: {
            const uint8_t *src = bits + (h - 1) * pitch;
            for (int y = h; y; --y) {
                const uint16_t *p = reinterpret_cast<const uint16_t *>(src);
                for (int x = 0; x < w; ++x, out += 4) {
                    const uint16_t c = p[x];
                    out[0] = static_cast<uint8_t>(c << 3);
                    out[1] = static_cast<uint8_t>(c >> 2) & 0xf8;
                    out[2] = static_cast<uint8_t>(c >> 7) & 0xf8;
                    if (flags & ITC_SOURCE_ALPHA)
                        out[3] = (c & 0x8000) ? 0xff : 0;
                    else if (alpha)
                        out[3] = *alpha++;
                    else if (flags & ITC_ALPHA_1BIT)
                        out[3] = c == colorKey ? 0 : 0xff;
                    else
                        out[3] = 0xff;
                }
                src += w * 2 - rowBack;
                if (alpha)
                    alpha -= grayBack;
            }
            break;
        }
        case 24: {
            const uint8_t *src = bits + (h - 1) * pitch;
            for (int y = h; y; --y) {
                for (int x = 0; x < w; ++x, src += 3, out += 4) {
                    out[0] = src[0];
                    out[1] = src[1];
                    out[2] = src[2];
                    if (alpha)
                        out[3] = *alpha++;
                    else if (flags & ITC_ALPHA_1BIT)
                        out[3] = src[0] == colorKey ? 0 : 0xff;   // (the blue byte against the key)
                    else
                        out[3] = 0xff;
                }
                src -= rowBack;
                if (alpha)
                    alpha -= grayBack;
            }
            break;
        }
        case 32: {
            const uint8_t *src = bits + (h - 1) * pitch;
            for (int y = h; y; --y) {
                for (int x = 0; x < w; ++x, src += 4, out += 4) {
                    out[0] = src[0];
                    out[1] = src[1];
                    out[2] = src[2];
                    if (flags & ITC_SOURCE_ALPHA)
                        out[3] = src[3];
                    else if (alpha)
                        out[3] = *alpha++;
                    else if (flags & ITC_ALPHA_1BIT)
                        out[3] = src[0] == colorKey ? 0 : 0xff;
                    else
                        out[3] = 0xff;
                }
                src -= rowBack;
                if (alpha)
                    alpha -= grayBack;
            }
            break;
        }
        default:
            dbgPrintf("IImage::Create() - Unsuppoted source file %i bit [ %i(%i), %i ] format. Only 8,16,24,32 bit are "
                      "supported ! : %s",
                      info.biBitCount, w, info.biBitCount * w / 8, h, name);
            Close();
            freeImages();
            return I3DERR_BADTEXTUREFORMAT;
        }
        freeImages();
        // Scaled to the texture size (box filter).
        if (width != info.biWidth || height != info.biHeight) {
            uint8_t *resized = nullptr;
            g_pIGraph->ResizeImage(info.biWidth, info.biHeight, info.biWidth * 4, pixels, width, height, width * 4,
                                   &resized, 4, true);
            ::operator delete(pixels);
            pixels = resized;
        }
    }

    // A compressed file of an earlier load, now with the opacity map's name. (For an empty
    // texture the original would take strlen of the missing name.)
    if (!(flags & ITC_FROM_MEMORY) && kind >= 1 && name && LoadDxtCache(this, name, alphaFileName, kind)) {
        loaded = true;
        AddToList((flags & ITC_NOCACHE) ? g_uncachedTextures : g_cachedTextures, this);
        Preload();
        return 0;
    }

    // ---- the levels: converted (and compressed through a staging texture), mip maps filtered
    int rowBytes = width * 4;
    int levelW = width, levelH = height;
    uint8_t *cur = nullptr, *next = nullptr;
    if (!(flags & ITC_EMPTY) && levels > 1) {
        cur = static_cast<uint8_t *>(::operator new(static_cast<size_t>(width) * height * 4, std::nothrow));
        if (!cur) {
            Close();
            return I3DERR_GENERIC;
        }
        std::memcpy(cur, pixels, static_cast<size_t>(width) * height * 4);
        // (Uninitialised in the original: the levels it does not compute.)
        next = static_cast<uint8_t *>(::operator new(static_cast<size_t>(width) * height * 2, std::nothrow));
        if (!next) {
            Close();
            ::operator delete(cur);
            return I3DERR_OUTOFMEM;
        }
        std::memset(next, 0, static_cast<size_t>(width) * height * 2);
    }
    // (Port enhancement, LS3DF.ini ImprovedMipmaps: the levels from tex::DownsampleMip.
    // A colour key with mip levels is drawn blended (I3D_material::TextureFlags), so its levels keep the
    // averaged alpha: the alpha is how opaque it is drawn. Scaled to keep the coverage of an alpha test,
    // they faded as the camera went away: a flag drawn opaque was a quarter opaque one level down.
    // LS3DF.ini ColorKeyMipmaps: those drawn alpha-tested instead are uploaded on or off with level 0's
    // coverage, from a copy: the next level is made from the unscaled one. Level 0's alpha is on or off,
    // so any reference gives its coverage, and the levels do the same: a mission's reference is set
    // after its textures load.)
    const bool improvedMips = Enhancements().mipmaps && cur;
    const bool keyMips = improvedMips && (flags & ITC_KEY_MIPS) && (flags & ITC_ALPHA_1BIT);
    const int coverageRef = keyMips ? 128 : 0;
    const double coverage = coverageRef ? tex::AlphaCoverage(pixels, width, height, coverageRef) : 0.0;
    uint8_t *scaled = nullptr;
    if (coverageRef) {
        scaled = static_cast<uint8_t *>(::operator new(static_cast<size_t>(width) * height * 2, std::nothrow));
        if (!scaled) {
            Close();
            ::operator delete(cur);
            ::operator delete(next);
            return I3DERR_OUTOFMEM;
        }
    }
    gfx::Texture *stage = nullptr;
    auto fail = [&](HRESULT hr) {
        if (stage)
            gfx::g_pGfx->Release(stage);
        Close();
        ::operator delete(cur);
        ::operator delete(next);
        ::operator delete(scaled);
        return hr;
    };
    if (!(flags & ITC_EMPTY) && staging) {
        if (gfx::g_pGfx->CreateTexture(width, height, wantLevels, 0, staging, D3DPOOL_MANAGED, &stage) < 0)
            return fail(I3DERR_GENERIC);
    }
    for (int level = 0; level < levels; ++level) {
        gfx::Surface *surface;
        if (gfx::g_pGfx->GetSurfaceLevel(deviceTexture, level, &surface) < 0)
            return fail(I3DERR_GENERIC);
        D3DSURFACE_DESC desc;
        if (gfx::g_pGfx->GetDesc(surface, &desc) < 0) {
            gfx::g_pGfx->Release(surface);
            return fail(I3DERR_GENERIC);
        }
        memorySize += desc.Size;
        if (!(flags & ITC_EMPTY)) {
            const uint8_t *image = pixels;
            if (level) {
                if (improvedMips)
                    tex::DownsampleMip(cur, levelW, levelH, next);
                else
                    Downsample(cur, levelW, levelH, rowBytes, next);
                levelW = levelW >> 1 ? levelW >> 1 : 1;
                levelH = levelH >> 1 ? levelH >> 1 : 1;
                rowBytes >>= 1;
                image = next;
                if (scaled) {
                    std::memcpy(scaled, next, static_cast<size_t>(levelW) * levelH * 4);
                    tex::BinaryAlphaToCoverage(scaled, levelW, levelH, coverage);
                    image = scaled;
                }
            }
            bool ok;
            if (stage) {
                gfx::Surface *stageSurface;
                if (gfx::g_pGfx->GetSurfaceLevel(stage, level, &stageSurface) < 0) {
                    gfx::g_pGfx->Release(surface);
                    return fail(I3DERR_GENERIC);
                }
                ok = tex::WriteSurface(this, image, stageSurface, levelW, levelH, 0);
                tex::CompressSurface(name, kind, stageSurface, surface);
                gfx::g_pGfx->Release(stageSurface);
            } else {
                ok = tex::WriteSurface(this, image, surface, levelW, levelH, kind);
            }
            if (level) {
                uint8_t *t = cur;
                cur = next;
                next = t;
            }
            if (!ok) {
                gfx::g_pGfx->Release(surface);
                return fail(I3DERR_GENERIC);
            }
        }
        gfx::g_pGfx->Release(surface);
    }

    if (flags & ITC_EMPTY) {
        if (flags & ITC_CLEAR)
            Fill(nullptr, 0, 0);
        AddToList(g_uncachedTextures, this);
        loaded = true;
        return 0;
    }
    if (!(flags & ITC_KEEP_PIXELS)) {
        ::operator delete(pixels);
        pixels = nullptr;
    }
    if (stage)
        gfx::g_pGfx->Release(stage);
    ::operator delete(cur);
    ::operator delete(next);
    ::operator delete(scaled);
    AddToList((flags & ITC_NOCACHE) ? g_uncachedTextures : g_cachedTextures, this);
    loaded = true;
    Preload();

    // Cache files for the next load.
    if (!(flags & ITC_FROM_MEMORY)) {
        char cacheName[0x100];
        if (kind >= 1) {
            CacheFileName(this, name, alphaFileName, kind, true, cacheName);
            WriteCache(this, cacheName, "DXT", kDxtCacheVersion, &fileTime, fmt == D3DFMT_DXT3 ? &alphaTime : nullptr);
        } else if (fmt == D3DFMT_R5G6B5 || fmt == D3DFMT_X1R5G5B5 || fmt == D3DFMT_A1R5G5B5) {
            CacheFileName(this, name, nullptr, 0, false, cacheName);
            WriteCache(this, cacheName, "TEX", kTexCacheVersion, &fileTime, nullptr);
        }
    }
    return 0;
}
