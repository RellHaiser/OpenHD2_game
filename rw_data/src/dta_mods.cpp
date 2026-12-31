// (port only) Mods: every .dta archive and every folder of the Mods folder is mounted ahead of the host's
// archives, so a file in a mod replaces the game's copy. Nothing in the host has to change: the
// host's first dtaCreate mounts the mods, and they are released again with the host's last archive.
// (The same feature as the Rust port's src/mods.rs, with the same load_order.txt and mods.log.)
//
// The Mods folder is the one next to the executable, or the folder named by the RW_DATA_MODS_DIR
// environment variable. The game, its dedicated server and rw_data.dll all sit in one folder.
//
// Mod archives are not encrypted: they are packed with a blank key
// (dta_pack.py MyMod Mods/MyMod.dta --key blank). One packed with a key is rejected: its ISD1 header
// and table fail their checksums with the blank key. (ISD0 archives have no checksums, so a wrong
// key goes unnoticed there unless the table falls outside the file; dta_pack.py writes ISD1.)
//
// A folder in Mods is an unpacked archive: Mods/MyMod/Models/w_colt.4ds is the file Models\w_colt.4ds. Its files are
// listed when it is mounted and opened where they are, so one that is changed needs no packing, and a new one needs the
// next start. It is a mod's when it has a folder in it (Models, Tables ...) or a mod.toml: others, such as one with a
// readme or with archives put away, are left alone, and the log says so. What begins with '.' is left out (.git). With an
// archive of the same name (MyMod/ and MyMod.dta) the folder is used, and not the archive that was packed from it.
//
// The first archive mounted is searched first, so it wins when two mods hold the same file. The
// order is alphabetical (ignoring case) unless Mods/load_order.txt says otherwise:
//
//   # Comments start with '#'; blank lines are skipped.
//   prefer_archives = yes      every archive is searched before loose files on disk
//   HighestPriority.dta        archives and folders in search order, the first one wins
//   Second                     (".dta" may be left out; names ignore case; a folder has the same name as its archive)
//   +Textures.dta              searched before loose files on disk (the other archives after)
//   -Disabled.dta              not mounted at all
//
// Those that the file does not name are mounted after the named ones, in
// alphabetical order. prefer_archives is the global switch of C_DtaArchive::SetPreferArchives: it
// applies to every archive, the game's own included, and is set back when the mods are released.
// Without it a loose file on disk overrides any archive except the ones marked '+'.
//
// A profile is another such file, Mods/profiles/<name>.txt, used in the place of load_order.txt; the mods that it does not
// name are off. The RW_DATA_MOD_PROFILE environment variable names it, or the first line of Mods/profile.txt; without one, or
// with "default", it is load_order.txt. The profile "vanilla" is always there, has no file, and has every mod off.
//
// dtaListMods and dtaSaveMods are for a host that lets the player choose: all mods, and another order into load_order.txt, or
// into the profile that is used.
//
// What was mounted, and any problem, is written to Mods/mods.log (rewritten by the first mount of a
// process, appended to by later ones). Errors of the mod archives while they are mounted go to the
// log, not to the host's error callback.
#include "dta_archive.h"
#include "dta_load_order.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <utility>
#include <vector>

#if LS3D_POSIX
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#elif defined(__FreeBSD__)
#include <sys/sysctl.h>
#include <sys/types.h>
#endif
#endif

namespace {

const char *const MODS_DIR_VARIABLE = "RW_DATA_MODS_DIR";
const char *const PROFILE_VARIABLE = "RW_DATA_MOD_PROFILE";
const char *const LOAD_ORDER = "load_order.txt";
const char *const PROFILE = "profile.txt";
const char *const PROFILES = "profiles";
const char *const LOG_NAME = "mods.log";
const char *const DESCRIPTION = "mod.toml";
#if LS3D_POSIX
const char SEPARATOR = '/';
#else
const char SEPARATOR = '\\';
#endif

std::string Join(const std::string &dir, const std::string &name)
{
    if (!dir.empty() && (dir.back() == '/' || dir.back() == '\\'))
        return dir + name;
    return dir + SEPARATOR + name;
}

// The folder of the executable, or "" when it cannot be found.
std::string ExecutableDir()
{
    std::string path;
#if !LS3D_POSIX
    char buffer[MAX_PATH];
    const DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        return std::string();
    path.assign(buffer, length);
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> buffer(size + 1);
    if (_NSGetExecutablePath(buffer.data(), &size) != 0)
        return std::string();
    path = buffer.data();
#elif defined(_WIN32)   // (MinGW with LS3D_FORCE_POSIX: no <windows.h> here)
    if (_pgmptr == nullptr)
        return std::string();
    path = _pgmptr;
#elif defined(__FreeBSD__)
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PATHNAME, -1};
    char buffer[4096];
    size_t size = sizeof(buffer);
    if (sysctl(mib, 4, buffer, &size, nullptr, 0) != 0)
        return std::string();
    path = buffer;
#else
    char buffer[4096];
    const ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (length <= 0)
        return std::string();
    path.assign(buffer, static_cast<size_t>(length));
#endif
    const size_t slash = path.find_last_of("\\/");
    return slash == std::string::npos ? std::string() : path.substr(0, slash);
}

// An environment variable; "" when it is not set.
std::string Variable(const char *name)
{
#if !LS3D_POSIX
    // The process's environment, not the C runtime's copy (the DLL links its own runtime, whose copy
    // is taken when it loads).
    char variable[MAX_PATH];
    const DWORD length = GetEnvironmentVariableA(name, variable, MAX_PATH);
    return length > 0 && length < MAX_PATH ? std::string(variable, length) : std::string();
#else
    const char *variable = std::getenv(name);
    return variable != nullptr ? variable : "";
#endif
}

// RW_DATA_MODS_DIR, or Mods next to the executable; "" when neither can be found.
std::string ModsDir()
{
    const std::string variable = Variable(MODS_DIR_VARIABLE);
    if (!variable.empty())
        return variable;
    const std::string exe = ExecutableDir();
    return exe.empty() ? std::string() : Join(exe, "Mods");
}

// Mods/mods.log; writing failures are ignored.
class C_ModsLog {
public:
    explicit C_ModsLog(const std::string &dir)
    {
        m_file = std::fopen(Join(dir, LOG_NAME).c_str(), g_mods.logStarted ? "a" : "w");
        g_mods.logStarted = true;
    }
    ~C_ModsLog()
    {
        if (m_file != nullptr)
            std::fclose(m_file);
    }
    C_ModsLog(const C_ModsLog &) = delete;
    C_ModsLog &operator=(const C_ModsLog &) = delete;

    void Line(const std::string &text)
    {
        if (m_file != nullptr)
            std::fprintf(m_file, "%s\n", text.c_str());
    }

private:
    std::FILE *m_file = nullptr;
};

// The whole file, read from disk (not through the archives); false when it cannot be read.
bool ReadWholeFile(const std::string &path, std::string &text)
{
    std::FILE *file = std::fopen(path.c_str(), "rb");
    if (file == nullptr)
        return false;
    char buffer[4096];
    size_t n;
    while ((n = std::fread(buffer, 1, sizeof(buffer), file)) > 0)
        text.append(buffer, n);
    std::fclose(file);
    return true;
}

// What a folder of the disk has in it, without what begins with '.'.
struct S_DiskEntry {
    std::string name;
    bool isFolder;
};
std::vector<S_DiskEntry> ReadFolder(const std::string &dir)
{
    std::vector<S_DiskEntry> entries;
#if LS3D_POSIX
    DIR *d = opendir(dir.c_str());
    if (d == nullptr)
        return entries;
    while (const dirent *entry = readdir(d)) {
        const std::string name = entry->d_name;
        struct stat info;
        if (name[0] != '.' && stat(Join(dir, name).c_str(), &info) == 0)
            entries.push_back({name, S_ISDIR(info.st_mode) != 0});
    }
    closedir(d);
#else
    WIN32_FIND_DATAA found;
    const HANDLE find = FindFirstFileA(Join(dir, "*").c_str(), &found);
    if (find == INVALID_HANDLE_VALUE)
        return entries;
    do {
        const std::string name = found.cFileName;
        if (name[0] != '.')
            entries.push_back({name, (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0});
    } while (FindNextFileA(find, &found));
    FindClose(find);
#endif
    // (The same order everywhere: of two names that differ in case alone, the first counts.)
    std::sort(entries.begin(), entries.end(), [](const S_DiskEntry &a, const S_DiskEntry &b) { return a.name < b.name; });
    return entries;
}

// The file with the mods' order: load_order.txt, or the profile's.
struct S_OrderFile {
    std::string name = LOAD_ORDER;                     // in the Mods folder; empty: "vanilla", which has no file
    bool isProfile = false;
};
S_OrderFile FindOrderFile(const std::string &dir, C_ModsLog *log)
{
    std::string profile = Variable(PROFILE_VARIABLE), text;
    if (profile.empty() && ReadWholeFile(Join(dir, PROFILE), text))
        profile = ParseProfileName(text);
    S_OrderFile order;
    if (profile.empty() || SameName(profile, "default"))
        return order;
    if (SameName(profile, "vanilla")) {
        order = {std::string(), true};
    } else if (IsProfileName(profile)) {
        for (const S_DiskEntry &entry : ReadFolder(Join(dir, PROFILES))) {
            if (!entry.isFolder && SameName(entry.name, profile + ".txt"))
                order = {Join(PROFILES, entry.name), true};
        }
    }
    if (log != nullptr)
        log->Line(order.isProfile ? "Profile: " + profile
                                  : "ERROR: there is no profile '" + profile + "' in " + Join(dir, PROFILES) + ": " + LOAD_ORDER + " is used");
    return order;
}

// Reads it (see the comment at the top); without one: an empty order.
S_LoadOrder ReadLoadOrder(const std::string &dir, const S_OrderFile &file, C_ModsLog *log)
{
    std::string text;
    std::vector<std::string> problems;
    if (!file.name.empty())
        ReadWholeFile(Join(dir, file.name), text);
    S_LoadOrder order = ParseLoadOrder(text, &problems, file.name);
    order.othersOff = file.isProfile;
    if (log != nullptr) {
        for (const std::string &problem : problems)
            log->Line("ERROR: " + problem);
    }
    return order;
}

// The files in a mod's folder and the folders below it. `inside`: the names' beginning, "Models\\".
void AddFiles(const std::string &dir, const std::string &inside, int depth, DtaFolder &files)
{
    constexpr int DEEPEST = 32;   // (a link can lead back to a folder above)
    for (const S_DiskEntry &entry : ReadFolder(dir)) {
        const std::string path = Join(dir, entry.name), name = inside + entry.name;
        if (entry.isFolder) {
            if (depth < DEEPEST)
                AddFiles(path, name + '\\', depth + 1, files);
            continue;
        }
        std::string upperName = name;
        UpperCase(upperName);
        files.emplace(upperName, S_DtaFolderFile{name, path});
    }
}

// An archive or a mod's folder in Mods.
struct S_FoundMod {
    std::string file;   // its name: "MyMod.dta", "MyMod"
    std::string name;   // what load_order.txt calls it, with ".dta"
    bool isFolder;
};

// Those of the Mods folder, alphabetical ignoring case.
std::vector<S_FoundMod> FindMods(const std::string &dir, const S_LoadOrder &config, C_ModsLog *log)
{
    std::vector<S_FoundMod> mods;
    const std::vector<S_DiskEntry> entries = ReadFolder(dir);
    for (const S_DiskEntry &entry : entries) {
        const std::string name = WithDtaExtension(entry.name);
        if (!entry.isFolder)
            continue;
        const std::vector<S_DiskEntry> inside = ReadFolder(Join(dir, entry.name));
        const bool isMod = std::any_of(inside.begin(), inside.end(), [](const S_DiskEntry &e) {
            return e.isFolder || SameName(e.name, DESCRIPTION);
        });
        if (isMod) {
            mods.push_back({entry.name, name, true});
        } else if (log != nullptr && !config.IsDisabled(name) && !SameName(entry.name, PROFILES)) {
            const bool archives = std::any_of(inside.begin(), inside.end(),
                                              [](const S_DiskEntry &e) { return HasDtaExtension(e.name); });
            log->Line("Not a mod's folder: " + Join(dir, entry.name) +
                     (archives ? " (its archives have to be in the Mods folder itself)"
                               : " (a mod's has folders like Models or Tables in it, or a mod.toml)"));
        }
    }
    const size_t folders = mods.size();
    for (const S_DiskEntry &entry : entries) {
        if (entry.isFolder || entry.name.size() <= 4 || !HasDtaExtension(entry.name))
            continue;
        const auto end = mods.begin() + static_cast<std::ptrdiff_t>(folders);
        const auto folder = std::find_if(mods.begin(), end, [&](const S_FoundMod &m) { return SameName(m.name, entry.name); });
        if (folder == end)
            mods.push_back({entry.name, entry.name, false});
        else if (log != nullptr && !config.IsDisabled(entry.name))
            log->Line("Mod archive not used: " + Join(dir, entry.name) + " (the folder " + folder->file + " is, in its place)");
    }
    std::stable_sort(mods.begin(), mods.end(),
                     [](const S_FoundMod &a, const S_FoundMod &b) { return Lower(a.name) < Lower(b.name); });
    return mods;
}

struct S_OrderedMod {
    S_FoundMod mod;
    bool prefer, disabled;
};

// The mods in their order, those that are off too: first the file's, then the others.
std::vector<S_OrderedMod> InOrder(const std::vector<S_FoundMod> &found, const S_LoadOrder &config)
{
    std::vector<S_OrderedMod> order;
    for (const S_LoadOrder::S_Mod &named : config.mods) {
        const auto mod = std::find_if(found.begin(), found.end(), [&](const S_FoundMod &f) { return SameName(f.name, named.name); });
        if (mod != found.end())
            order.push_back({*mod, named.prefer, named.disabled});
    }
    for (const S_FoundMod &mod : found) {
        if (config.Find(mod.name) == nullptr)
            order.push_back({mod, false, config.othersOff});
    }
    return order;
}

std::string ErrorNames(const std::vector<int> &errors)
{
    std::string text;
    for (int error : errors) {
        if (!text.empty())
            text += ", ";
        switch (error) {
        case DTA_ERROR_OPEN: text += "open"; break;
        case DTA_ERROR_SIZE: text += "size"; break;
        case DTA_ERROR_CHECKSUM: text += "checksum"; break;
        case DTA_ERROR_FORMAT: text += "format"; break;
        case DTA_ERROR_MEMORY: text += "memory"; break;
        case DTA_ERROR_READ: text += "read"; break;
        default: text += "?"; break;
        }
    }
    return text;
}

// While mounting, the errors of the mod archives are collected here instead of going to the host's
// callback (the lock is held throughout, so the callback cannot be changed meanwhile).
std::vector<int> *s_capturedErrors = nullptr;

void RW_DATA_CDECL CaptureError(C_DtaArchive *, const char *, int error)
{
    if (s_capturedErrors != nullptr)
        s_capturedErrors->push_back(error);
}

enum E_ModCheck { MOD_OK, MOD_NOT_ARCHIVE, MOD_KEYED };

// Reads the archive's header with the blank key before it is mounted: the table loader trusts the
// table's offset and size, which a keyed archive decrypts to garbage.
E_ModCheck CheckModArchive(const std::string &path, std::vector<int> &errors)
{
    const HANDLE file = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        errors.push_back(DTA_ERROR_OPEN);
        return MOD_NOT_ARCHIVE;
    }
    E_ModCheck result = MOD_OK;
    const DWORD fileSize = SetFilePointer(file, 0, nullptr, FILE_END);
    SetFilePointer(file, 0, nullptr, FILE_BEGIN);
    uint8_t header[0x18] = {};
    DWORD read = 0;
    uint32_t magic = 0;
    if (!ReadFile(file, header, sizeof(header), &read, nullptr) || read < 4) {
        errors.push_back(DTA_ERROR_SIZE);
        result = MOD_NOT_ARCHIVE;
    } else {
        std::memcpy(&magic, header, 4);
        if (magic != DTA_MAGIC_ISD0 && magic != DTA_MAGIC_ISD1) {
            errors.push_back(DTA_ERROR_FORMAT);
            result = MOD_NOT_ARCHIVE;
        } else if (read < (magic == DTA_MAGIC_ISD1 ? 0x18u : 0x14u)) {
            errors.push_back(DTA_ERROR_SIZE);
            result = MOD_NOT_ARCHIVE;
        } else {
            uint32_t fields[5];   // with the blank key the fields are stored as they are
            std::memcpy(fields, header + 4, sizeof(fields));
            const uint64_t tableEnd = static_cast<uint64_t>(fields[1]) + fields[2];
            if (magic == DTA_MAGIC_ISD1) {
                const uint32_t headerChecksum = fields[4];
                std::memset(header + 0x14, 0, 4);
                if (headerChecksum != Checksum16(header, sizeof(header), CHECKSUM_SEED))
                    errors.push_back(DTA_ERROR_CHECKSUM);
                if (tableEnd != fileSize)
                    errors.push_back(DTA_ERROR_SIZE);
            } else if (tableEnd > fileSize) {
                errors.push_back(DTA_ERROR_SIZE);
            }
            if (!errors.empty())
                result = MOD_KEYED;
        }
    }
    CloseHandle(file);
    return result;
}

// Mounts an archive of Mods, at the end of the search order: null, and why not, when it cannot be read. Its errors do not
// go to the host's callback.
C_DtaRead *MountArchive(const std::string &path, std::string &problem)
{
    std::vector<int> errors;
    const E_ModCheck check = CheckModArchive(path, errors);
    if (check != MOD_OK) {
        problem = (check == MOD_NOT_ARCHIVE ? "is not a .dta archive"
                                            : "could not be read: it must be packed with a blank key") +
                  (" (" + ErrorNames(errors) + ")");
        return nullptr;
    }

    const dtaErrorCallback hostCallback = g_errorCallback;
    s_capturedErrors = &errors;
    g_errorCallback = CaptureError;
    bool ok = false;
    C_DtaRead *archive = new (std::nothrow) C_DtaRead(path.c_str(), ok);
    bool loaded = false;
    if (archive != nullptr && ok)
        loaded = archive->SetKey(0, 0);
    g_errorCallback = hostCallback;
    s_capturedErrors = nullptr;

    if (archive == nullptr || !ok) {
        if (archive == nullptr)
            errors.push_back(DTA_ERROR_MEMORY);
        problem = "is not a .dta archive (" + ErrorNames(errors) + ")";
        if (archive != nullptr)
            archive->Release();   // (it leaks, as a failed dtaCreate does)
        return nullptr;
    }
    if (!loaded || !errors.empty()) {
        problem = "could not be read: it must be packed with a blank key (" + ErrorNames(errors) + ")";
        archive->Release();   // the one reference of the constructor: unmounts it
        return nullptr;
    }
    return archive;
}

// The Mods folder; "" when there is none.
std::string ExistingModsDir()
{
    const std::string dir = ModsDir();
    const DWORD attributes = dir.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesA(dir.c_str());
    return attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ? std::string() : dir;
}

// A mod's mod.toml, whole; false when it has none or it is too large. (An archive that is not mounted is, meanwhile.)
bool ReadDescription(const S_FoundMod &mod, const std::string &path, C_DtaRead *mounted, std::string &text)
{
    constexpr int LARGEST = 64 * 1024;
    if (mod.isFolder) {
        for (const S_DiskEntry &entry : ReadFolder(path)) {
            if (!entry.isFolder && SameName(entry.name, DESCRIPTION))
                return ReadWholeFile(Join(path, entry.name), text) && text.size() <= LARGEST;
        }
        return false;
    }
    if (mounted != nullptr)
        return ReadFromArchive(mounted, DESCRIPTION, LARGEST, text);
    std::string problem;
    C_DtaRead *const archive = MountArchive(path, problem);
    if (archive == nullptr)
        return false;
    const bool read = ReadFromArchive(archive, DESCRIPTION, LARGEST, text);
    archive->Release();
    return read;
}

} // namespace

void ModsMount()
{
    g_mods.mounted = true;
    g_mods.failed.clear();
    const std::string dir = ExistingModsDir();
    if (dir.empty())
        return;
    C_ModsLog log(dir);
    log.Line("Mods folder: " + dir);

    const S_OrderFile orderFile = FindOrderFile(dir, &log);
    const S_LoadOrder config = ReadLoadOrder(dir, orderFile, &log);
    const std::vector<S_FoundMod> found = FindMods(dir, config, &log);
    for (const S_LoadOrder::S_Mod &named : config.mods) {
        if (!named.disabled &&
            std::none_of(found.begin(), found.end(), [&](const S_FoundMod &f) { return SameName(f.name, named.name); }))
            log.Line("ERROR: '" + named.name + "' is in " + orderFile.name + " but not in the Mods folder");
    }

    const std::vector<S_OrderedMod> order = InOrder(found, config);
    for (const S_OrderedMod &entry : order) {
        if (entry.disabled)
            continue;
        const std::string path = Join(dir, entry.mod.file);
        C_DtaRead *archive;
        if (entry.mod.isFolder) {
            DtaFolder files;
            AddFiles(path, "", 1, files);
            archive = new (std::nothrow) C_DtaRead(path, std::move(files));
        } else {
            std::string problem;
            archive = MountArchive(path, problem);
            if (archive == nullptr)
                log.Line("ERROR: '" + path + "' " + problem);
        }
        if (archive == nullptr) {
            g_mods.failed.push_back(path);
            continue;
        }
        if (entry.prefer) {
            for (S_DtaSearchSlot &slot : g_searchOrder) {
                if (slot.archive == archive)
                    slot.prefer = true;
            }
        }
        g_mods.archives.push_back(archive);
        ++g_leaks.modArchives;
        log.Line((entry.mod.isFolder ? "Mod folder " : "Mod archive ") + std::to_string(g_mods.archives.size()) + ": " + path +
                 (entry.prefer ? " (searched before loose files)" : ""));
    }

    for (const S_OrderedMod &entry : order) {
        if (entry.disabled)
            log.Line((entry.mod.isFolder ? "Mod folder disabled: " : "Mod archive disabled: ") + Join(dir, entry.mod.file));
    }

    if (config.preferArchives >= 0) {
        g_mods.savedPreferArchives = g_preferArchives ? 1 : 0;
        g_preferArchives = config.preferArchives != 0;
        log.Line(std::string("prefer_archives = ") + (config.preferArchives ? "yes" : "no"));
    }
}

RW_DATA_API int RW_DATA_CALL dtaReadFolders()
{
    C_DtaLock lock;
    int folders = 0;
    for (S_DtaArchiveTable &table : g_archiveTables) {
        if (!table.isFolder)
            continue;
        // (One that is gone for now, while it is being replaced, has none.)
        DtaFolder files;
        AddFiles(table.fileName, "", 1, files);
        table.folder.swap(files);
        ++folders;
    }
    return folders;
}

RW_DATA_API int RW_DATA_CALL dtaListMods(dtaModCallback callback, void *context)
{
    C_DtaLock lock;
    const std::string dir = ExistingModsDir();
    if (dir.empty() || callback == nullptr)
        return 0;
    const S_LoadOrder config = ReadLoadOrder(dir, FindOrderFile(dir, nullptr), nullptr);
    const std::vector<S_OrderedMod> order = InOrder(FindMods(dir, config, nullptr), config);
    for (const S_OrderedMod &entry : order) {
        const std::string path = Join(dir, entry.mod.file);
        const auto archive = std::find_if(g_mods.archives.begin(), g_mods.archives.end(),
                                          [&](C_DtaRead *a) { return path == a->GetName(); });
        const bool mounted = archive != g_mods.archives.end();
        const bool failed = std::find(g_mods.failed.begin(), g_mods.failed.end(), path) != g_mods.failed.end();
        std::string text;
        const bool described = ReadDescription(entry.mod, path, mounted ? *archive : nullptr, text);
        const S_DtaMod mod = {entry.mod.file.c_str(),
                              (entry.mod.isFolder ? DTA_MOD_FOLDER : 0) | (entry.disabled ? 0 : DTA_MOD_ENABLED) |
                                  (mounted ? DTA_MOD_MOUNTED : 0) | (failed ? DTA_MOD_FAILED : 0),
                              described ? text.data() : nullptr, static_cast<int>(described ? text.size() : 0)};
        callback(&mod, context);
    }
    return static_cast<int>(order.size());
}

RW_DATA_API bool RW_DATA_CALL dtaSaveMods(const char *const *files, const int *enabled, int count)
{
    C_DtaLock lock;
    const std::string dir = ExistingModsDir();
    const S_OrderFile orderFile = dir.empty() ? S_OrderFile{std::string(), false} : FindOrderFile(dir, nullptr);
    if (orderFile.name.empty())
        return false;
    std::vector<S_ModChoice> mods;
    for (int i = 0; i < count; ++i)
        mods.push_back({files[i], enabled[i] != 0});
    const std::string path = Join(dir, orderFile.name);
    std::string old;
    const bool there = ReadWholeFile(path, old);
    if (!there && GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES)
        return false;                                   // (it is there and cannot be read: not to be lost)
    const std::string text = ChangeLoadOrder(old, mods);
    if (there && text == old)
        return true;
    const int file = dtaOpenWrite(path.c_str(), DTA_WRITE_CREATE_ALWAYS | DTA_WRITE_TEMP_FILE);
    if (file == DTA_INVALID_HANDLE)
        return false;
    dtaWrite(file, text.data(), static_cast<int>(text.size()));
    dtaClose(file);
    std::string written;
    if (ReadWholeFile(path, written) && written == text)
        return true;
    // (dtaClose leaves the new file beside the old one when it cannot take its place. Without the old one it is all there is.)
    if (there && written == old)
        DeleteFileA((path + ".tmp").c_str());
    return false;
}

bool IsModArchive(const C_DtaRead *archive)
{
    return std::find(g_mods.archives.begin(), g_mods.archives.end(), archive) != g_mods.archives.end();
}

void ModsUnmount()
{
    g_mods.mounted = false;
    if (g_mods.savedPreferArchives >= 0) {
        g_preferArchives = g_mods.savedPreferArchives != 0;
        g_mods.savedPreferArchives = -1;
    }
    std::vector<C_DtaRead *> archives;
    archives.swap(g_mods.archives);
    for (C_DtaRead *archive : archives) {
        --g_leaks.modArchives;
        archive->Release();   // the library's one reference
    }
}
