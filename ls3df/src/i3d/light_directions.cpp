// See light_directions.h.
#include "i3d/light_directions.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <unordered_map>
#include <vector>

#include "core/enhance.h"
#include "gfx/gfx.h"
#include "i3d/direction_store.h"
#include "i3d/driver.h"
#include "i3d/light.h"
#include "i3d/litobject.h"
#include "i3d/material.h"
#include "i3d/mesh.h"
#include "i3d/render_helpers.h"
#include "i3d/scene.h"
#include "i3d/sector.h"
#include "igraph/igraph.h"
#include "igraph/igraph_state.h"
#include "igraph/itexture.h"
#include "platform/module.h"

namespace ls3d::i3d {

namespace {

// The time a frame gives to it.
constexpr double kBudgetMs = 3.0;
// How far a channel of the light computed may be off the stored one (of 255): up to the first it counts whole, from the
// second not at all.
constexpr float kMatches = 12.0f, kDiffers = 40.0f;
// The samples a sector's sun and ambient light are chosen by, and those that already tell that the linked ones are right.
constexpr int kSamples = 256, kFewSamples = 64;

using Clock = std::chrono::steady_clock;

// A mesh level's vertex.
struct S_vertex {
    S_vector pos;
    S_vector normal;
    float u, v;
};
static_assert(sizeof(S_vertex) == 0x20);

struct S_keptPart {
    int width, height;                      // 3 x 3 without texels: of one colour
    uint32_t color;                         // 0xAARRGGBB
    std::vector<uint8_t> texels;            // BGR
};

struct S_face {
    uint16_t v[3];                          // lightmap vertices
    const I3D_material *material;
};

// A level whose directions are to be computed, patch by patch, row by row.
struct S_kept {
    const I3D_lit_object *object;
    int level;
    std::vector<S_keptPart> parts;
    std::vector<S_lightmapUV> uvs;          // in the patches
    std::vector<uint16_t> indices;
    std::vector<std::vector<S_face>> faces; // each patch's (made when it starts)
    size_t part = 0;
    int row = 0, column = 0;
    std::vector<int> owner;                 // the running patch's: each texel's face (-1: none)
    std::vector<uint32_t> out;              // ... and its texels
    std::vector<uint32_t> all;              // all patches', one after the other (made when the level starts)
    size_t done = 0;                        // ... those of the patches before the running one
    S_vector low, high;                     // the box around the level in world space
    bool looked = false;                    // it is not in the store
    uint64_t surface = 0, lights = 0;       // the key it is stored by: hashes of the surface, and of the lamps at the start
};

struct S_result {
    S_vector direction{0.0f, 0.0f, 0.0f};
    float share = 0.0f;
};

// What nothing is known of: no direction.
constexpr uint32_t kNone = 0xff808080;

// The scene's suns and ambient lights for lightmaps, linked to a sector or not, on or off (found again each frame).
struct S_candidates {
    std::vector<I3D_light *> suns, ambients;
};

// Which of them a sector's lightmaps were baked with, by samples.
struct S_choice {
    std::vector<S_lightmapLevel *> levels;  // the sector's, to take samples from
    int tried = 0, samples = 0;
    int linked = 0;                         // samples the sector's own lights match
    std::vector<int> matches;               // ... those of each pair: (sun + 1) * (ambients + 1) + ambient + 1 (0: none)
    bool done = false, other = false;       // other: the pair below, not the linked ones
    int sun = -1, ambient = -1;
};

std::unordered_map<S_lightmapLevel *, S_kept> g_kept;
S_candidates g_candidates;
std::unordered_map<uint64_t, S_choice> g_choices;
// The lights of the running level where they are not its sector's (LightAt), else null.
const std::vector<I3D_light *> *g_lightsNow = nullptr;
std::vector<S_lightmapLevel *> g_wanted;
std::unordered_map<ITexture *, ITexture *> g_atlases;    // an atlas texture's directions

float Luminance(const S_vector &c) { return 0.3f * c.x + 0.6f * c.y + 0.1f * c.z; }

uint32_t Pack(const S_result &r)
{
    const auto axis = [&r](float v) { return static_cast<uint32_t>(std::clamp(v * r.share, -1.0f, 1.0f) * 127.0f + 128.5f); };
    return 0xff000000 | axis(r.direction.x) << 16 | axis(r.direction.y) << 8 | axis(r.direction.z);
}

// The light at a place of a face (`b`: its corners' weights) against the stored colour (BGR).
S_result LightAt(const S_kept &k, const S_lightmapLevel &l, const S_vertex *vertices, const S_face &face, const float b[3],
                 const uint8_t *stored, I3D_scene *scene)
{
    S_vector pos(0.0f, 0.0f, 0.0f), normal(0.0f, 0.0f, 0.0f);
    for (int c = 0; c < 3; ++c) {
        const S_vertex &v = vertices[l.vertexMap[face.v[c]].vertex];
        pos += v.pos * b[c];
        normal += v.normal * b[c];
    }
    auto *object = const_cast<I3D_lit_object *>(k.object);
    const S_matrix &m = (object->visualFlags & VISF_WORLD_SPACE) ? kIdentityMatrix : object->GetMatrix();
    pos = pos * m;
    normal = normal.RotateByMatrix(m);
    const float length = std::sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    if (!(length > 1e-6f))
        return {};
    normal = normal * (1.0f / length);
    S_vector color;
    S_lightmapDirection direct;
    direct.lights = g_lightsNow;
    bool blocked = false;
    LightmapLightAt(color, pos, normal, face.material, scene, LMCONS_SHADOWS, &blocked, object, k.level, &direct);
    const auto level = [](float v) { return std::clamp(v, 0.0f, 2.0f) * 127.5f; };
    // A vehicle or a soldier there now, not when the lightmap was made: the light without them.
    if (direct.behindModel && (blocked || std::max({stored[2] - level(color.x), stored[1] - level(color.y),
                                                    stored[0] - level(color.z)}) >= kMatches)) {
        direct = {};
        direct.withoutModels = true;
        direct.lights = g_lightsNow;
        blocked = false;
        LightmapLightAt(color, pos, normal, face.material, scene, LMCONS_SHADOWS, &blocked, object, k.level, &direct);
    }
    if (blocked || !(direct.light > 0.0f))
        return {};
    // How far it is off.
    const float off = std::max({std::fabs(level(color.x) - stored[2]), std::fabs(level(color.y) - stored[1]),
                                std::fabs(level(color.z) - stored[0])});
    if (off >= kDiffers)
        return {};
    const float t = std::clamp((kDiffers - off) / (kDiffers - kMatches), 0.0f, 1.0f);
    // The lights' directions by what each gives: the shorter their sum, the less it is from one side.
    const float sum = std::sqrt(direct.toward.x * direct.toward.x + direct.toward.y * direct.toward.y +
                                direct.toward.z * direct.toward.z);
    const float total = Luminance(color);
    if (!(sum > 1e-6f) || !(total > 1e-6f))
        return {};
    S_vector diffuse(ig::g_defaultMaterial.Diffuse.r, ig::g_defaultMaterial.Diffuse.g, ig::g_defaultMaterial.Diffuse.b);
    if (face.material && (face.material->matFlags & MATF_COLORS))
        diffuse = S_vector(face.material->diffuse.x, face.material->diffuse.y, face.material->diffuse.z);
    S_result r;
    r.direction = direct.toward * (1.0f / sum);
    r.share = std::min(1.0f, sum * Luminance(diffuse) / total) * (t * t * (3.0f - 2.0f * t));
    return r;
}

void MakeFaces(S_kept &k, const S_lightmapLevel &l, const I3D_mesh_level &ml)
{
    k.faces.resize(k.parts.size());
    size_t at = 0;
    const I3D_face_group *fg = ml.faceGroups;
    for (int g = 0; g < ml.numFaceGroups && fg; ++g, fg = fg->next) {
        for (int f = 0; f < fg->numFaces && at + 3 <= k.indices.size(); ++f, at += 3) {
            const S_face face = {{k.indices[at], k.indices[at + 1], k.indices[at + 2]}, fg->material};
            bool ok = true;
            for (const uint16_t v : face.v)
                ok = ok && v < k.uvs.size() && static_cast<int>(l.vertexMap[v].vertex) < ml.numVertices;
            if (ok && l.vertexMap[face.v[0]].part < k.faces.size())
                k.faces[l.vertexMap[face.v[0]].part].push_back(face);
        }
    }
    k.indices = {};
}

// The weights of a face's corners at (x, y) in its patch's texels; false for a face without area there.
bool Weights(const S_kept &k, const S_face &f, int width, int height, float x, float y, float b[3])
{
    float px[3], py[3];
    for (int c = 0; c < 3; ++c) {
        px[c] = k.uvs[f.v[c]].u * static_cast<float>(width - 1);
        py[c] = k.uvs[f.v[c]].v * static_cast<float>(height - 1);
    }
    const float d = (py[1] - py[2]) * (px[0] - px[2]) + (px[2] - px[1]) * (py[0] - py[2]);
    if (std::fabs(d) < 1e-6f)
        return false;
    b[0] = ((py[1] - py[2]) * (x - px[2]) + (px[2] - px[1]) * (y - py[2])) / d;
    b[1] = ((py[2] - py[0]) * (x - px[2]) + (px[0] - px[2]) * (y - py[2])) / d;
    b[2] = 1.0f - b[0] - b[1];
    return true;
}

// The face under each texel of the patch.
void FindOwners(S_kept &k, int width, int height)
{
    k.owner.assign(static_cast<size_t>(width) * static_cast<size_t>(height), -1);
    k.out.assign(k.owner.size(), kNone);
    const std::vector<S_face> &faces = k.faces[k.part];
    for (size_t n = 0; n < faces.size(); ++n) {
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (const uint16_t v : faces[n].v) {
            const float x = k.uvs[v].u * static_cast<float>(width - 1), y = k.uvs[v].v * static_cast<float>(height - 1);
            x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
        }
        const int left = std::max(0, static_cast<int>(std::ceil(x0))), right = std::min(width - 1, static_cast<int>(std::floor(x1)));
        const int top = std::max(0, static_cast<int>(std::ceil(y0))), bottom = std::min(height - 1, static_cast<int>(std::floor(y1)));
        for (int y = top; y <= bottom; ++y) {
            for (int x = left; x <= right; ++x) {
                float b[3];
                if (Weights(k, faces[n], width, height, static_cast<float>(x), static_cast<float>(y), b) &&
                    std::min({b[0], b[1], b[2]}) >= -0.001f)
                    k.owner[static_cast<size_t>(y) * width + x] = static_cast<int>(n);
            }
        }
    }
}

// The texels beside the faces take their neighbours' (the drawing's filter reads them at the faces' edges).
void Spread(S_kept &k, int width, int height)
{
    for (int pass = 0; pass < 2; ++pass) {
        const std::vector<int> owner = k.owner;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const size_t at = static_cast<size_t>(y) * width + x;
                for (int n = 0; owner[at] < 0 && k.owner[at] < 0 && n < 9; ++n) {
                    const int nx = x + n % 3 - 1, ny = y + n / 3 - 1;
                    if (nx < 0 || ny < 0 || nx >= width || ny >= height)
                        continue;
                    const size_t from = static_cast<size_t>(ny) * width + nx;
                    if (owner[from] >= 0) {
                        k.owner[at] = owner[from];
                        k.out[at] = k.out[from];
                    }
                }
            }
        }
    }
}

ITexture *AtlasDirections(ITexture *atlas)
{
    const auto found = g_atlases.find(atlas);
    if (found != g_atlases.end())
        return found->second;
    ITexture *t = g_pIGraph->CreateITexture();
    if (t && FAILED(t->Create(nullptr, nullptr, ITC_EMPTY | ITC_TRUECOLOR | 0x80000, atlas->width, atlas->height, 0))) {
        t->Release();
        t = nullptr;
    }
    if (t && t->format != D3DFMT_A8R8G8B8 && t->format != D3DFMT_X8R8G8B8) {
        t->Release();
        t = nullptr;
    }
    if (t) {
        t->Fill(nullptr, kNone, 0);
        gfx::g_pGfx->SetSurfaceMaps(atlas->deviceTexture, t->deviceTexture, nullptr, false);
    }
    g_atlases[atlas] = t;                   // (null: not tried again)
    return t;
}

// The texels from patch `first` up to `last` (in `all`, the first of them at `at`) into the atlas' directions.
void WritePatches(const S_kept &k, const S_lightmapLevel &l, size_t first, size_t last, size_t at)
{
    ITexture *atlas = l.lightmap ? l.lightmap->texture : nullptr;
    ITexture *t = atlas ? AtlasDirections(atlas) : nullptr;
    if (!t)
        return;
    int pitch = 0;
    auto *bits = static_cast<uint8_t *>(t->Lock(nullptr, &pitch, 0));
    if (!bits)
        return;
    for (; first < last; ++first) {
        const S_lightmapPart &p = l.parts[first];
        const bool turned = p.u >= 2.0f;
        const int x0 = static_cast<int>((turned ? p.u - 2.0f : p.u) * static_cast<float>(atlas->width) + 0.5f);
        const int y0 = static_cast<int>(p.v * static_cast<float>(atlas->height) + 0.5f);
        for (int y = 0; y < p.height; ++y) {
            for (int x = 0; x < p.width; ++x, ++at) {
                const int ax = x0 + (turned ? y : x), ay = y0 + (turned ? x : y);
                if (ax < atlas->width && ay < atlas->height)
                    reinterpret_cast<uint32_t *>(bits + ay * pitch)[ax] = k.all[at];
            }
        }
    }
    t->Unlock();
}

size_t Texels(const S_lightmapPart &p) { return p.width > 0 && p.height > 0 ? static_cast<size_t>(p.width) * p.height : 0; }

// The running patch is computed (`out`).
void PatchDone(S_kept &k, const S_lightmapLevel &l)
{
    std::copy(k.out.begin(), k.out.end(), k.all.begin() + static_cast<std::ptrdiff_t>(k.done));
    WritePatches(k, l, k.part, k.part + 1, k.done);
}

// (Values one by one: a structure's padding is not the same each time.)
template <class T>
void Add(uint64_t &hash, const T &v)
{
    static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>);
    hash = HashBytes(hash, &v, sizeof v);
}
void Add(uint64_t &hash, const S_vector &v) { Add(hash, v.x), Add(hash, v.y), Add(hash, v.z); }
void Add(uint64_t &hash, const D3DCOLORVALUE &c) { Add(hash, c.r), Add(hash, c.g), Add(hash, c.b); }
template <class T>
void AddAll(uint64_t &hash, const std::vector<T> &v)
{
    Add(hash, static_cast<uint32_t>(v.size()));
    hash = HashBytes(hash, v.data(), v.size() * sizeof(T));
}

// All of a level that its directions are computed from (before MakeFaces).
uint64_t HashSurface(S_kept &k, const S_lightmapLevel &l, const I3D_mesh_level &ml, const S_vertex *vertices)
{
    uint64_t h = kHashStart;
    auto *object = const_cast<I3D_lit_object *>(k.object);
    const S_matrix &m = (object->visualFlags & VISF_WORLD_SPACE) ? kIdentityMatrix : object->GetMatrix();
    for (int row = 0; row < 4; ++row)
        Add(h, m(row));
    for (uint32_t v = 0; v < static_cast<uint32_t>(ml.numVertices); ++v) {
        const S_vector p = vertices[v].pos * m;
        k.low = v ? S_vector(std::min(k.low.x, p.x), std::min(k.low.y, p.y), std::min(k.low.z, p.z)) : p;
        k.high = v ? S_vector(std::max(k.high.x, p.x), std::max(k.high.y, p.y), std::max(k.high.z, p.z)) : p;
    }
    Add(h, k.level);
    Add(h, static_cast<uint32_t>(ml.numVertices));
    h = HashBytes(h, vertices, sizeof(S_vertex) * static_cast<size_t>(ml.numVertices));
    static_assert(sizeof(S_lightmapUV) == 2 * sizeof(float));
    AddAll(h, k.uvs);
    AddAll(h, k.indices);
    for (size_t v = 0; v < k.uvs.size(); ++v)
        Add(h, l.vertexMap[v].vertex), Add(h, l.vertexMap[v].part);
    for (size_t p = 0; p < k.parts.size(); ++p) {
        const S_keptPart &s = k.parts[p];
        for (const int v : {s.width, s.height, static_cast<int>(l.parts[p].width), static_cast<int>(l.parts[p].height)})
            Add(h, v);
        Add(h, s.color);
        AddAll(h, s.texels);
    }
    const I3D_face_group *fg = ml.faceGroups;
    for (int g = 0; g < ml.numFaceGroups && fg; ++g, fg = fg->next) {
        Add(h, static_cast<uint32_t>(fg->numFaces));
        const I3D_material *material = fg->material;
        const bool colors = material && (material->matFlags & MATF_COLORS);
        Add(h, colors);
        if (colors) {
            for (const auto *c : {&material->diffuse, &material->ambient, &material->emissive})
                Add(h, c->x), Add(h, c->y), Add(h, c->z);
        }
    }
    Add(h, ig::g_defaultMaterial.Diffuse), Add(h, ig::g_defaultMaterial.Ambient), Add(h, ig::g_defaultMaterial.Emissive);
    return h;
}

// The lamps that LightmapLightAt takes for the level, as they are now. (Not those too far away: Arctic1 has one on a plane that
// flies about.)
uint64_t HashLights(const S_kept &k, const I3D_sector &sector)
{
    uint64_t h = kHashStart;
    for (int i = 0; i < sector.lights.Size(); ++i) {
        I3D_light &light = *sector.lights[i];
        if (!(light.mode & LIGHTMODE_LIGHTMAP) || !(light.frameFlags & FRMFLAGS_ON))
            continue;
        const S_matrix &m = light.GetMatrix();
        if (light.lightType == I3DLIGHT_POINT || light.lightType == I3DLIGHT_SPOT) {
            const S_vector &at = m(3);
            const S_vector d(at.x - std::clamp(at.x, k.low.x, k.high.x), at.y - std::clamp(at.y, k.low.y, k.high.y),
                             at.z - std::clamp(at.z, k.low.z, k.high.z));
            const float reach = light.d3dLight.Range * 1.001f + 0.01f;
            if (d.x * d.x + d.y * d.y + d.z * d.z > reach * reach)
                continue;
        }
        Add(h, light.lightType);
        Add(h, light.mode & LIGHTMODE_LMSHADOW);
        Add(h, m(2)), Add(h, m(3));
        Add(h, light.power);
        Add(h, light.effectiveColor), Add(h, light.effectiveAmbient);
        const D3DLIGHT8 &d = light.d3dLight;
        for (const float v : {d.Direction.x, d.Direction.y, d.Direction.z, d.Range, d.Attenuation0, d.Attenuation1,
                              d.Attenuation2, light.coneOuterCos, light.coneInnerCos, light.coneFalloff})
            Add(h, v);
    }
    return h;
}

// The candidates: all of them, as any may be chosen.
uint64_t HashCandidates()
{
    uint64_t h = kHashStart;
    for (I3D_light *sun : g_candidates.suns)
        Add(h, sun->effectiveColor), Add(h, sun->effectiveAmbient), Add(h, sun->GetMatrix()(2)), Add(h, sun->mode & LIGHTMODE_LMSHADOW);
    Add(h, static_cast<uint32_t>(g_candidates.suns.size()));
    for (const I3D_light *ambient : g_candidates.ambients)
        Add(h, ambient->effectiveColor);
    return h;
}

uint64_t LightsKey(const S_kept &k, const I3D_sector &sector)
{
    const uint64_t candidates = HashCandidates();
    return HashBytes(HashLights(k, sector), &candidates, sizeof candidates);
}

uint32_t __stdcall FindCandidates(I3D_frame *frame, void *)
{
    if (frame->type == FRAME_LIGHT) {
        auto *light = static_cast<I3D_light *>(frame);
        if (light->mode & LIGHTMODE_LIGHTMAP) {
            if (light->lightType == I3DLIGHT_DIRECTIONAL)
                g_candidates.suns.push_back(light);
            else if (light->lightType == I3DLIGHT_AMBIENT)
                g_candidates.ambients.push_back(light);
        }
    }
    return 0;
}

I3D_sector *SectorOf(const S_kept &k)
{
    I3D_frame *sector = k.object->parent;
    while (sector && sector->type != FRAME_SECTOR)
        sector = sector->parent;
    return static_cast<I3D_sector *>(sector);
}

// The sector's lamps: its lights but suns and ambient ones.
std::vector<I3D_light *> Lamps(const I3D_sector &sector)
{
    std::vector<I3D_light *> lamps;
    for (int i = 0; i < sector.lights.Size(); ++i) {
        I3D_light *l = sector.lights[i];
        if ((l->mode & LIGHTMODE_LIGHTMAP) && (l->frameFlags & FRMFLAGS_ON) &&
            (l->lightType == I3DLIGHT_POINT || l->lightType == I3DLIGHT_SPOT))
            lamps.push_back(l);
    }
    return lamps;
}

// A sample: some place of a level, its stored colour against the light that each pair of candidates gives there.
void Sample(S_choice &choice, const S_lightmapLevel &l, const S_kept &k, const std::vector<I3D_light *> &lamps, uint32_t random,
            I3D_scene *scene)
{
    I3D_mesh *mesh = k.object->mesh;
    I3D_mesh_level *ml = mesh ? mesh->levels[k.level] : nullptr;
    const auto *vertices = ml ? static_cast<const S_vertex *>(ml->LockVertices(1)) : nullptr;
    const size_t numFaces = k.indices.size() / 3;       // (none: the level was begun)
    if (!vertices || !numFaces || static_cast<size_t>(l.numParts) != k.parts.size())
        return;
    const size_t n = random % numFaces;
    const I3D_material *material = nullptr;
    size_t first = 0;
    const I3D_face_group *fg = ml->faceGroups;
    for (int g = 0; g < ml->numFaceGroups && fg; first += fg->numFaces, ++g, fg = fg->next) {
        if (n < first + fg->numFaces) {
            material = fg->material;
            break;
        }
    }
    // A place within the face, not on its edges.
    float b[3] = {0.1f + static_cast<float>(random >> 8 & 0xff) / 364.0f, 0.1f + static_cast<float>(random >> 16 & 0xff) / 364.0f, 0.0f};
    if (b[0] + b[1] > 0.9f)
        b[0] = 0.9f - b[0], b[1] = 0.9f - b[1];
    b[2] = 1.0f - b[0] - b[1];
    S_vector pos(0.0f, 0.0f, 0.0f), normal(0.0f, 0.0f, 0.0f);
    float u = 0.0f, v = 0.0f;
    size_t part = 0;
    for (int c = 0; c < 3; ++c) {
        const uint16_t at = k.indices[n * 3 + c];
        if (at >= k.uvs.size() || static_cast<int>(l.vertexMap[at].vertex) >= ml->numVertices)
            return;
        const S_vertex &vertex = vertices[l.vertexMap[at].vertex];
        pos += vertex.pos * b[c];
        normal += vertex.normal * b[c];
        u += k.uvs[at].u * b[c];
        v += k.uvs[at].v * b[c];
        part = l.vertexMap[at].part;
    }
    if (part >= k.parts.size())
        return;
    const S_keptPart &p = k.parts[part];
    uint8_t stored[3] = {static_cast<uint8_t>(p.color), static_cast<uint8_t>(p.color >> 8), static_cast<uint8_t>(p.color >> 16)};
    if (!p.texels.empty()) {
        const int x = std::clamp(static_cast<int>(u * static_cast<float>(p.width - 1) + 0.5f), 0, p.width - 1);
        const int y = std::clamp(static_cast<int>(v * static_cast<float>(p.height - 1) + 0.5f), 0, p.height - 1);
        std::copy_n(&p.texels[(static_cast<size_t>(y) * p.width + x) * 3], 3, stored);
    }
    auto *object = const_cast<I3D_lit_object *>(k.object);
    const S_matrix &m = (object->visualFlags & VISF_WORLD_SPACE) ? kIdentityMatrix : object->GetMatrix();
    pos = pos * m;
    normal = normal.RotateByMatrix(m);
    const float length = std::sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    if (!(length > 1e-6f))
        return;
    normal = normal * (1.0f / length);

    bool inside = false;
    const auto light = [&](const std::vector<I3D_light *> *lights) {
        S_vector color;
        S_lightmapDirection direct;
        direct.lights = lights;
        bool blocked = false;
        LightmapLightAt(color, pos, normal, material, scene, LMCONS_SHADOWS, &blocked, object, k.level, &direct);
        inside = inside || (blocked && !lights);
        // (A sun alone may count as inside where its light is only blocked: then it gives nothing.)
        return blocked ? S_vector(-1.0f, -1.0f, -1.0f) : color;
    };
    const auto matches = [&stored](const S_vector &c) {
        const auto off = [](float value, uint8_t is) { return std::fabs(std::clamp(value, 0.0f, 2.0f) * 127.5f - is); };
        return std::max({off(c.x, stored[2]), off(c.y, stored[1]), off(c.z, stored[0])}) < kMatches;
    };
    const S_vector linked = light(nullptr);
    if (inside)
        return;
    const std::vector<I3D_light *> none;
    const S_vector dark = light(&none);
    // What each gives alone.
    const auto alone = [&](I3D_light *one) {
        const std::vector<I3D_light *> lights = {one};
        const S_vector c = light(&lights);
        return c.x < 0.0f ? S_vector(0.0f, 0.0f, 0.0f) : c - dark;
    };
    S_vector base = lamps.empty() ? dark : light(&lamps);
    if (base.x < 0.0f)
        base = dark;
    std::vector<S_vector> ambients = {S_vector(0.0f, 0.0f, 0.0f)};
    for (I3D_light *a : g_candidates.ambients)
        ambients.push_back(alone(a));
    ++choice.samples;
    choice.linked += matches(linked);
    for (size_t s = 0; s <= g_candidates.suns.size(); ++s) {
        const S_vector with = s ? base + alone(g_candidates.suns[s - 1]) : base;
        for (size_t a = 0; a < ambients.size(); ++a)
            choice.matches[s * ambients.size() + a] += matches(with + ambients[a]);
    }
}

// The choice for the sector: goes on with its samples until `end`; null when it is not made yet.
const S_choice *Choose(I3D_sector &sector, I3D_scene *scene, Clock::time_point end)
{
    // (By what it depends on, so that one of a mission before is never taken for another's.)
    uint64_t key = HashCandidates();
    Add(key, reinterpret_cast<uintptr_t>(&sector));
    for (int i = 0; i < sector.lights.Size(); ++i) {
        const I3D_light &l = *sector.lights[i];
        if ((l.mode & LIGHTMODE_LIGHTMAP) && (l.lightType == I3DLIGHT_DIRECTIONAL || l.lightType == I3DLIGHT_AMBIENT))
            Add(key, l.effectiveColor), Add(key, l.frameFlags & FRMFLAGS_ON);
    }
    S_choice &c = g_choices[key];
    if (c.done)
        return &c;
    const size_t numAmbients = g_candidates.ambients.size() + 1;
    if (c.matches.empty()) {
        c.matches.assign((g_candidates.suns.size() + 1) * numAmbients, 0);
        for (const auto &k : g_kept)
            if (SectorOf(k.second) == &sector && !k.second.indices.empty())
                c.levels.push_back(k.first);
    }
    const std::vector<I3D_light *> lamps = Lamps(sector);
    for (; c.samples < kSamples && c.tried < kSamples * 4 && !c.levels.empty(); ++c.tried) {
        if (c.samples == kFewSamples && c.linked * 10 >= c.samples * 9)
            break;
        if (Clock::now() >= end)
            return nullptr;
        const uint64_t random = HashBytes(kHashStart, &c.tried, sizeof c.tried);
        const auto k = g_kept.find(c.levels[static_cast<size_t>(c.tried) % c.levels.size()]);      // (it may have been freed)
        if (k != g_kept.end() && SectorOf(k->second) == &sector)
            Sample(c, *k->first, k->second, lamps, static_cast<uint32_t>(random >> 20), scene);
    }
    c.done = true;
    c.levels = {};
    const auto best = std::max_element(c.matches.begin(), c.matches.end());
    // (Clearly better: a tenth of the samples, and not of a handful.)
    if (c.samples >= 32 && *best > c.linked + c.samples / 10) {
        const auto pair = static_cast<int>(best - c.matches.begin());
        c.other = true;
        c.sun = pair / static_cast<int>(numAmbients) - 1;
        c.ambient = pair % static_cast<int>(numAmbients) - 1;
    }
    return &c;
}

uint64_t Key(uint64_t surface, uint64_t lights) { return HashBytes(surface, &lights, sizeof lights); }

// LightDirections.idx and .dat beside the settings.
C_directionStore &Store()
{
    static C_directionStore store(platform::SettingsDirectory(reinterpret_cast<const void *>(&Store)) + "LightDirections");
    return store;
}

// Goes on with a level until `end`; true when it is done.
bool Continue(S_lightmapLevel &l, S_kept &k, I3D_scene *scene, Clock::time_point end)
{
    I3D_sector *const sector = SectorOf(k);
    I3D_mesh *mesh = k.object->mesh;
    I3D_mesh_level *ml = mesh ? mesh->levels[k.level] : nullptr;
    const auto *vertices = ml ? static_cast<const S_vertex *>(ml->LockVertices(1)) : nullptr;
    if (!sector || !vertices || static_cast<size_t>(l.numParts) != k.parts.size())
        return true;
    SetLightSector(sector);
    if (!k.looked) {
        size_t texels = 0;
        for (int p = 0; p < l.numParts; ++p)
            texels += Texels(l.parts[p]);
        if (!texels)
            return true;
        k.surface = HashSurface(k, l, *ml, vertices);
        k.lights = LightsKey(k, *sector);
        if (Store().Find(Key(k.surface, k.lights), texels, &k.all)) {
            WritePatches(k, l, 0, k.parts.size(), 0);
            return true;
        }
        k.all.assign(texels, kNone);
        k.looked = true;
    }
    const S_choice *const choice = Choose(*sector, scene, end);
    if (!choice)
        return false;
    std::vector<I3D_light *> lights;
    if (choice->other) {
        lights = Lamps(*sector);
        if (choice->sun >= 0)
            lights.push_back(g_candidates.suns[choice->sun]);
        if (choice->ambient >= 0)
            lights.push_back(g_candidates.ambients[choice->ambient]);
    }
    g_lightsNow = choice->other ? &lights : nullptr;
    if (k.faces.empty())
        MakeFaces(k, l, *ml);
    for (; k.part < k.parts.size(); k.done += Texels(l.parts[k.part]), ++k.part) {
        const S_keptPart &source = k.parts[k.part];
        const std::vector<S_face> &faces = k.faces[k.part];
        const int width = l.parts[k.part].width, height = l.parts[k.part].height;
        if (faces.empty() || width < 1 || height < 1)
            continue;
        const uint8_t one[3] = {static_cast<uint8_t>(source.color), static_cast<uint8_t>(source.color >> 8),
                                static_cast<uint8_t>(source.color >> 16)};
        if (source.texels.empty()) {
            // Of one colour: the light in the middle of a few faces for all of it.
            S_result mean;
            const size_t step = (faces.size() + 3) / 4;
            int n = 0;
            for (size_t f = 0; f < faces.size(); f += step, ++n) {
                const float middle[3] = {1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f};
                const S_result r = LightAt(k, l, vertices, faces[f], middle, one, scene);
                mean.direction += r.direction * r.share;
            }
            const S_vector &d = mean.direction;
            const float length = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
            mean.share = length / static_cast<float>(n);
            if (length > 1e-6f)
                mean.direction = d * (1.0f / length);
            k.out.assign(static_cast<size_t>(width) * height, Pack(mean));
            PatchDone(k, l);
        } else {
            if (k.row == 0 && k.column == 0)
                FindOwners(k, width, height);
            for (; k.row < height; ++k.row) {
                for (int &x = k.column; x < width; ++x) {
                    if (x % 8 == 0 && Clock::now() >= end)
                        return false;
                    const size_t at = static_cast<size_t>(k.row) * width + x;
                    float b[3];
                    if (k.owner[at] < 0 || !Weights(k, faces[k.owner[at]], width, height, static_cast<float>(x),
                                                    static_cast<float>(k.row), b))
                        continue;
                    // (The stored texel here: the patch may be smaller in the atlas.)
                    const int sx = width > 1 ? (x * (source.width - 1) + (width - 1) / 2) / (width - 1) : 0;
                    const int sy = height > 1 ? (k.row * (source.height - 1) + (height - 1) / 2) / (height - 1) : 0;
                    k.out[at] = Pack(LightAt(k, l, vertices, faces[k.owner[at]], b,
                                             &source.texels[(static_cast<size_t>(sy) * source.width + sx) * 3], scene));
                }
                k.column = 0;
            }
            Spread(k, width, height);
            PatchDone(k, l);
            k.row = 0;
        }
        if (Clock::now() >= end && k.part + 1 < k.parts.size()) {
            k.done += Texels(l.parts[k.part]), ++k.part;
            return false;
        }
    }
    // (Not where a lamp was switched meanwhile.)
    if (k.lights == LightsKey(k, *sector))
        Store().Add(Key(k.surface, k.lights), k.all);
    return true;
}

}  // namespace

void WantDirections(S_lightmapLevel *l)
{
    l->directions = LMDIR_WANTED;
    g_wanted.push_back(l);
}

bool LightDirectionsOn()
{
    return Enhancements().lightmapDirections && gfx::g_pGfx && gfx::g_pGfx->SurfaceMaps();
}

void KeepForDirections(S_lightmapLevel *l, const I3D_frame *owner, int level, const uint16_t *indices, uint32_t numIndices)
{
    S_kept k;
    k.object = static_cast<const I3D_lit_object *>(owner);
    k.level = level;
    for (int i = 0; i < l->numParts; ++i) {
        const S_lightmapPart &p = l->parts[i];
        S_keptPart q = {p.width, p.height, 0, {}};
        if (p.IsUniform())
            q.color = p.color;
        else
            q.texels.assign(p.pixels, p.pixels + static_cast<size_t>(p.width) * p.height * 3);
        k.parts.push_back(std::move(q));
    }
    k.uvs.assign(l->uvs, l->uvs + l->numVertices);
    k.indices.assign(indices, indices + numIndices);
    g_kept[l] = std::move(k);
    l->directions = LMDIR_KEPT;
}

void ForgetDirections(S_lightmapLevel *l)
{
    g_kept.erase(l);
    if (g_kept.empty())
        g_choices.clear();
    l->directions = LMDIR_NONE;
}

void ForgetAtlasDirections(ITexture *atlas)
{
    const auto found = g_atlases.find(atlas);
    if (found == g_atlases.end())
        return;
    if (found->second)
        found->second->Release();
    g_atlases.erase(found);
}

void ClearAtlasDirections(ITexture *atlas, int x, int y, int width, int height)
{
    const auto found = g_atlases.find(atlas);
    if (found == g_atlases.end() || !found->second)
        return;
    const RECT r = {x, y, x + width, y + height};
    found->second->Fill(&r, kNone, 0);
}

void ComputeLightDirections(I3D_scene *scene)
{
    if (g_wanted.empty())
        return;
    I3D_sector *const sector = GetLightSector();
    g_candidates = {};
    scene->EnumFrames(&FindCandidates, nullptr, 0xffffffff, nullptr);
    const Clock::time_point end = Clock::now() + std::chrono::microseconds(static_cast<int>(kBudgetMs * 1000.0));
    while (!g_wanted.empty() && Clock::now() < end) {
        const auto k = g_kept.find(g_wanted.back());        // (it may have been freed since)
        if (k != g_kept.end()) {
            const bool done = Continue(*k->first, k->second, scene, end);
            g_lightsNow = nullptr;
            if (!done)
                break;
            k->first->directions = LMDIR_NONE;
            g_kept.erase(k);
        }
        g_wanted.pop_back();
    }
    SetLightSector(sector);
}

}  // namespace ls3d::i3d
