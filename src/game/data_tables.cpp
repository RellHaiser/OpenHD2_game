// The port's own tables (see data_tables.h).
#include "game/data_tables.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "common/ci_path.h"
#include "common/crt.h"
#include "common/os_files.h"
#include "game/compat_112.h"
#include "ls3d/igraph.h"                                // dbgPrintf
#include "ls3d/rw_data.h"

namespace data_tables {

namespace {

const char *const FOLDER = "Tables\\OpenHD2";
const char *const ERRORS_LOG = "Tables\\OpenHD2\\errors.log";
constexpr int SEEK_FROM_START = 0;
constexpr int SEEK_FROM_END = 2;
// More than any table has.
constexpr int MAX_FILE_SIZE = 16 * 1024 * 1024;

void AddLayer(const std::string &text, const std::string &file, CheckFunction check, toml_file::S_Value &table,
              std::vector<std::string> &problems)
{
    toml_file::S_Value layer;
    std::string error;
    if (!toml_file::Parse(text, file, layer, error)) {
        problems.push_back(error + " (nothing of the file is used)");
        return;
    }
    check(layer, problems);
    toml_file::Merge(table, std::move(layer));
}

}  // namespace

bool ReadGameFile(const std::string &path, std::string &content)
{
    content.clear();
    const int file = dtaOpen(path.c_str(), 0);
    if (file < 0)
        return false;
    const int size = dtaSeek(file, 0, SEEK_FROM_END);
    dtaSeek(file, 0, SEEK_FROM_START);
    bool read = size >= 0 && size <= MAX_FILE_SIZE;
    if (read) {
        content.resize(static_cast<size_t>(size));
        read = size == 0 || dtaRead(file, &content[0], size) == size;
    }
    dtaClose(file);
    if (!read)
        content.clear();
    return read;
}

toml_file::S_Value Read(const char *name, CheckFunction check, std::vector<std::string> &problems)
{
    toml_file::S_Value table;
    AddLayer(BuiltIn(name), std::string("the built-in ") + name + ".toml", check, table, problems);
    if (!HD2_COMPAT_112) {
        const std::string path = std::string(FOLDER) + "\\" + name + ".toml";
        std::string text;
        if (ReadGameFile(path, text))
            AddLayer(text, path, check, table, problems);
    }
    return table;
}

void Report(const std::vector<std::string> &found)
{
    // (Each once: the materials are read again for every mission.)
    static std::vector<std::string> said;
    std::vector<std::string> problems;
    for (const std::string &problem : found) {
        if (std::find(said.begin(), said.end(), problem) == said.end()) {
            said.push_back(problem);
            problems.push_back(problem);
        }
    }
    static bool started = false;
    if (problems.empty()) {
        if (!started && FileExists(ERRORS_LOG))
            DeleteFileAt(ERRORS_LOG);                   // (of an earlier start)
        return;
    }
    MakeDirectory("Tables");                            // (not there when all is in archives)
    MakeDirectory(FOLDER);
    FILE *file = std::fopen(ci_path::Resolve(ERRORS_LOG).c_str(), started ? "a" : "w");
    started = true;
    for (const std::string &problem : problems) {
        dbgPrintf("Tables: %s", problem.c_str());
        if (file)
            std::fprintf(file, "%s\n", problem.c_str());
    }
    if (file)
        std::fclose(file);
}

}  // namespace data_tables
