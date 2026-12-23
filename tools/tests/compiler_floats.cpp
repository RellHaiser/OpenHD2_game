// The arithmetic patterns the game's code is made of, on the same inputs whatever the compiler, for
// compare_compilers.py: it builds this file with two compilers and compares what they write, bit for bit.
//
//     compiler_floats OUT_FILE [--pc24]
//
// --pc24 sets the x87's precision to 24 bits, as the game does (src/game/app.cpp).
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#if defined(_MSC_VER)
#define NOINLINE __declspec(noinline)
#else
#define NOINLINE __attribute__((noinline))
#endif

namespace {

uint32_t Bits(float f)
{
    uint32_t b;
    std::memcpy(&b, &f, 4);
    return b;
}
float FromBits(uint32_t b)
{
    float f;
    std::memcpy(&f, &b, 4);
    return f;
}

// ---------------------------------------------------------------- the inputs: integers only until the last step

uint64_t g_state;
uint32_t Next()
{
    g_state ^= g_state << 13;
    g_state ^= g_state >> 7;
    g_state ^= g_state << 17;
    return static_cast<uint32_t>(g_state >> 32);
}
// A float of either sign with a random mantissa and an exponent in [lo, hi].
float Rnd(int lo, int hi)
{
    const uint32_t r = Next(), exponent = static_cast<uint32_t>(127 + lo) + Next() % static_cast<uint32_t>(hi - lo + 1);
    return FromBits((r & 0x807FFFFFu) | (exponent << 23));
}
// Mostly a level's distances, angles and factors; now and then a round number, a tiny or a huge one.
float Value()
{
    switch (Next() % 16) {
    case 0: return 0.0f;
    case 1: return static_cast<float>(static_cast<int>(Next() % 17) - 8);
    case 2: return Rnd(-40, -10);
    case 3: return Rnd(10, 40);
    default: return Rnd(-7, 9);
    }
}

struct S_in {
    float f[16];
    int32_t i[4];
};
struct S_out {
    uint32_t v[16];
    int n;
    void F(float f) { v[n++] = f != f ? 0x7FC00000u : Bits(f); }      // (every NaN alike)
    void I(int32_t i) { v[n++] = static_cast<uint32_t>(i); }
    void D(double d)
    {
        uint64_t b;
        std::memcpy(&b, &d, 8);
        if (d != d)
            b = 0x7FF8000000000000u;
        v[n++] = static_cast<uint32_t>(b);
        v[n++] = static_cast<uint32_t>(b >> 32);
    }
};

struct S_vec {
    float x, y, z;
};
S_vec operator-(const S_vec &a, const S_vec &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
S_vec operator*(const S_vec &a, float k) { return {a.x * k, a.y * k, a.z * k}; }
float Dot(const S_vec &a, const S_vec &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
S_vec Cross(const S_vec &a, const S_vec &b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
S_vec V(const S_in &in, int i) { return {in.f[i], in.f[i + 1], in.f[i + 2]}; }

// ---------------------------------------------------------------- the patterns

NOINLINE void Vectors(const S_in &in, S_out &o)
{
    const S_vec a = V(in, 0), b = V(in, 3), c = V(in, 6);
    const S_vec n = Cross(a - b, c - b);
    o.F(n.x), o.F(n.y), o.F(n.z), o.F(Dot(n, a)), o.F(Dot(a, b) - Dot(b, c) * in.f[9]);
}

NOINLINE void Normalize(const S_in &in, S_out &o)
{
    S_vec v = V(in, 0) - V(in, 3);
    const float sq = Dot(v, v);
    if (sq > 0.0f)
        v = v * (1.0f / std::sqrt(sq));
    o.F(v.x), o.F(v.y), o.F(v.z), o.F(std::sqrt(sq)), o.F(in.f[6] / std::sqrt(sq + 1.0f));
}

NOINLINE void Quadratic(const S_in &in, S_out &o)
{
    const float a = in.f[0], b = in.f[1], c = in.f[2], disc = b * b - 4.0f * a * c;
    o.I(disc < 0.0f);
    if (disc >= 0.0f && a != 0.0f) {
        const float t0 = (-b - std::sqrt(disc)) / (2.0f * a), t1 = (-b + std::sqrt(disc)) * (1.0f / (2.0f * a));
        o.F(t0), o.F(t1), o.I(t0 < t1), o.I(t0 == t1);
    }
}

NOINLINE void Matrix(const S_in &in, S_out &o)
{
    float r[3][3];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            r[i][j] = 0.0f;
            for (int k = 0; k < 3; ++k)
                r[i][j] += in.f[i * 3 + k] * in.f[(k * 3 + j + 5) % 16];
        }
    const float det = r[0][0] * (r[1][1] * r[2][2] - r[1][2] * r[2][1]) - r[0][1] * (r[1][0] * r[2][2] - r[1][2] * r[2][0]) +
                      r[0][2] * (r[1][0] * r[2][1] - r[1][1] * r[2][0]);
    for (const auto &row : r)
        for (float f : row)
            o.F(f);
    o.F(det), o.F(1.0f / det);
}

// Results beyond a float's exponents on the way: the x87's registers hold them, a float in memory does not.
NOINLINE void WideExponents(const S_in &in, S_out &o)
{
    const float big = in.f[0] * 1e30f, tiny = in.f[1] * 1e-30f;
    o.F(big * in.f[2] * 1e10f / 1e35f), o.F(tiny * tiny * 1e30f), o.F(tiny * tiny / tiny), o.F(big * big / big);
}

NOINLINE void Steps(const S_in &in, S_out &o)
{
    // (A sum kept in a register, and one kept in memory.)
    float sum = 0.0f, state[2] = {in.f[14], in.f[15]};
    double wide = 0.0;
    for (int i = 0; i < 14; ++i) {
        sum += in.f[i] * 0.016f;
        wide += static_cast<double>(in.f[i]) * 0.1;
        state[i & 1] = state[i & 1] * 0.98f + in.f[i];
    }
    o.F(sum), o.F(static_cast<float>(wide)), o.D(wide), o.F(state[0]), o.F(state[1]);
}

NOINLINE void DoubleConstants(const S_in &in, S_out &o)
{
    const double scale = 1.0 / static_cast<double>(1.4f);
    const float f = in.f[0];
    o.F(static_cast<float>(f * 0.0013)), o.F(static_cast<float>(f + 0.6)), o.F(static_cast<float>(f / 3.0));
    o.F(static_cast<float>(in.i[0] * 1e-6)), o.F(static_cast<float>((f - 0.1) * 0.7 + in.f[1]));
    const int32_t ms = in.i[1] % 100000000;
    o.I(static_cast<int>(static_cast<double>(ms) / static_cast<double>(1.4f)));
    o.I(static_cast<int>(static_cast<double>(ms) * scale - 560.0 * scale));
    o.D(static_cast<double>(f) * 0.1);
}

NOINLINE void FromInts(const S_in &in, S_out &o)
{
    // (Beyond 2^24 an int is not a float: rounded before, or only with the product?)
    const float f = static_cast<float>(in.i[0]), g = static_cast<float>(static_cast<uint32_t>(in.i[1]));
    o.F(f), o.F(g), o.F(f * 0.001f), o.F(g * 0.001f), o.F(f - in.f[0]), o.I(f == static_cast<float>(in.i[0] ^ 1));
    o.F(static_cast<float>(in.i[2] % 1000000) * in.f[1]), o.F(static_cast<float>(in.i[3] & 0x7FFF) * 3.051851e-05f);
    o.F(static_cast<float>(in.i[2] - in.i[3]) * in.f[2] + in.f[3]);
    o.D(static_cast<double>(in.i[0]) * 0.001);
}

NOINLINE void ToInts(const S_in &in, S_out &o)
{
    // (Inside the target's range: outside it C++ leaves the result open. See ToIntsOutside.)
    const float f = in.f[0], a = std::fabs(f);
    if (a < 1e9f) {
        o.I(static_cast<int>(f)), o.I(static_cast<int>(f * 0.5f)), o.I(static_cast<int>(static_cast<double>(f) * 0.25));
        o.I(static_cast<int>(static_cast<uint32_t>(a))), o.I(static_cast<int>(static_cast<int64_t>(f)));
        o.I(static_cast<int>(std::floor(f))), o.I(static_cast<int>(std::ceil(f)));
        o.I(static_cast<int>(static_cast<uint8_t>(static_cast<int>(a)))), o.I(static_cast<int>(std::lround(f)));
    }
}

NOINLINE void ToIntsOutside(const S_in &in, S_out &o)
{
    const float f = in.f[0] * 1e7f;
    o.I(static_cast<int>(f)), o.I(static_cast<int>(static_cast<uint32_t>(f)));
    o.I(static_cast<int>(static_cast<uint8_t>(in.f[1]))), o.I(static_cast<int>(static_cast<uint16_t>(in.f[1])));
}

NOINLINE void Compare(const S_in &in, S_out &o)
{
    const float a = in.f[0], b = in.f[1], c = in.f[2], nan = (a - a) / (b - b);
    o.I((a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5);
    o.I((nan < b) | (nan <= b) << 1 | (nan > b) << 2 | (nan >= b) << 3 | (nan == nan) << 4 | (nan != b) << 5 | !(nan > b) << 6);
    o.I(a * b < c), o.I(a * b == c), o.I(a / c > b), o.I(static_cast<double>(a) * 0.1 < static_cast<double>(b));
    const float clamped = a < -1.0f ? -1.0f : a > 1.0f ? 1.0f : a, least = a < b ? a : b;
    o.F(clamped), o.F(least), o.F(std::fabs(a) > std::fabs(b) ? c : -c);
}

NOINLINE void Sines(const S_in &in, S_out &o)
{
    const float a = in.f[0], k = in.f[1];
    o.F(std::sin(a)), o.F(std::cos(a)), o.F(std::tan(a));
    o.F(static_cast<float>(std::sin(static_cast<double>(a)))), o.F(static_cast<float>(std::cos(static_cast<double>(a))));
    o.F(static_cast<float>(-(std::sin(static_cast<double>(a)) * k))), o.F(static_cast<float>(1.0 + std::cos(static_cast<double>(a))));
    o.F(k * std::cos(a) + in.f[2] * std::sin(a)), o.D(std::sin(static_cast<double>(a)));
}

NOINLINE void Arcs(const S_in &in, S_out &o)
{
    const float a = in.f[0], b = in.f[1];
    const float unit = a * 0.001f < -1.0f ? -1.0f : a * 0.001f > 1.0f ? 1.0f : a * 0.001f;
    o.F(std::atan2(a, b)), o.F(std::atan(a)), o.F(std::acos(unit)), o.F(std::asin(unit));
    o.F(static_cast<float>(std::atan2(static_cast<double>(a), static_cast<double>(b)) * 57.29577951308232));
    o.D(std::atan2(static_cast<double>(a), static_cast<double>(std::sqrt(b * b + in.f[2] * in.f[2]))));
}

NOINLINE void Logs(const S_in &in, S_out &o)
{
    const float a = std::fabs(in.f[0]) + 0.001f, b = in.f[1] < 20.0f && in.f[1] > -20.0f ? in.f[1] : 2.0f;
    o.F(std::log(a)), o.F(static_cast<float>(std::log(static_cast<double>(a)) * 1.4426950408889634)), o.F(std::log10(a));
    o.F(std::exp(b)), o.F(std::pow(a, 0.3f)), o.F(std::fmod(in.f[2], a)), o.F(static_cast<float>(std::pow(static_cast<double>(a), 2.2)));
}

NOINLINE void Roots(const S_in &in, S_out &o)
{
    // (A root kept in double: 24 bits or 53?)
    const double a = std::fabs(static_cast<double>(in.f[0]));
    o.D(std::sqrt(a)), o.F(static_cast<float>(std::sqrt(a) * 3.0)), o.F(static_cast<float>(std::sqrt(a * a + 0.1)));
    o.F(std::sqrt(std::fabs(in.f[1])) * in.f[2]);
}

NOINLINE void Slerp(const S_in &in, S_out &o)
{
    const float l0 = std::sqrt(in.f[0] * in.f[0] + in.f[1] * in.f[1] + in.f[2] * in.f[2] + in.f[3] * in.f[3]) + 1e-6f;
    const float l1 = std::sqrt(in.f[4] * in.f[4] + in.f[5] * in.f[5] + in.f[6] * in.f[6] + in.f[7] * in.f[7]) + 1e-6f;
    float q0[4], q1[4], d = 0.0f;
    for (int i = 0; i < 4; ++i)
        q0[i] = in.f[i] / l0, q1[i] = in.f[i + 4] / l1, d += q0[i] * q1[i];
    const float t = static_cast<float>(in.i[0] & 0xFF) / 255.0f;
    float k0 = 1.0f - t, k1 = t;
    if (std::fabs(d) < 0.9995f) {
        const float angle = std::acos(d), s = 1.0f / std::sin(angle);
        k0 = std::sin(k0 * angle) * s;
        k1 = std::sin(k1 * angle) * s;
    }
    for (int i = 0; i < 4; ++i)
        o.F(q0[i] * k0 + q1[i] * k1);
}

const struct {
    const char *name;
    void (*run)(const S_in &, S_out &);
} PATTERNS[] = {{"vectors", Vectors}, {"normalize", Normalize}, {"quadratic", Quadratic}, {"matrix", Matrix},
                {"wide_exponents", WideExponents}, {"steps", Steps}, {"double_constants", DoubleConstants},
                {"from_ints", FromInts}, {"to_ints", ToInts}, {"to_ints_outside", ToIntsOutside}, {"compare", Compare},
                {"sines", Sines}, {"arcs", Arcs}, {"logs", Logs}, {"roots", Roots}, {"slerp", Slerp}};

constexpr uint32_t ROUNDS = 200000;

}  // namespace

int main(int argc, char **argv)
{
    FILE *file = argc > 1 ? std::fopen(argv[1], "wb") : nullptr;
    if (!file) {
        std::printf("usage: compiler_floats OUT_FILE [--pc24]\n");
        return 2;
    }
#if defined(_M_IX86)
    if (argc > 2 && !std::strcmp(argv[2], "--pc24"))
        _controlfp(_PC_24, _MCW_PC);
#endif
    // Each pattern: its name (24 bytes), then every round's inputs and results, 20 and 16 words.
    for (const auto &pattern : PATTERNS) {
        char name[24] = {};
        std::strncpy(name, pattern.name, sizeof name - 1);
        std::fwrite(name, sizeof name, 1, file);
        g_state = 0x9E3779B97F4A7C15u;
        for (uint32_t round = 0; round < ROUNDS; ++round) {
            S_in in;
            for (float &f : in.f)
                f = Value();
            for (int32_t &i : in.i)
                i = static_cast<int32_t>(Next() >> (Next() % 24));
            S_out out = {};
            pattern.run(in, out);
            std::fwrite(&in, sizeof in, 1, file);
            std::fwrite(out.v, sizeof out.v, 1, file);
        }
    }
    std::fclose(file);
    return 0;
}
