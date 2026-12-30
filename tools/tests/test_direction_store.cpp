// Unit test of the light directions kept on disk (src/i3d/direction_store.h; LS3DF.ini LightmapDirections).
//
// Usage: test_direction_store.exe
#include <cstdio>
#include <string>
#include <vector>

#include "i3d/direction_store.h"

using namespace ls3d::i3d;

namespace {

int g_failures = 0;

void Check(bool ok, const char *what)
{
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s\n", what);
    }
}

const std::string kPath = "test_direction_store_tmp";
using Texels = std::vector<uint32_t>;

void Remove()
{
    std::remove((kPath + ".idx").c_str());
    std::remove((kPath + ".dat").c_str());
}

std::vector<uint8_t> Read(const char *extension)
{
    std::vector<uint8_t> bytes;
    if (FILE *f = std::fopen((kPath + extension).c_str(), "rb")) {
        for (int c; (c = std::fgetc(f)) != EOF;)
            bytes.push_back(static_cast<uint8_t>(c));
        std::fclose(f);
    }
    return bytes;
}

void Write(const char *extension, const std::vector<uint8_t> &bytes)
{
    if (FILE *f = std::fopen((kPath + extension).c_str(), "wb")) {
        std::fwrite(bytes.data(), 1, bytes.size(), f);
        std::fclose(f);
    }
}

uint32_t Random()
{
    static uint32_t x = 12345;
    x ^= x << 13, x ^= x >> 17, x ^= x << 5;
    return x;
}

// `kind`: 0 one value, 1 noise, 2 runs, 3 slow changes.
Texels Make(size_t n, int kind)
{
    Texels t(n, 0xff808080);
    uint32_t v = 0xff808080;
    for (uint32_t &x : t) {
        if (kind == 1 || (kind == 2 && Random() % 40 == 0))
            v = Random() | 0xff000000;
        if (kind == 3 && Random() % 3 == 0)
            v = 0xff000000 | ((v + 0x010001) & 0xffffff);
        x = v;
    }
    return t;
}

void Packing()
{
    for (const size_t n : {size_t(1), size_t(2), size_t(127), size_t(128), size_t(129), size_t(257), size_t(5000)}) {
        for (int kind = 0; kind < 4; ++kind) {
            const Texels t = Make(n, kind);
            const std::vector<uint8_t> p = PackDirections(t);
            Texels back;
            Check(UnpackDirections(p.data(), p.size(), n, &back) && back == t, "packed and unpacked");
            Check(p.size() <= n * 3 + n / 32 + 6, "never much larger");
            Check(!UnpackDirections(p.data(), p.size(), n + 1, &back), "too few");
            Check(!UnpackDirections(p.data(), p.size() - 1, n, &back), "cut short");
        }
    }
    Check(PackDirections(Make(5000, 0)).size() < 200, "one value is small");
    // Nothing read or written outside, whatever the bytes are.
    for (int i = 0; i < 20000; ++i) {
        std::vector<uint8_t> bytes(Random() % 60);
        for (uint8_t &b : bytes)
            b = static_cast<uint8_t>(Random());
        Texels back;
        UnpackDirections(bytes.data(), bytes.size(), 1 + Random() % 300, &back);
        Check(back.size() <= 300, "size");
    }
}

void Files()
{
    Remove();
    const Texels a = Make(3000, 3), b = Make(700, 1);
    Texels back;
    {
        C_directionStore s(kPath);
        Check(!s.Find(1, a.size(), &back), "nothing at first");
        s.Add(1, a);
        s.Add(2, b);
        Check(s.Find(1, a.size(), &back) && back == a, "found in the same run");
    }
    {
        C_directionStore s(kPath);
        Check(s.Size() == 2 && s.Find(1, a.size(), &back) && back == a && s.Find(2, b.size(), &back) && back == b, "found in the next");
        Check(!s.Find(3, a.size(), &back), "another key");
        Check(!s.Find(1, a.size() + 1, &back), "another size");
    }
    const std::vector<uint8_t> index = Read(".idx"), data = Read(".dat");
    // A byte of the first surface's changed: only that one is lost, and can be added again.
    std::vector<uint8_t> bad = data;
    bad[10] ^= 1;
    Write(".dat", bad);
    {
        C_directionStore s(kPath);
        Check(!s.Find(1, a.size(), &back) && s.Find(2, b.size(), &back) && back == b, "one damaged");
        s.Add(1, a);
    }
    Check(C_directionStore(kPath).Find(1, a.size(), &back) && back == a, "added again");
    // The texels cut short or gone.
    Write(".idx", index);
    Write(".dat", {data.begin(), data.end() - 5});
    {
        C_directionStore s(kPath);
        Check(s.Find(1, a.size(), &back) && !s.Find(2, b.size(), &back), "data cut short");
    }
    std::remove((kPath + ".dat").c_str());
    Check(!C_directionStore(kPath).Find(1, a.size(), &back), "no data");
    // The index cut short, and of another version: all anew.
    for (const bool cut : {true, false}) {
        std::vector<uint8_t> i = index;
        if (cut)
            i.resize(i.size() - 7);
        else
            i[25] ^= 1;
        Write(".idx", i);
        Write(".dat", data);
        C_directionStore s(kPath);
        Check(s.Size() == 0, "index not taken");
        s.Add(2, b);
        C_directionStore next(kPath);
        Check(next.Size() == 1 && next.Find(2, b.size(), &back) && back == b, "index begun again");
        Check(Read(".dat").size() < data.size(), "data begun again");
    }
    // Full: begun again rather than growing.
    Remove();
    {
        C_directionStore s(kPath, 5000);
        for (uint64_t key = 0; key < 20; ++key)
            s.Add(key, b);
        Check(Read(".dat").size() <= 5000 && s.Size() == 2 && s.Find(19, b.size(), &back) && back == b, "limit");
        s.Add(50, Make(4000, 1));
        Check(s.Size() == 2, "larger than all: not kept");
    }
    Remove();
    // No such folder: nothing kept, nothing breaks.
    C_directionStore none("no_such_folder/x");
    none.Add(1, a);
    none.Add(2, a);
    Check(!none.Find(1, a.size(), &back), "cannot be written");
}

}  // namespace

int main()
{
    Packing();
    Files();
    std::printf(g_failures ? "%d checks failed\n" : "direction store: all checks passed\n", g_failures);
    return g_failures != 0;
}
