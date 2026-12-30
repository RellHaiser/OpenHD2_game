// (port only) Listing the files in the mounted archives and folders. The original looks up names it is given and cannot list any.
#include "dta_archive.h"

#include <algorithm>
#include <cstring>
#include <set>
#include <utility>

namespace {

constexpr size_t NAME_TAIL = sizeof(S_DtaFileEntry::nameTail);

// Whether the entry's name can end with `ending` (upper case): its last characters are in the table, so no
// other file's header has to be read.
bool TailMatches(const S_DtaFileEntry &entry, const std::string &ending)
{
    const size_t length = entry.hash >> 16;
    if (length < ending.size())
        return false;
    const size_t tail = std::min(length, NAME_TAIL), compared = std::min(tail, ending.size());
    return std::memcmp(entry.nameTail + tail - compared, ending.data() + ending.size() - compared, compared) == 0;
}

// The full name of an entry's file, as the archive has it; false when dtaOpen could not find it by that name.
bool ReadName(const S_DtaArchiveTable &archive, const S_DtaFileEntry &entry, std::string &name)
{
    if (SetFilePointer(archive.file, static_cast<LONG>(entry.headerOffset), nullptr, FILE_BEGIN) ==
            INVALID_SET_FILE_POINTER &&
        GetLastError() != NO_ERROR) {
        return false;
    }
    S_DtaFileHeader header = {};
    DWORD read = 0;
    if (!ReadFile(archive.file, &header, sizeof(header), &read, nullptr) || read != sizeof(header))
        return false;
    DecryptBuffer(&header, sizeof(header), archive.key);
    const uint32_t length = (archive.version == 0 ? header.v0.nameLength : header.v1.nameLength) & 0x7FFFu;
    if (length == 0 || length != entry.hash >> 16)
        return false;
    name.resize(length);
    if (!ReadFile(archive.file, &name[0], length, &read, nullptr) || read != length)
        return false;
    DecryptBuffer(&name[0], length, archive.key);
    if (name.find('\0') != std::string::npos)
        return false;
    std::string upperName = name;
    UpperCase(upperName);
    uint16_t sum = 0;
    for (const char c : upperName)
        sum = static_cast<uint16_t>(sum + static_cast<uint8_t>(c));
    return sum == (entry.hash & 0xFFFF);
}

} // namespace

extern "C" RW_DATA_API int RW_DATA_CALL dtaFindFiles(const char *beginning, const char *ending, dtaFindCallback callback,
                                                     void *context)
{
    if (!beginning || !ending || !callback)
        return 0;
    std::string upperBeginning = beginning, upperEnding = ending;
    UpperCase(upperBeginning);
    UpperCase(upperEnding);
    std::vector<std::pair<std::string, std::string>> found;   // names, and their archives'

    C_DtaLock lock;
    std::set<std::string> known;
    // The archives in the order dtaOpen searches them.
    for (const bool prefer : {true, false}) {
        for (const S_DtaSearchSlot &slot : g_searchOrder) {
            if ((slot.prefer && !g_preferArchives) != prefer)
                continue;
            const S_DtaArchiveTable &archive = g_archiveTables[slot.table];
            const auto add = [&](const std::string &name, const std::string &upperName) {
                if (upperName.size() >= upperBeginning.size() + upperEnding.size() &&
                    upperName.compare(0, upperBeginning.size(), upperBeginning) == 0 &&
                    upperName.compare(upperName.size() - upperEnding.size(), upperEnding.size(), upperEnding) == 0 &&
                    known.insert(upperName).second) {
                    found.emplace_back(name, archive.fileName);
                }
            };
            for (const auto &file : archive.folder)
                add(file.second.name, file.first);
            for (const S_DtaFileEntry &entry : archive.entries) {
                std::string name;
                if (!TailMatches(entry, upperEnding) || !ReadName(archive, entry, name))
                    continue;
                std::string upperName = name;
                UpperCase(upperName);
                add(name, upperName);
            }
        }
    }
    lock.Unlock();
    // (The callback may open files and mount archives.)
    for (const auto &file : found)
        callback(file.first.c_str(), file.second.c_str(), context);
    return static_cast<int>(found.size());
}
