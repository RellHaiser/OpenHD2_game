// The files in the game's archives (see archive_files.h).
#include "common/archive_files.h"

#include <algorithm>

#include "common/crt.h"
#include "common/os_files.h"
#include "common/win_shim.h"
#include "ls3d/rw_data.h"

namespace {

void RW_DATA_CDECL AddFile(const char *fileName, const char *archiveName, void *context)
{
    const std::string archive = archiveName;
    const size_t slash = archive.find_last_of("\\/");
    static_cast<std::vector<S_ArchiveFile> *>(context)->push_back(
        {fileName, slash == std::string::npos ? archive : archive.substr(slash + 1)});
}

// dtaFindFiles, null in the original rw_data.dll, which the game runs with too: so it is not among the imports.
decltype(&dtaFindFiles) GetFindFiles()
{
#if LS3D_POSIX
    return dtaFindFiles;
#else
    const HMODULE dll = GetModuleHandleA("rw_data.dll");
#ifdef _WIN64
    const char *const name = "dtaFindFiles";
#else
    const char *const name = "_dtaFindFiles@16";
#endif
    return dll ? reinterpret_cast<decltype(&dtaFindFiles)>(reinterpret_cast<void *>(GetProcAddress(dll, name)))
               : nullptr;
#endif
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
    if (const auto find = GetFindFiles())
        find(beginning, ending, AddFile, &files);
    // (An archive's own order is that of its names' checksums.)
    std::stable_sort(files.begin(), files.end(), [](const S_ArchiveFile &a, const S_ArchiveFile &b) {
        return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
    });
    return files;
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
