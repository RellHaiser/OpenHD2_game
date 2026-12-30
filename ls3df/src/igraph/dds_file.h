// (Port) .dds files without a device: the header read and checked, and the rules for a .dds that takes the place of a
// picture (LS3DF.ini DdsTextures, IGraph::LoadTexture): its name, and the ITC_* flags of the texture made from it. And the
// names of a texture's normal and specular maps (LS3DF.ini SurfaceMaps).
#pragma once

#include <cstddef>
#include <cstdint>

namespace ls3d::dds {

constexpr int kHeaderSize = 0x80;               // "DDS " and DDSURFACEDESC2

// What the file's pixels are.
enum E_pixels : uint8_t {
    PIXELS_BUMP_LUMINANCE,                      // 16 bits, said to be DDPF_BUMPDUDV: V8U8
    PIXELS_BUMP,                                // 16 bits, said to be RGB, with V8U8's green mask
    PIXELS_BGRA,                                // 32 bits
    PIXELS_565,
    PIXELS_X1555,
    PIXELS_1555,
    PIXELS_4444,
    PIXELS_BC1,
    PIXELS_BC2,
    PIXELS_BC3,
    PIXELS_BC5,                                 // two channels: a normal map's x and y (replacement files only)
};

struct S_file {
    uint32_t width = 0, height = 0;
    uint32_t levels = 1;                        // at least 1, at most as many as the size has
    bool levelsGiven = false;                   // the header gives a level count (DDSD_MIPMAPCOUNT)
    E_pixels pixels = PIXELS_BGRA;
    bool swapRedBlue = false;                   // PIXELS_BGRA stored as RGBA
    bool noAlpha = false;                       // the bits of an alpha are there and mean nothing: opaque
};

// Reads the header (kHeaderSize bytes). Null when it is a texture that can be made, else why not.
// `replacement`: a file that takes a picture's place, which is there if it is refused. So everything that is not a plain
// texture as it should be is: sizes a device may not take, other pixels than those above, too few bytes (`fileSize`).
// A file that a material names itself is taken as the original does, but for a size of 0 and level counts that cannot be: its 32
// bits are BGRA with an alpha whatever its masks say (swapRedBlue and noAlpha are for replacements).
const char *ReadHeader(const uint8_t *header, int64_t fileSize, bool replacement, S_file *out);

// Whether the file's pixels have an alpha of their own (BC1's single bit is not counted: any BC1 file may have it).
bool HasAlpha(const S_file &file);

// The size of a level in bytes.
uint64_t LevelSize(const S_file &file, uint32_t level);

// The name of the .dds that takes the place of the picture `picture` (.bmp, .tga; a path): the same path as .dds. With an
// opacity map (`opacity`, a path or a name; null: none) the two names joined, "wall.bmp" and "wallA.bmp": "wall_wallA.dds", as
// the engine names its own compressed copies. False when the picture is neither, or the name does not fit.
bool ReplacementName(const char *picture, const char *opacity, char *out, size_t size);

// LS3DF.ini SurfaceMaps: the maps of the texture `picture` (.bmp, .tga, .dds; a path) are beside it, "wall.bmp"'s
// "wall_normal.dds" and "wall_specular.dds". False when it is none of these, is such a map itself, or the name does not fit.
constexpr char kNormalMap[] = "_normal", kSpecularMap[] = "_specular";
bool SurfaceMapName(const char *picture, const char *map, char *out, size_t size);

// The flags (ITC_*) of a texture made from such a file, from those asked for. Materials and the drawing go by them, so they
// say what the picture's would (I3D_material::SetTexture makes a material's own flags from them). `pictureBits`: the picture's
// bits a pixel (0: there is no picture); `opacity`: an opacity map is named.
uint32_t ReplacementFlags(uint32_t asked, int pictureBits, bool opacity, const S_file &file);

}  // namespace ls3d::dds
