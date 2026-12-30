// (Port enhancement, LS3DF.ini LightmapDirections; a prototype.) Where the light of the lightmaps comes from, so that walls
// and ground with a normal or a specular map (SurfaceMaps) can be lit by it. The lightmaps have only the light's colour. The
// lamps they were baked from are still in the missions, so the light at each texel is computed again (LightmapLightAt, with
// its shadows), and its direction kept in a texture laid out as the lightmap atlas:
// red, green and blue are a vector in world space (128: 0, 255: 1) towards the light, as long as the share of the stored light
// that comes from there. Ambient light has no direction, and where the light computed is not the stored one (a level baked with
// other lamps than it has now, a door moved since) the vector fades to 0: the lightmap as it is.
// What was computed is kept on disk (direction_store.h) and read the next time. So it must not depend on what stands where
// for the moment: where a model takes light that the stored one has, the light is computed without the models.
// Some levels were baked with another sun and ambient light than those linked to their sector now (Arctic3): what fits samples of
// a sector's lightmaps best is taken.
// Only for what is drawn with maps, a few milliseconds a frame, so a surface has its bumps shortly after it is first seen.
#pragma once

#include <cstdint>

class I3D_frame;
class I3D_scene;
class ITexture;

namespace ls3d::i3d {

struct S_lightmapLevel;

// S_lightmapLevel::directions.
enum : uint8_t {
    LMDIR_NONE = 0,                         // nothing kept, or done
    LMDIR_KEPT = 1,                         // the patches are kept until it is drawn with maps
    LMDIR_WANTED = 2,                       // to be computed
};

// A level is drawn with maps: its directions are wanted.
void WantDirections(S_lightmapLevel *l);
// Whether the option is on and the backend can draw with it.
bool LightDirectionsOn();
// A level read from the lightmap file, before S_lightmapLevel::Build lets go of its texels: `indices`, three lightmap
// vertices a face, all face groups' one after the other.
void KeepForDirections(S_lightmapLevel *l, const I3D_frame *owner, int level, const uint16_t *indices, uint32_t numIndices);
// The level is freed.
void ForgetDirections(S_lightmapLevel *l);
// An atlas texture is about to go; a part of it is free again.
void ForgetAtlasDirections(ITexture *atlas);
void ClearAtlasDirections(ITexture *atlas, int x, int y, int width, int height);
// Computes some of what is wanted (before a frame is rendered: it traces rays through `scene`).
void ComputeLightDirections(I3D_scene *scene);

}  // namespace ls3d::i3d
