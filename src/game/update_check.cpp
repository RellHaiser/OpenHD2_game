#include "game/update_check.h"

#if LS3D_PORTABLE && !defined(HD2_DEDICATED)

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <mutex>
#include <thread>

#include "common/https_get.h"
#include "common/json.h"
#include "game/game_version.h"

#if !LS3D_POSIX
#include <shellapi.h>
#elif !defined(_WIN32)
#include <spawn.h>
#include <sys/wait.h>
extern char **environ;
#endif

namespace update_check {

namespace {

// (An address of our own, which can be pointed elsewhere: a released game asks this one for ever.)
constexpr char HOST[] = "updates.openhd2.org", FILE_PATH[] = "/updates.json";
// (The tag follows. Never an address out of the file: whoever could change that could send the players anywhere.)
constexpr char PAGE[] = "https://github.com/RellHaiser/OpenHD2_game/releases/tag/";
constexpr int FORMAT = 1;
constexpr size_t MAX_FILE = 64 * 1024, MAX_TAG = 32;
constexpr int TIMEOUT_MS = 8000;

const char *const LINE = HD2_COMPAT_112 ? "1.12-compatible" : "full";
// The package's name (tools/build/package.py). A system without one is offered nothing.
#if defined(_WIN32)
#define SYSTEM_NAME "windows"
#elif defined(__APPLE__)
#define SYSTEM_NAME "macos"
#elif defined(__linux__)
#define SYSTEM_NAME "linux"
#else
#define SYSTEM_NAME "other"
#endif
#if defined(_M_X64) || defined(__x86_64__)
constexpr char PACKAGE[] = SYSTEM_NAME "-x64";
#elif defined(_M_ARM64) || defined(__aarch64__)
constexpr char PACKAGE[] = SYSTEM_NAME "-arm64";
#else
constexpr char PACKAGE[] = SYSTEM_NAME "-x86";
#endif
constexpr int OWN[3] = {GAME_VERSION_MAJOR, GAME_VERSION_MINOR, GAME_VERSION_PATCH};

// The thread's, and what it leaves for the game's. (Never deleted: the program may end before the thread does.)
struct S_State {
    std::mutex mutex;
    std::condition_variable changed;
    std::atomic<bool> cancel{false};
    bool started = false, done = false, taken = false;
    S_Release release;
    std::string note;
};
S_State &State()
{
    static S_State *state = new S_State;
    return *state;
}

bool ReadLocal(const char *path, std::string *text)
{
    std::FILE *file = std::fopen(path, "rb");
    if (!file)
        return false;
    text->resize(MAX_FILE);
    text->resize(std::fread(&(*text)[0], 1, MAX_FILE, file));
    std::fclose(file);
    return true;
}

void Run(const std::string &skipped)
{
    std::string file, note;
    S_Release release;
    const char *local = std::getenv("HD2_UPDATE_FILE");
    const bool read = local && *local ? ReadLocal(local, &file)
                                      : HttpsGet(HOST, FILE_PATH, MAX_FILE, TIMEOUT_MS, State().cancel, &file, &note);
    if (!read)
        note = "not checked (" + (note.empty() ? "HD2_UPDATE_FILE cannot be read" : note) + ")";
    else if (FindNewer(file, LINE, PACKAGE, OWN, skipped, &release, &note))
        note = "version " + release.version + " is available";
    S_State &state = State();
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.release = release;
        state.note = note;
        state.done = true;
    }
    state.changed.notify_all();
}

const json::Value *Member(const json::Value *object, const char *name)
{
    return object && object->IsObject() ? object->Find(name) : nullptr;
}

std::string Text(const json::Value *value) { return value && value->IsString() ? value->AsString() : std::string(); }

bool IsTag(const std::string &tag)
{
    for (const char c : tag)
        if (!(c >= '0' && c <= '9') && !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') && c != '.' && c != '-')
            return false;
    return !tag.empty() && tag.size() <= MAX_TAG;
}

} // namespace

bool ParseVersion(const std::string &text, int (&version)[3])
{
    version[0] = version[1] = version[2] = 0;
    int part = 0, digits = 0;
    for (const char c : text) {
        if (c == '.') {
            if (!digits || ++part > 2)
                return false;
            digits = 0;
        } else if (c >= '0' && c <= '9' && ++digits <= 4) {
            version[part] = version[part] * 10 + (c - '0');
        } else {
            return false;
        }
    }
    return digits && part > 0;
}

bool FindNewer(const std::string &file, const char *line, const char *package, const int (&own)[3], const std::string &skipped,
               S_Release *release, std::string *why)
{
    json::Value root;
    std::string error;
    if (!json::Parse(file, &root, &error)) {
        *why = "the update file cannot be read: " + error;
        return false;
    }
    const json::Value *format = Member(&root, "format");
    if (!format || !format->IsInteger() || format->AsInteger() != FORMAT) {
        *why = "the update file is of another format";
        return false;
    }
    const json::Value *entry = Member(Member(&root, "releases"), line);
    S_Release found;
    found.version = Text(Member(entry, "version"));
    found.tag = Text(Member(entry, "tag"));
    int version[3], passed[3];
    if (!ParseVersion(found.version, version) || !IsTag(found.tag)) {
        *why = std::string("the update file has no release of this build (") + line + ")";
        return false;
    }
    int order = 0;
    for (int i = 0; i < 3 && !order; ++i)
        order = version[i] - own[i];
    if (order <= 0) {
        *why = "this is the newest version";
        return false;
    }
    bool packaged = false;
    if (const json::Value *packages = Member(entry, "packages"); packages && packages->IsArray())
        for (const json::Value &name : packages->Items())
            packaged = packaged || Text(&name) == package;
    if (!packaged) {
        *why = "version " + found.version + " has no package for " + package;
        return false;
    }
    if (ParseVersion(skipped, passed) && passed[0] == version[0] && passed[1] == version[1] && passed[2] == version[2]) {
        *why = "version " + found.version + " is available; the player passed it over";
        return false;
    }
    *release = found;
    return true;
}

std::string OwnVersion()
{
    std::string version = std::to_string(OWN[0]) + "." + std::to_string(OWN[1]);
    if (OWN[2])
        version += "." + std::to_string(OWN[2]);
    return version;
}

void Start(const std::string &skipped)
{
    S_State &state = State();
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        if (state.started)
            return;
        state.started = true;
    }
    try {
        std::thread(Run, skipped).detach();
    } catch (const std::exception &) {   // (no thread to be had: not checked)
        std::lock_guard<std::mutex> lock(state.mutex);
        state.note = "not checked (no thread)";
        state.done = true;
    }
}

bool TakeResult(S_Release *release, std::string *note)
{
    S_State &state = State();
    std::lock_guard<std::mutex> lock(state.mutex);
    if (!state.done || state.taken)
        return false;
    state.taken = true;
    *release = state.release;
    *note = state.note;
    return true;
}

void Stop()
{
#if LS3D_POSIX   // (On Windows nothing that the thread uses ends before it: WinHTTP, the state.)
    S_State &state = State();
    state.cancel = true;
    std::unique_lock<std::mutex> lock(state.mutex);
    if (state.started)
        state.changed.wait_for(lock, std::chrono::milliseconds(1500), [&state] { return state.done; });
#endif
}

bool OpenPage(const S_Release &release)
{
    const std::string url = PAGE + release.tag;
#if !LS3D_POSIX
    return reinterpret_cast<INT_PTR>(ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
#elif defined(_WIN32)
    return false;
#else
#if defined(__APPLE__)
    const char *const opener = "open";
#else
    const char *const opener = "xdg-open";
#endif
    char *const arguments[] = {const_cast<char *>(opener), const_cast<char *>(url.c_str()), nullptr};
    pid_t child = 0;
    if (posix_spawnp(&child, opener, nullptr, nullptr, arguments, environ) != 0)
        return false;
    // (It ends when it has told the browser; somebody has to ask how.)
    std::thread([child] {
        int status;
        waitpid(child, &status, 0);
    }).detach();
    return true;
#endif
}

} // namespace update_check

#endif
