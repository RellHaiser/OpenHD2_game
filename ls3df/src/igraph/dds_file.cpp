// .dds files without a device (dds_file.h).
#include "igraph/dds_file.h"

#include <cstring>

#include "igraph/itexture.h"

namespace ls3d::dds {

namespace {

constexpr uint32_t FourCC(char a, char b, char c, char d)
{
    return static_cast<uint32_t>(static_cast<uint8_t>(a)) | static_cast<uint32_t>(static_cast<uint8_t>(b)) << 8 |
           static_cast<uint32_t>(static_cast<uint8_t>(c)) << 16 | static_cast<uint32_t>(static_cast<uint8_t>(d)) << 24;
}

constexpr uint32_t kMaxSide = 0xffff;           // (ITexture::width)

constexpr uint32_t DDSD_MIPMAPCOUNT_ = 0x20000;
constexpr uint32_t DDPF_ALPHAPIXELS_ = 0x1, DDPF_FOURCC_ = 0x4, DDPF_RGB_ = 0x40, DDPF_BUMPDUDV_ = 0x80000;
constexpr uint32_t DDSCAPS2_CUBEMAP_ = 0xfe00, DDSCAPS2_VOLUME_ = 0x200000;

const char kUnknownPixels[] = "its pixel format is not supported (BC1, BC2, BC3, 32 and 16 bits are)";
const char kDx10[] = "it is saved with a DX10 header (BC7 and others), which is not supported (BC1, BC2 and BC3 are, as DXT1, DXT3 and DXT5)";

uint32_t MaxLevels(uint32_t width, uint32_t height)
{
    uint32_t levels = 1;
    for (uint32_t side = width > height ? width : height; side > 1; side >>= 1)
        ++levels;
    return levels;
}

bool IsBlockCompressed(E_pixels pixels) { return pixels >= PIXELS_BC1; }

// The part of `path` after its last separator.
const char *BaseName(const char *path)
{
    const char *base = path;
    for (const char *p = path; *p; ++p)
        if (*p == '\\' || *p == '/')
            base = p + 1;
    return base;
}

// The characters of `name` before its extension, its last '.' (all of them without one).
size_t StemLength(const char *name)
{
    const char *const dot = std::strrchr(name, '.');
    return dot ? static_cast<size_t>(dot - name) : std::strlen(name);
}

bool HasExtension(const char *name, const char *extension)
{
    const char *const dot = std::strrchr(name, '.');
    if (!dot)
        return false;
    for (size_t i = 0;; ++i) {
        const char c = dot[1 + i], lower = c >= 'A' && c <= 'Z' ? static_cast<char>(c + 0x20) : c;
        if (lower != extension[i])
            return false;
        if (!c)
            return true;
    }
}

}  // namespace

const char *ReadHeader(const uint8_t *header, int64_t fileSize, bool replacement, S_file *out)
{
    uint32_t dds[kHeaderSize / 4];
    std::memcpy(dds, header, sizeof dds);
    if (dds[0] != FourCC('D', 'D', 'S', ' '))
        return "it is not a .dds file";
    const uint32_t flags = dds[2], pfFlags = dds[20], fourCC = dds[21], bitCount = dds[22];
    const uint32_t rMask = dds[23], gMask = dds[24], bMask = dds[25], aMask = dds[26], caps2 = dds[28];
    if (replacement && (dds[1] != 124 || dds[19] != 32))
        return "its header is damaged";
    S_file f;
    f.height = dds[3];
    f.width = dds[4];
    if (!f.width || !f.height || f.width > kMaxSide || f.height > kMaxSide)
        return "its size cannot be";
    if (replacement && (caps2 & (DDSCAPS2_CUBEMAP_ | DDSCAPS2_VOLUME_)))
        return "it is a cube map or a volume";
    f.levelsGiven = (flags & DDSD_MIPMAPCOUNT_) != 0;
    if (f.levelsGiven) {
        const uint32_t most = MaxLevels(f.width, f.height);
        f.levels = dds[7] < 1 ? 1 : dds[7] > most ? most : dds[7];
    }

    if (pfFlags & DDPF_BUMPDUDV_) {
        if (bitCount != 16 || gMask != 0xff00)
            return kUnknownPixels;
        f.pixels = PIXELS_BUMP_LUMINANCE;
    } else if (pfFlags & DDPF_RGB_) {
        if (bitCount == 32) {
            f.pixels = PIXELS_BGRA;
            const bool rgba = rMask == 0xff && gMask == 0xff00 && bMask == 0xff0000;
            if (replacement && !rgba && (rMask != 0xff0000 || gMask != 0xff00 || bMask != 0xff))
                return kUnknownPixels;
            if (replacement && aMask && aMask != 0xff000000)
                return kUnknownPixels;
            f.swapRedBlue = replacement && rgba;
            f.noAlpha = replacement && (!(pfFlags & DDPF_ALPHAPIXELS_) || !aMask);
        } else if (bitCount == 16) {
            if (aMask == 0) {
                f.pixels = gMask == 0x7e0 ? PIXELS_565 : gMask == 0xff00 ? PIXELS_BUMP : PIXELS_X1555;
                f.noAlpha = true;
            } else if (aMask == 0x8000) {
                f.pixels = PIXELS_1555;
            } else if (aMask == 0xf000) {
                f.pixels = PIXELS_4444;
            } else {
                return kUnknownPixels;
            }
            // (The channels in another order: other colours.)
            const uint32_t masks[3] = {f.pixels == PIXELS_565 ? 0xf800u : f.pixels == PIXELS_4444 ? 0xf00u : 0x7c00u,
                                       f.pixels == PIXELS_565 ? 0x7e0u : f.pixels == PIXELS_4444 ? 0xf0u : 0x3e0u, f.pixels == PIXELS_4444 ? 0xfu : 0x1fu};
            if (replacement && (rMask != masks[0] || gMask != masks[1] || bMask != masks[2]))
                return kUnknownPixels;
        } else {
            return kUnknownPixels;
        }
    } else if (pfFlags & DDPF_FOURCC_) {
        if (fourCC == FourCC('D', 'X', 'T', '1'))
            f.pixels = PIXELS_BC1;
        else if (fourCC == FourCC('D', 'X', 'T', '3'))
            f.pixels = PIXELS_BC2;
        else if (fourCC == FourCC('D', 'X', 'T', '5'))
            f.pixels = PIXELS_BC3;
        else if (replacement && (fourCC == FourCC('A', 'T', 'I', '2') || fourCC == FourCC('B', 'C', '5', 'U')))
            f.pixels = PIXELS_BC5;
        else
            return fourCC == FourCC('D', 'X', '1', '0') ? kDx10 : kUnknownPixels;
    } else {
        return kUnknownPixels;
    }

    if (replacement) {
        if (f.pixels == PIXELS_BUMP || f.pixels == PIXELS_BUMP_LUMINANCE)
            return kUnknownPixels;
        // (Direct3D 12 takes no other sizes of level 0; the smaller levels are what they are.)
        if (IsBlockCompressed(f.pixels) && ((f.width | f.height) & 3))
            return "its width and height have to be multiples of 4 with BC1, BC2, BC3 and BC5";
        int64_t need = kHeaderSize;
        for (uint32_t level = 0; level < f.levels; ++level)
            need += static_cast<int64_t>(LevelSize(f, level));
        if (fileSize < need)
            return "it is shorter than its header says";
    }
    *out = f;
    return nullptr;
}

bool HasAlpha(const S_file &file)
{
    if (file.noAlpha)
        return false;
    return file.pixels == PIXELS_BGRA || file.pixels == PIXELS_1555 || file.pixels == PIXELS_4444 || file.pixels == PIXELS_BC2 ||
           file.pixels == PIXELS_BC3;
}

uint64_t LevelSize(const S_file &file, uint32_t level)
{
    const uint64_t w = file.width >> level ? file.width >> level : 1, h = file.height >> level ? file.height >> level : 1;
    if (IsBlockCompressed(file.pixels))
        return ((w + 3) / 4) * ((h + 3) / 4) * (file.pixels == PIXELS_BC1 ? 8 : 16);
    return w * h * (file.pixels == PIXELS_BGRA ? 4 : 2);
}

bool ReplacementName(const char *picture, const char *opacity, char *out, size_t size)
{
    if (!picture || (!HasExtension(picture, "bmp") && !HasExtension(picture, "tga")))
        return false;
    const size_t stem = StemLength(picture);
    const char *const map = opacity && *opacity ? BaseName(opacity) : nullptr;
    const size_t mapStem = map ? StemLength(map) : 0;
    const char extension[] = ".dds";
    if (stem + (map ? 1 + mapStem : 0) + sizeof extension > size)
        return false;
    std::memcpy(out, picture, stem);
    char *end = out + stem;
    if (map) {
        *end++ = '_';
        std::memcpy(end, map, mapStem);
        end += mapStem;
    }
    std::memcpy(end, extension, sizeof extension);
    return true;
}

bool SurfaceMapName(const char *picture, const char *map, char *out, size_t size)
{
    if (!picture || (!HasExtension(picture, "bmp") && !HasExtension(picture, "tga") && !HasExtension(picture, "dds")))
        return false;
    const size_t stem = StemLength(picture);
    const char *const suffixes[] = {kNormalMap, kSpecularMap};
    for (const char *suffix : suffixes) {
        // (A map has no maps.)
        const size_t length = std::strlen(suffix);
        size_t same = 0;
        while (same < length && same < stem) {
            const char c = picture[stem - 1 - same];
            if ((c >= 'A' && c <= 'Z' ? static_cast<char>(c + 0x20) : c) != suffix[length - 1 - same])
                break;
            ++same;
        }
        if (same == length)
            return false;
    }
    const char extension[] = ".dds";
    const size_t length = std::strlen(map);
    if (stem + length + sizeof extension > size)
        return false;
    std::memcpy(out, picture, stem);
    std::memcpy(out + stem, map, length);
    std::memcpy(out + stem + length, extension, sizeof extension);
    return true;
}

uint32_t ReplacementFlags(uint32_t asked, int pictureBits, bool opacity, const S_file &file)
{
    // How the picture would have been converted does not count: the file has its own format and levels.
    uint32_t flags = asked & ~(ITC_DDS_IGNORED | ITC_CLEAR | ITC_EMPTY | ITC_DEFAULT | ITC_PIXEL_MASK);
    if (IsBlockCompressed(file.pixels))
        flags |= ITC_COMPRESS;
    else if (file.pixels == PIXELS_BGRA)
        flags |= ITC_TRUECOLOR;
    if (!opacity)
        flags &= ~ITC_USE_ALPHA;                // (as the picture's: it is asked for without a name too)
    // An alpha of the picture's own: only 32 bits have one, and 16 bits a key (ITexture::CreateFromImage). A decal of 24 bits is
    // asked for with it like all others, and would become blended.
    if (flags & ITC_SOURCE_ALPHA) {
        if (pictureBits == 8 || pictureBits == 24)
            flags &= ~ITC_SOURCE_ALPHA;
        else if (pictureBits == 16)
            flags |= ITC_ALPHA_1BIT;
        else if (!pictureBits && !HasAlpha(file))
            flags &= ~ITC_SOURCE_ALPHA;
    }
    if (!(flags & ITC_ALPHA_1BIT)) {
        if (file.levels > 1)
            flags |= ITC_MIPMAP;
        return flags;
    }
    // A colour key: drawn blended when levels were asked for without ITC_KEY_MIPS, else alpha-tested, whatever levels
    // the file has (I3D_material::SetTexture).
    if (asked & ITC_MIPMAP)
        flags |= ITC_MIPMAP | (asked & ITC_KEY_MIPS);
    else
        flags |= ITC_KEY_MIPS | (file.levels > 1 ? ITC_MIPMAP : 0u);
    return flags;
}

}  // namespace ls3d::dds
