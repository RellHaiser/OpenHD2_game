// Unit test of the faces that shadows and projectors fall on (ls3df/src/i3d/proj_geometry.cpp): many detailed meshes in one
// volume stay inside the buffers, and the result's counts and indices agree.
//
// Usage: test_proj_geometry
#include <cstdio>
#include <memory>
#include <vector>

#include "i3d/i3d.h"
#include "i3d/material.h"
#include "i3d/mesh.h"
#include "i3d/proj_geometry.h"
#include "i3d/render_passes.h"

using namespace ls3d::i3d;

namespace ls3d::i3d {
float g_state35Inverse = 0.02f;             // (driver_core.cpp's)
}

// The face groups' class without its buffers (mesh.cpp's).
I3D_face_group::I3D_face_group() : material(nullptr), numFaces(0), next(nullptr), faces{} {}
I3D_face_group::~I3D_face_group() {}
void I3D_face_group::SetMaterial(I3D_material *) {}
I3D_triface *I3D_face_group::SetFaces(const I3D_triface *, int) { return nullptr; }
I3D_triface *I3D_face_group::AllocFaces(int) { return nullptr; }
I3D_triface *I3D_face_group::Lock(uint32_t) { return nullptr; }
void I3D_face_group::Unlock() {}
I3D_RESULT I3D_face_group::Duplicate(I3D_face_group *) { return I3D_OK; }
I3D_RESULT I3D_face_group::DuplicateMaterial() { return I3D_OK; }

namespace {

int g_failures = 0;

void Check(bool ok, const char *what)
{
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s\n", what);
    }
}

class C_group final : public I3D_face_group {
public:
    I3D_triface *__stdcall Lock(uint32_t) override { return reinterpret_cast<I3D_triface *>(indices.data()); }
    std::vector<uint16_t> indices;
};

// A material that blends: only its fields are read, so no material.cpp.
I3D_material *BlendedMaterial()
{
    alignas(16) static unsigned char memory[sizeof(I3D_material)];
    auto *m = reinterpret_cast<I3D_material *>(memory);
    m->matFlags = MATF_ALPHA;
    m->opacity = 1.0f;
    return m;
}

struct S_mesh {
    std::vector<S_vector4> verts;
    std::vector<std::unique_ptr<C_group>> groups;
    int numFaces = 0;

    C_group &Group(I3D_material *material = nullptr)
    {
        groups.push_back(std::make_unique<C_group>());
        groups.back()->material = material;
        return *groups.back();
    }
    void Face(int a, int b, int c)
    {
        for (int i : {a, b, c})
            groups.back()->indices.push_back(static_cast<uint16_t>(i));
        ++numFaces;
    }
    void Project()
    {
        for (size_t i = 0; i < groups.size(); ++i) {
            groups[i]->numFaces = static_cast<int>(groups[i]->indices.size() / 3);
            groups[i]->next = i + 1 < groups.size() ? groups[i + 1].get() : nullptr;
        }
        proj::ProjectWorldMesh4(verts.data(), static_cast<int>(verts.size()), groups[0].get(), numFaces, 1);
    }
};

// `faces` triangles with three vertices each, all inside the volume; `id` makes the positions of each mesh its own.
S_mesh Inside(int faces, int id, I3D_material *material = nullptr)
{
    S_mesh m;
    m.Group(material);
    for (int i = 0; i < faces * 3; ++i)
        m.verts.push_back({static_cast<float>(i % 128) / 128.0f, static_cast<float>(i / 128) / 1024.0f,
                           static_cast<float>(id) / 1024.0f, 0.0f});
    for (int i = 0; i < faces; ++i)
        m.Face(i * 3, i * 3 + 1, i * 3 + 2);
    return m;
}

const S_matrix kVolume = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};

void Start(bool orthogonal)
{
    proj::Begin();
    proj::Setup(&kVolume, &kVolume, orthogonal, 0.0f, 0.0f, 1.0f);
}

// The result is whole: counts in their limits, every index one of its vertices.
void CheckResult(const char *what)
{
    const int nv = proj::NumVertices(), no = proj::NumOpaqueFaces(), nb = proj::NumBlendedFaces();
    bool ok = nv >= 0 && nv <= 65000 && no >= 0 && no <= 32000 && nb >= 0 && nb <= 32000;
    for (int i = 0; ok && i < no * 3; ++i)
        ok = proj::OpaqueFaces()[i] < nv;
    for (int i = 0; ok && i < nb * 3; ++i)
        ok = proj::BlendedFaces()[i] < nv;
    for (int i = 0; ok && i < nv; ++i) {
        const S_vector4 &p = proj::Vertices()[i];
        ok = p.x >= -1.001f && p.x <= 1.001f && p.y >= -1.001f && p.y <= 1.001f && p.z >= -0.001f && p.z <= 1.001f;
    }
    if (!ok)
        std::printf("%d vertices, %d opaque and %d blended faces\n", nv, no, nb);
    Check(ok, what);
}

// More vertices than 16 bits with a sign hold, from several meshes; a mesh that would pass 65000 is left out.
void ManyVertices()
{
    FreeProjectionBuffers();
    Start(true);
    constexpr int kFaces = 2000;
    for (int id = 0; id < 12; ++id) {
        Inside(kFaces, id).Project();
        const int meshes = id < 10 ? id + 1 : 10;       // 6000 vertices each
        Check(proj::NumVertices() == meshes * kFaces * 3, "the vertices of every mesh");
        Check(proj::NumOpaqueFaces() == meshes * kFaces, "the faces of every mesh");
    }
    bool same = proj::NumVertices() == 60000;
    for (int i = 0; same && i < 60000; ++i) {
        const S_vector4 &p = proj::Vertices()[i];
        const int k = i % (kFaces * 3);
        same = proj::OpaqueFaces()[i] == i && p.x == static_cast<float>(k % 128) / 128.0f &&
               p.y == static_cast<float>(k / 128) / 1024.0f && p.z == static_cast<float>(i / (kFaces * 3)) / 1024.0f;
    }
    Check(same, "60000 vertices in their places");
    Inside(1000, 20).Project();
    Check(proj::NumVertices() == 63000 && proj::NumOpaqueFaces() == 21000, "a smaller mesh after one left out");
    CheckResult("many vertices");
}

// Vertices the faces share, above 32767: one vertex each in the result.
void SharedVertices()
{
    FreeProjectionBuffers();
    Start(true);
    for (int id = 0; id < 6; ++id)
        Inside(2000, id).Project();                     // 36000
    S_mesh m;
    m.Group();
    m.verts = {{0, 0, 0, 0}, {0.5f, 0, 0, 0}, {0, 0.5f, 0, 0}, {0.5f, 0.5f, 0, 0}};
    m.Face(0, 1, 2);
    m.Face(2, 1, 3);
    m.Project();
    Check(proj::NumVertices() == 36004, "shared vertices once");
    const uint16_t *f = proj::OpaqueFaces() + 12000 * 3;
    Check(f[3] == f[2] && f[4] == f[1] && f[5] == 36003, "shared vertices' indices");
    CheckResult("shared vertices");
}

// The blended faces of many small meshes: their list grows as well as the opaque one.
void BlendedFaces()
{
    FreeProjectionBuffers();
    Start(true);
    for (int id = 0; id < 400; ++id)
        Inside(16, id, BlendedMaterial()).Project();
    Check(proj::NumOpaqueFaces() == 0 && proj::NumBlendedFaces() == 6400, "blended faces");
    bool same = true;
    for (int i = 0; same && i < proj::NumBlendedFaces() * 3; ++i)
        same = proj::BlendedFaces()[i] == i;
    Check(same, "blended faces' indices");
    CheckResult("blended faces");
}

// More faces than a list holds: it is filled, and the other one is not written over.
void ManyFaces()
{
    for (const bool orthogonal : {true, false}) {
        FreeProjectionBuffers();
        Start(orthogonal);
        S_mesh blended;
        blended.Group(BlendedMaterial());
        blended.verts = {{0, 0, 0.5f, 0}, {0.25f, 0, 0.5f, 0}, {0, 0.25f, 0.5f, 0}};
        blended.Face(0, 1, 2);
        blended.Project();
        S_mesh m;
        m.Group();
        m.verts = blended.verts;
        for (int i = 0; i < 6000; ++i)
            m.Face(0, 1, 2);
        for (int i = 0; i < 7; ++i)
            m.Project();
        Check(proj::NumOpaqueFaces() == 32000, "the opaque list filled");
        Check(proj::NumBlendedFaces() == 1 && proj::BlendedFaces()[0] == 0 && proj::BlendedFaces()[1] == 1 &&
                  proj::BlendedFaces()[2] == 2, "the blended list kept");
        CheckResult("many faces");
    }
}

// Every face cut by the volume's sides, each in a group of its own: the clipping's vertices reach their limit.
void ManyCuts(bool orthogonal, float step, int groups, int facesEach)
{
    g_state35Inverse = step;
    FreeProjectionBuffers();
    Start(true);
    Inside(6000, 0).Project();                          // (the vertex buffer at its largest, with these volumes' limit)
    Start(orthogonal);
    S_mesh m;
    m.verts = {{-1.5f, -1.5f, -0.5f, 0}, {1.9f, -1.2f, 0.5f, 0}, {-1.2f, 1.9f, 1.5f, 0}};
    for (int g = 0; g < groups; ++g) {
        m.Group(g % 2 ? BlendedMaterial() : nullptr);
        for (int i = 0; i < facesEach; ++i)
            m.Face(0, 1, 2);
    }
    m.Project();
    CheckResult("many cuts");
    Start(orthogonal);                                  // and a few: not refused
    m.groups.resize(2);
    m.numFaces = facesEach * 2;
    m.groups[0]->indices.resize(3);
    m.groups[1]->indices.resize(3);
    m.Project();
    Check(proj::NumOpaqueFaces() > 2 && proj::NumBlendedFaces() > 2, "a cut face");
    CheckResult("a few cuts");
    g_state35Inverse = 0.02f;
}

// A mesh with more vertices than the buffer holds at most.
void LargeMesh()
{
    FreeProjectionBuffers();
    Start(true);
    S_mesh m = Inside(21845, 0);                        // 65535 vertices
    m.Project();
    Check(proj::NumVertices() == 0 && proj::NumOpaqueFaces() == 0, "a mesh above 65000 vertices left out");
    Inside(10, 0).Project();
    Check(proj::NumVertices() == 30 && proj::NumOpaqueFaces() == 10, "a mesh after it");
}

}  // namespace

int main()
{
    ManyVertices();
    SharedVertices();
    BlendedFaces();
    ManyFaces();
    ManyCuts(true, 0.02f, 12000, 1);
    ManyCuts(true, 0.02f, 2, 6000);
    ManyCuts(false, 0.02f, 6000, 1);
    ManyCuts(false, 0.02f, 2, 3000);
    ManyCuts(false, 0.0005f, 300, 1);
    LargeMesh();
    FreeProjectionBuffers();
    if (!g_failures)
        std::printf("OK\n");
    return g_failures != 0;
}
