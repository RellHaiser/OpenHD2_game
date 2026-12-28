// The files in the game's archives (see archive_files.h).
#include "common/archive_files.h"

#include <algorithm>
#include <utility>

#include "common/crt.h"
#include "common/os_files.h"
#include "common/win_shim.h"
#include "ls3d/rw_data.h"

namespace {

// A file's name without its folder.
std::string NameOnly(const std::string &path)
{
    const size_t slash = path.find_last_of("\\/");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

void RW_DATA_CDECL AddFile(const char *fileName, const char *archiveName, void *context)
{
    static_cast<std::vector<S_ArchiveFile> *>(context)->push_back({fileName, NameOnly(archiveName)});
}

// The port's own exports of rw_data.dll, null in the original's, which the game runs with too: so they are not among the
// imports.
#if LS3D_POSIX
#define FIND_EXPORT(name, bytes) (&name)
#else
template <class T> T FindExport(const char *name)
{
    const HMODULE dll = GetModuleHandleA("rw_data.dll");
    return dll ? reinterpret_cast<T>(reinterpret_cast<void *>(GetProcAddress(dll, name))) : nullptr;
}
#ifdef _WIN64
#define FIND_EXPORT(name, bytes) FindExport<decltype(&name)>(#name)
#else
#define FIND_EXPORT(name, bytes) FindExport<decltype(&name)>("_" #name "@" #bytes)
#endif
#endif

// An open file, whole, and closed; false when it cannot be read or is larger.
bool ReadOpenFile(int file, int largest, std::string &content)
{
    const int size = dtaSeek(file, 0, 2);
    dtaSeek(file, 0, 0);
    bool read = size >= 0 && size <= largest;
    if (read) {
        content.resize(static_cast<size_t>(size));
        read = size == 0 || dtaRead(file, &content[0], size) == size;
    }
    dtaClose(file);
    return read;
}

} // namespace

bool FileInGame(const char *path)
{
    const int file = dtaOpen(path, false);
    if (file == -1)
        return false;
    dtaClose(file);
    return true;
}

std::vector<S_ArchiveFile> FindArchiveFiles(const char *beginning, const char *ending)
{
    std::vector<S_ArchiveFile> files;
    if (const auto find = FIND_EXPORT(dtaFindFiles, 16))
        find(beginning, ending, AddFile, &files);
    // (An archive's own order is that of its names' checksums.)
    std::stable_sort(files.begin(), files.end(), [](const S_ArchiveFile &a, const S_ArchiveFile &b) {
        return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
    });
    return files;
}

std::vector<S_FileCopy> ReadFileCopies(const char *path, int largest)
{
    std::vector<S_FileCopy> copies;
    const auto openCopy = FIND_EXPORT(dtaOpenCopy, 12);
    for (int i = 0; i == 0 || openCopy; ++i) {
        S_DtaCopy from = {DTA_SOURCE_DISK, ""};
        const int file = openCopy ? openCopy(path, i, &from) : dtaOpen(path, false);
        if (file == -1)
            break;
        S_FileCopy copy;
        copy.source = from.source == DTA_SOURCE_DISK ? FILE_ON_DISK : from.source == DTA_SOURCE_MOD ? FILE_IN_MOD : FILE_IN_ARCHIVE;
        copy.archive = NameOnly(from.archive);
        if (ReadOpenFile(file, largest, copy.content))
            copies.push_back(std::move(copy));
    }
    return copies;
}

bool CopyFromGame(const char *path, const char *to)
{
    const int from = dtaOpen(path, false);
    if (from == -1)
        return false;
    int left = dtaSeek(from, 0, 2);
    const int file = left > 0 && dtaSeek(from, 0, 0) == 0
        ? dtaOpenWrite(to, DTA_WRITE_CREATE_ALWAYS | DTA_WRITE_CLEAR_READONLY) : -1;
    std::vector<char> buffer(0x10000);
    while (file != -1 && left > 0) {
        const int size = std::min(left, static_cast<int>(buffer.size()));
        if (dtaRead(from, buffer.data(), size) != size || dtaWrite(file, buffer.data(), size) != size)
            break;
        left -= size;
    }
    dtaClose(from);
    if (file == -1)
        return false;
    return dtaClose(file) && left == 0;
}
