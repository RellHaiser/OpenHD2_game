// Unit test of a server's mods for its players (docs/Mods.md): the list and the names in it (src/net/mod_share.h), the
// comparison with the player's own (src/game/mod_comparison.h), and the server's and the player's threads over the loopback
// (src/net/mod_server.h, mod_client.h), also with a server that does not tell the truth. CMakeLists.txt builds it, ctest
// runs it in a folder of its own; exit code 0 = passed.
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include "net/tcp_sockets.h"

#include "game/mod_comparison.h"
#include "net/mod_client.h"
#include "net/mod_server.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

using mod_share::S_Mod;
using Clock = std::chrono::steady_clock;

int g_failures = 0, g_checks = 0;

void Check(bool ok, const char *what, const std::string &detail = std::string())
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s %s\n", what, detail.c_str());
    }
}

std::string HashOf(const std::string &data)
{
    mod_share::C_Sha256 sum;
    sum.Add(data.data(), data.size());
    return sum.Finish();
}

void WriteFile(const std::string &path, const std::string &data)
{
    std::FILE *const file = std::fopen(path.c_str(), "wb");
    if (file) {
        std::fwrite(data.data(), 1, data.size(), file);
        std::fclose(file);
    }
}

// "-" when there is none.
std::string ReadFile(const std::string &path)
{
    std::FILE *const file = std::fopen(path.c_str(), "rb");
    if (!file)
        return "-";
    std::string data;
    char buffer[4096];
    size_t got;
    while ((got = std::fread(buffer, 1, sizeof buffer, file)) > 0)
        data.append(buffer, got);
    std::fclose(file);
    return data;
}

std::string Noise(size_t size)
{
    std::string data(size, 0);
    uint32_t value = 12345;
    for (char &c : data) {
        value = value * 1103515245u + 12345u;
        c = static_cast<char>(value >> 16);
    }
    return data;
}

S_Mod Mod(const std::string &file, const std::string &data, const std::string &id = "", const std::string &version = "")
{
    S_Mod mod;
    mod.file = file;
    mod.id = id;
    mod.version = version;
    mod.size = data.size();
    mod.hash = data.empty() ? "" : HashOf(data);
    mod.given = true;
    return mod;
}

// ---- the list and the names --------------------------------------------------------------------------------------------

void TestHash()
{
    Check(HashOf("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "the empty text's SHA-256");
    Check(HashOf("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "SHA-256 of abc");
    Check(HashOf("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") ==
              "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", "SHA-256 of two blocks");
    Check(HashOf(std::string(1000000, 'a')) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0",
          "SHA-256 of a million letters");
    const std::string data = Noise(100000);
    mod_share::C_Sha256 whole;
    size_t at = 0;
    for (size_t piece = 1; at < data.size(); piece = piece * 3 % 997 + 1) {
        const size_t size = std::min(piece, data.size() - at);
        whole.Add(data.data() + at, size);
        at += size;
    }
    Check(whole.Finish() == HashOf(data), "SHA-256 in pieces of any size");
}

void TestNames()
{
    for (const char *name : {"MyMod.dta", "a.dta", "_x.DTA", "My Mod 1.2 (beta)+fix.dta", "company.dta", "com10.dta"})
        Check(mod_share::IsFileName(name), "a good name", name);
    for (const char *name : {"", ".dta", "MyMod", "MyMod.exe", "..\\MyMod.dta", "../MyMod.dta", "a/b.dta", "C:x.dta", "-off.dta",
                             "+first.dta", "#note.dta", ".hidden.dta", "con.dta", "NUL.dta", "nul.x.dta", "COM1.dta", "lpt9.dta",
                             "aux .dta", "end .dta", "end..dta", "a\nb.dta", "M\xC3\xB6" "d.dta", "x.dta.exe", "a*b.dta", "a\"b.dta"})
        Check(!mod_share::IsFileName(name), "a bad name", name);
    Check(!mod_share::IsFileName(std::string(100, 'a') + ".dta"), "a name that is too long");
}

void TestList()
{
    S_Mod first = Mod("First.dta", "one", "first", "1.2");
    first.name = "The \"first\" \\ mod \xC3\xA9\n";
    S_Mod folder;
    folder.file = "Folder\xFF";
    folder.given = true;                                // (no archive: not to be had all the same)
    std::vector<S_Mod> mods;
    std::string error;
    Check(mod_share::ReadList(mod_share::WriteList({first, folder}), mods, error), "the list is read back", error);
    Check(mods.size() == 2 && mods[0].file == "First.dta" && mods[0].id == "first" && mods[0].version == "1.2" &&
              mods[0].name == "The \"first\" \\ mod \xC3\xA9 " && mods[0].size == 3 && mods[0].hash == HashOf("one") && mods[0].given,
          "a mod in the list");
    Check(mods.size() == 2 && mods[1].file == "Folder?" && !mods[1].given && mods[1].hash.empty(), "a folder in the list");
    Check(mod_share::ReadList(mod_share::WriteList({}), mods, error) && mods.empty(), "a list of none");

    for (const char *text : {"mods = 3", "[[mods]]\nname = \"x\"", "mods = [1]", "[[mods]", "<html></html>", "\xFF\xFE"})
        Check(!mod_share::ReadList(text, mods, error) && mods.empty() && !error.empty(), "no list", text);
    Check(!mod_share::ReadList(std::string(mod_share::MAX_LIST_SIZE + 1, '#'), mods, error), "a list that is too long");
    std::string many;
    for (size_t i = 0; i <= mod_share::MAX_MODS; ++i)
        many += "[[mods]]\nfile = \"a.dta\"\n";
    Check(!mod_share::ReadList(many, mods, error), "a list of too many");

    // What a server says of itself.
    const std::string hash = HashOf("x");
    const auto fetched = [&](const std::string &file, const std::string &size, const std::string &sum) {
        return mod_share::ReadList("[[mods]]\nfile = '" + file + "'\nsize = " + size + "\nsha256 = \"" + sum + "\"\ndownload = true\n", mods,
                                   error) &&
               mods.size() == 1 && mods[0].CanBeFetched();
    };
    Check(fetched("a.dta", "5", hash), "a mod that can be had");
    Check(!fetched("..\\a.dta", "5", hash), "not one in another folder");
    Check(!fetched("a.dll", "5", hash), "not another kind of file");
    Check(!fetched("a.dta", "-5", hash), "not one of a negative size");
    Check(!fetched("a.dta", "99999999999", hash), "not one that is too large");
    Check(!fetched("a.dta", "5", "abc"), "not one without a checksum");
}

// ---- the comparison ----------------------------------------------------------------------------------------------------

struct S_Player {
    std::vector<S_ModFile> files;
    std::vector<C_ModClient::S_Own> described;

    void Add(const S_Mod &mod, bool enabled, bool folder = false)
    {
        S_ModFile file;
        file.file = mod.file;
        file.enabled = file.mounted = enabled;
        file.folder = folder;
        files.push_back(file);
        described.push_back({mod, folder ? std::string() : mod.file});
    }
};

std::string OrderText(const std::vector<S_ModFile> &order)
{
    std::string text;
    for (const S_ModFile &file : order)
        text += (text.empty() ? "" : " ") + std::string(file.enabled ? "" : "-") + file.file;
    return text;
}

std::string StatesOf(const mod_comparison::S_Comparison &comparison)
{
    std::string text;
    for (const mod_comparison::S_Line &line : comparison.lines)
        text += "SOVMN"[line.state];
    return text;
}

void TestComparison()
{
    using namespace mod_comparison;
    const S_Mod a = Mod("A.dta", "a", "a", "1"), b = Mod("B.dta", "b", "b", "1"), c = Mod("C.dta", "c", "c", "1"), d = Mod("D.dta", "d");

    S_Player same;
    same.Add(a, true);
    same.Add(b, true);
    Check(!Compare({a, b}, same.files, same.described).Differs(), "the same mods");
    const S_Comparison turned = Compare({b, a}, same.files, same.described);
    Check(turned.Differs() && turned.otherOrder && StatesOf(turned) == "SS", "the same in another order");
    Check(OrderText(Plan(turned, same.files).order) == "B.dta A.dta", "put into the server's order");
    Check(!Compare({}, {}, {}).Differs(), "no mods at all");

    // Off, another version, missing, and one of the player's own.
    S_Player mixed;
    mixed.Add(d, true);
    mixed.Add(Mod("B.dta", "older b", "b", "0.9"), true);
    mixed.Add(a, false);
    S_Comparison comparison = Compare({a, b, c}, mixed.files, mixed.described);
    Check(StatesOf(comparison) == "OVMN", "the states", StatesOf(comparison));
    S_Plan plan = Plan(comparison, mixed.files);
    const std::string newer = "B-" + b.hash.substr(0, 8) + ".dta";
    Check(OrderText(plan.order) == "A.dta " + newer + " C.dta D.dta -B.dta", "all is done", OrderText(plan.order));
    Check(plan.fetch.size() == 2 && plan.fetch[0].file == newer && plan.fetch[0].mod.file == "B.dta" && plan.fetch[1].file == "C.dta" &&
              plan.Size() == 2, "two are fetched");
    comparison.lines[1].chosen = false;
    comparison.lines[3].chosen = true;
    plan = Plan(comparison, mixed.files);
    Check(OrderText(plan.order) == "A.dta B.dta C.dta -D.dta" && plan.fetch.size() == 1, "one left out, the player's own off",
          OrderText(plan.order));
    comparison.lines[0].chosen = false;
    Check(OrderText(Plan(comparison, mixed.files).order) == "-A.dta B.dta C.dta -D.dta", "one stays off");

    // The same archive under another name is the same; the version fetched earlier is found again.
    S_Player renamed;
    S_Mod other = b;
    other.file = newer;
    renamed.Add(Mod("B.dta", "older b", "b", "0.9"), true);
    renamed.Add(other, false);
    comparison = Compare({b}, renamed.files, renamed.described);
    Check(StatesOf(comparison) == "O", "fetched earlier, now off");
    plan = Plan(comparison, renamed.files);
    Check(plan.fetch.empty() && OrderText(plan.order) == newer + " -B.dta", "turned on instead of the older one", OrderText(plan.order));

    // Names: a folder takes an archive's, in any case.
    S_Player folder;
    folder.Add(Mod("c", ""), true, true);
    comparison = Compare({c}, folder.files, folder.described);
    Check(StatesOf(comparison) == "V", "a folder of another version");
    plan = Plan(comparison, folder.files);
    Check(plan.fetch.size() == 1 && plan.fetch[0].file != "C.dta", "an archive beside a folder of its name gets another");

    // A folder on the server: named only.
    S_Mod unpacked;
    unpacked.file = "A";
    unpacked.id = "a";
    unpacked.version = "1";
    unpacked.given = true;
    Check(!Compare({unpacked}, same.files, {{a, "A.dta"}}).lines.empty() &&
              Compare({unpacked}, {same.files[0]}, {same.described[0]}).lines[0].state == SAME, "a server's folder of the same version");
    comparison = Compare({unpacked}, {}, {});
    Check(StatesOf(comparison) == "M" && !comparison.lines[0].CanChoose() && !comparison.lines[0].chosen, "a server's folder is not to be had");
    Check(Plan(comparison, {}).order.empty(), "... and nothing is done with it");
}

// ---- over the loopback -------------------------------------------------------------------------------------------------

const uint32_t LOOPBACK = htonl(INADDR_LOOPBACK);

C_ModClient::E_State Wait(C_ModClient &client)
{
    const Clock::time_point until = Clock::now() + std::chrono::seconds(40);
    while ((client.State() == C_ModClient::ASKING || client.State() == C_ModClient::FETCHING) && Clock::now() < until)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    return client.State();
}

void TestDownloads()
{
    const std::string big = Noise(3000000), small = "small";
    WriteFile("server_big.dta", big);
    WriteFile("server_small.dta", small);
    WriteFile("own.dta", small);
    for (const char *path : {"Big.dta", "Small One.dta", "Big.dta.part", "Small One.dta.part", "Secret.dta", "Secret.dta.part"})
        std::remove(path);

    S_Mod bigMod, smallMod, secret, folder;
    bigMod.file = "Big.dta";
    smallMod.file = "Small One.dta";
    secret.file = "Secret.dta";
    folder.file = "Folder";
    bigMod.given = smallMod.given = folder.given = true;
    C_ModServer server;
    std::string error;
    Check(server.Start(0, {{bigMod, "server_big.dta"}, {smallMod, "server_small.dta"}, {secret, "server_small.dta"}, {folder, ""}}, 0, &error),
          "the server listens", error);
    C_ModServer second;
#if defined(_WIN32)
    Check(!second.Start(server.Port(), {}, 0, &error) && !error.empty() && second.Port() == 0, "a port in use");
#endif

    C_ModClient client;
    S_Mod own;
    own.file = "own.dta";
    client.Ask(LOOPBACK, server.Port(), {{own, "own.dta"}, {own, "is not there.dta"}});
    Check(Wait(client) == C_ModClient::LISTED, "the list comes", client.Error());
    const std::vector<S_Mod> mods = client.Mods();
    Check(mods.size() == 4 && mods[0].hash == HashOf(big) && mods[0].size == big.size() && mods[0].given && mods[1].given &&
              !mods[2].given && mods[2].hash == HashOf(small) && !mods[3].given, "what it says");
    Check(client.Own().size() == 2 && client.Own()[0].mod.hash == HashOf(small) && client.Own()[1].mod.hash.empty(), "the player's checksums");
    if (mods.size() != 4)
        return;

    client.Fetch({{mods[0], "Big.dta"}, {mods[1], "Small One.dta"}});
    Check(Wait(client) == C_ModClient::FETCHED, "two mods come", client.Error());
    Check(ReadFile("Big.dta") == big && ReadFile("Small One.dta") == small && ReadFile("Big.dta.part") == "-", "whole and under their names");
    Check(client.Done() == big.size() + small.size() && client.Total() == client.Done(), "how far it was");

    // Nothing is written over, and what came with it is taken away.
    WriteFile("Small One.dta", "the player's");
    std::remove("Big.dta");
    client.Fetch({{mods[0], "Big.dta"}, {mods[1], "Small One.dta"}});
    Check(Wait(client) == C_ModClient::FAILED && ReadFile("Small One.dta") == "the player's" && ReadFile("Big.dta") == "-" &&
              ReadFile("Small One.dta.part") == "-", "a file that is there stays");
    std::remove("Small One.dta");

    // One that is not given, or is another than the list said.
    S_Mod wrong = mods[2];
    client.Fetch({{wrong, "Secret.dta"}});
    Check(Wait(client) == C_ModClient::FAILED && ReadFile("Secret.dta") == "-" && ReadFile("Secret.dta.part") == "-", "not one that is not given");
    wrong = mods[1];
    wrong.hash = HashOf("other");
    client.Fetch({{mods[0], "Big.dta"}, {wrong, "Small One.dta"}});
    Check(Wait(client) == C_ModClient::FAILED && ReadFile("Big.dta") == "-" && ReadFile("Big.dta.part") == "-" &&
              ReadFile("Small One.dta") == "-" && ReadFile("Small One.dta.part") == "-", "nothing of a wrong one is kept");

    bool told = false;
    for (const std::string &note : server.TakeNotes())
        told = told || note.find("Big.dta was sent to 127.0.0.1") != std::string::npos;
    Check(told, "the server says what it gave");

    // Cancelled on its way; the limit of the speed.
    server.Stop();
    Check(server.Port() == 0 && server.Start(0, {{bigMod, "server_big.dta"}}, 400, &error), "it starts again", error);
    client.Ask(LOOPBACK, server.Port(), {});
    Check(Wait(client) == C_ModClient::LISTED, "the list again", client.Error());
    client.Fetch({{mods[0], "Big.dta"}});
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    const auto done = static_cast<double>(client.Done());
    Check(done > 200.0 * 1024 && done < 900.0 * 1024, "no faster than allowed", std::to_string(done));
    const Clock::time_point before = Clock::now();
    client.Cancel();
    Check(Clock::now() - before < std::chrono::seconds(1) && client.State() == C_ModClient::IDLE && ReadFile("Big.dta.part") == "-" &&
              ReadFile("Big.dta") == "-", "cancelled at once");
    server.Stop();
    client.Ask(LOOPBACK, 1, {});
    Check(Wait(client) == C_ModClient::FAILED && !client.Error().empty(), "no server there");
}

// A server that sends just this to whoever comes, and what it was sent.
std::string Serve(const std::string &answer, C_ModClient &client, bool fetch, const S_Mod &mod)
{
    const SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = LOOPBACK;
    socklen_t size = sizeof address;
    bind(listener, reinterpret_cast<const sockaddr *>(&address), sizeof address);
    listen(listener, 1);
    getsockname(listener, reinterpret_cast<sockaddr *>(&address), &size);
    std::string request;
    std::thread server([&] {
        for (int i = fetch ? 0 : 1; i < 2; ++i) {
            const SOCKET s = accept(listener, nullptr, nullptr);
            char buffer[2048];
            const int got = static_cast<int>(recv(s, buffer, sizeof buffer, 0));
            request.assign(buffer, static_cast<size_t>(std::max(got, 0)));
            const std::string sent = fetch && i == 0 ? "HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n" : answer;
            send(s, sent.data(), static_cast<int>(sent.size()), tcp::SEND_FLAGS);
            shutdown(s, tcp::SHUTDOWN_SEND);
            while (recv(s, buffer, sizeof buffer, 0) > 0) {
            }
            closesocket(s);
        }
    });
    client.Ask(LOOPBACK, ntohs(address.sin_port), {});
    Wait(client);
    if (fetch) {
        client.Fetch({{mod, "Fake.dta"}});
        Wait(client);
    }
    server.join();
    closesocket(listener);
    return request;
}

void TestOtherServers()
{
    C_ModClient client;
    const S_Mod mod = Mod("Fake.dta", "12345");
    std::remove("Fake.dta");
    const std::string request = Serve("HTTP/1.1 200 OK\r\nServer: x\r\ncontent-length:  2\r\n\r\n# ", client, false, mod);
    Check(client.State() == C_ModClient::LISTED && client.Mods().empty(), "another HTTP server's list", client.Error());
    Check(request.compare(0, 23, "GET /mods.toml HTTP/1.1") == 0, "the request", request);
    for (const char *answer : {"", "hello", "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n", "HTTP/1.1 200 OK\r\n\r\nmods = []",
                               "HTTP/1.1 200 OK\r\nContent-Length: 99999999\r\n\r\n", "HTTP/1.1 200 OK\r\nContent-Length: -1\r\n\r\n",
                               "HTTP/1.1 200 OK\r\nContent-Length: 10\r\n\r\nshort"}) {
        Serve(answer, client, false, mod);
        Check(client.State() == C_ModClient::FAILED, "an answer that is none", answer);
    }
    Serve(std::string(20000, 'x'), client, false, mod);
    Check(client.State() == C_ModClient::FAILED, "a head without an end");

    for (const char *answer : {"HTTP/1.1 200 OK\r\nContent-Length: 6\r\n\r\n123456", "HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\n123",
                               "HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\n54321"}) {
        Serve(answer, client, true, mod);
        Check(client.State() == C_ModClient::FAILED && ReadFile("Fake.dta") == "-" && ReadFile("Fake.dta.part") == "-",
              "a file that is not what the list said", answer);
    }
    Serve("HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\n12345and more", client, true, mod);
    Check(client.State() == C_ModClient::FETCHED && ReadFile("Fake.dta") == "12345", "what comes after the file is left", client.Error());
    std::remove("Fake.dta");
}

}  // namespace

int main()
{
    WSADATA data;
    WSAStartup(0x202, &data);
    TestHash();
    TestNames();
    TestList();
    TestComparison();
    TestDownloads();
    TestOtherServers();
    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    WSACleanup();
    return g_failures == 0 ? 0 : 1;
}
