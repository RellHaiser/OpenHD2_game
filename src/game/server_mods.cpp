// A server's mods in a network game (see server_mods.h).
#include "game/server_mods.h"

#include <algorithm>
#include <utility>

#include "common/archive_files.h"
#include "game/compat_112.h"
#include "game/game_app.h"
#include "game/host_options.h"
#include "game/improved_options.h"
#include "game/mod_profiles.h"
#include "game/mods.h"
#include "ls3d/igraph.h"
#include "net/mod_server.h"

namespace server_mods {

namespace {

constexpr int NOT_SET = -2;
int g_port = NOT_SET, g_speed = NOT_SET;                // the console's

C_ModServer g_server;
C_ModClient g_client;
bool g_asked = false;                                   // an answer is waited for
std::vector<S_ModFile> g_own;                           // the player's, as they were when it was asked
std::vector<S_ModFile> g_order;                         // to be saved, once all is fetched

mod_share::S_Mod SharedMod(const mods::S_Listed &mod)
{
    mod_share::S_Mod shared;
    shared.file = mod.file.file;
    shared.id = mod.about.id;
    shared.name = mod.about.name;
    shared.version = mod.about.version;
    return shared;
}

}  // namespace

int DownloadPort()
{
    return g_port == NOT_SET ? improved::DownloadPort() : g_port;
}

void SetDownloadPort(int port)
{
    g_port = std::max(PORT_BY_SESSION, std::min(port, 0xFFFF));
}

int DownloadSpeed()
{
    return g_speed == NOT_SET ? improved::DownloadSpeed() : g_speed;
}

void SetDownloadSpeed(int speed)
{
    g_speed = std::max(0, std::min(speed, improved::DOWNLOAD_SPEED_MOST));
}

int PortFor(int sessionPort)
{
    const int port = DownloadPort();
    if (port != PORT_BY_SESSION)
        return port;
    return sessionPort + mod_share::PORT_OFFSET <= 0xFFFF ? sessionPort + mod_share::PORT_OFFSET : 0;
}

int Open(int sessionPort)
{
    Close();
    const int port = PortFor(sessionPort);
    if (HD2_COMPAT_112 || port == 0 || !CanListMods())
        return 0;
    const bool give = host_options::GetOwn(host_options::GIVE_MODS);
    std::vector<C_ModServer::S_Shared> shared;
    int given = 0;
    for (const mods::S_Listed &mod : mods::List()) {
        if (!mod.file.mounted)
            continue;
        C_ModServer::S_Shared entry;
        entry.mod = SharedMod(mod);
        if (!mod.file.folder)
            entry.path = ModPath(mod.file.file);
        entry.mod.given = give && mod.about.download && !mod.file.folder && mod_share::IsFileName(mod.file.file);
        if (give && !entry.mod.given) {
            const char *const why = mod.file.folder       ? "it is a folder: pack it into a .dta archive"
                                    : !mod.about.download ? "its mod.toml says so"
                                                          : "its file's name has characters that other computers may not take";
            GetGameApp()->PrintMessage((mod.file.file + " is not given to players: " + why).c_str());
        }
        given += entry.mod.given ? 1 : 0;
        shared.push_back(std::move(entry));
    }
    if (shared.empty())
        return 0;                                       // (nothing to tell: no port is opened)
    const size_t count = shared.size();
    std::string error;
    if (!g_server.Start(port, std::move(shared), DownloadSpeed(), &error)) {
        GetGameApp()->PrintMessage(("Players are not told which mods they lack: TCP port " + std::to_string(port) + ": " + error).c_str());
        return 0;
    }
    std::string line = "Players are told which mods they lack on TCP port " + std::to_string(port) + ": " + std::to_string(count) +
                       " in use, " + std::to_string(given) + " to download";
    if (given > 0 && DownloadSpeed() > 0)
        line += ", at most " + std::to_string(DownloadSpeed()) + " KB a second";
    GetGameApp()->PrintMessage(line.c_str());
    return g_server.Port();
}

void Close()
{
    g_server.Stop();
}

void Update()
{
    if (g_server.Port() == 0)
        return;
    for (const std::string &note : g_server.TakeNotes())
        GetGameApp()->PrintMessage(note.c_str());
}

void Ask(uint32_t address, int port)
{
    Forget();
    if (HD2_COMPAT_112 || port <= 0 || port > 0xFFFF || !CanListMods())
        return;
    std::vector<C_ModClient::S_Own> own;
    for (const mods::S_Listed &mod : mods::List()) {
        g_own.push_back(mod.file);
        own.push_back({SharedMod(mod), mod.file.folder ? std::string() : ModPath(mod.file.file)});
    }
    g_client.Ask(address, port, std::move(own));
    g_asked = true;
}

void Forget()
{
    g_client.Cancel();
    g_asked = false;
    g_own.clear();
    g_order.clear();
}

bool TakeComparison(mod_comparison::S_Comparison &comparison)
{
    if (!g_asked)
        return false;
    const C_ModClient::E_State state = g_client.State();
    if (state == C_ModClient::ASKING)
        return false;
    g_asked = false;
    if (state != C_ModClient::LISTED) {
        dbgPrintf("The server's mods are not known: %s", g_client.Error().c_str());
        return false;
    }
    comparison = mod_comparison::Compare(g_client.Mods(), g_own, g_client.Own());
    return comparison.Differs();
}

void Apply(const mod_comparison::S_Comparison &comparison)
{
    const mod_comparison::S_Plan plan = mod_comparison::Plan(comparison, g_own);
    g_order = plan.order;
    std::vector<C_ModClient::S_Fetch> files;
    for (const mod_comparison::S_Plan::S_Fetched &fetched : plan.fetch)
        files.push_back({fetched.mod, ModPath(fetched.file)});
    if (!files.empty())
        MakeModsFolder();
    g_client.Fetch(std::move(files));
}

S_Progress GetProgress()
{
    S_Progress progress;
    switch (g_client.State()) {
    case C_ModClient::FETCHING:
        progress.state = FETCHING;
        progress.done = g_client.Done();
        progress.total = g_client.Total();
        break;
    case C_ModClient::FETCHED:
        progress.state = mod_profiles::MakeChangeable() && SaveModOrder(g_order) ? DONE : FAILED;
        if (progress.state == FAILED)
            dbgPrintf("The mods were downloaded, but Mods\\load_order.txt cannot be written");
        g_client.Cancel();
        break;
    case C_ModClient::FAILED:
        if (g_asked)
            break;                                      // (the list's: TakeComparison's)
        progress.state = FAILED;
        dbgPrintf("Mods not downloaded: %s", g_client.Error().c_str());
        g_client.Cancel();
        break;
    default:
        break;
    }
    return progress;
}

uint64_t SizeOf(const mod_comparison::S_Comparison &comparison)
{
    return mod_comparison::Plan(comparison, g_own).Size();
}

}  // namespace server_mods
