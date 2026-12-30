// One original file in memory, in the place of rw_data's reading, for the tests of the tables that a C_chunk reads. For one
// source file of a program.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <string>

#include "ls3d/rw_data.h"

namespace {

std::string g_original;                                 // empty: there is none
std::map<std::string, std::string> g_originals;         // or by their names, when there are several
size_t g_originalAt;

// A chunk (common/chunk.h) with this in it, and the bytes of a number.
inline std::string Chunk(uint16_t id, const std::string &content)
{
    const uint32_t size = static_cast<uint32_t>(content.size() + 6);
    std::string chunk(6, '\0');
    std::memcpy(&chunk[0], &id, sizeof id);
    std::memcpy(&chunk[2], &size, sizeof size);
    return chunk + content;
}
template <class T> std::string Bytes(T value)
{
    std::string bytes(sizeof value, '\0');
    std::memcpy(&bytes[0], &value, sizeof value);
    return bytes;
}

inline std::string WholeFile(const char *name)
{
    std::ifstream file(name, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

}  // namespace

int RW_DATA_CALL dtaOpen(const char *name, bool)
{
    g_originalAt = 0;
    if (!g_originals.empty())
        g_original = g_originals.count(name) ? g_originals[name] : "";
    return g_original.empty() ? DTA_INVALID_HANDLE : 1;
}
int RW_DATA_CALL dtaOpenWrite(const char *, int) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaSeek(int, int offset, int from)
{
    const size_t start = from == 0 ? 0 : from == 1 ? g_originalAt : g_original.size();
    g_originalAt = start + static_cast<size_t>(static_cast<ptrdiff_t>(offset));
    return static_cast<int>(g_originalAt);
}
int RW_DATA_CALL dtaRead(int, void *buffer, int size)
{
    const size_t left = g_original.size() - std::min(g_originalAt, g_original.size());
    const size_t count = std::min(static_cast<size_t>(std::max(size, 0)), left);
    if (count)
        std::memcpy(buffer, &g_original[g_originalAt], count);
    g_originalAt += count;
    return static_cast<int>(count);
}
int RW_DATA_CALL dtaWrite(int, const void *, int) { return 0; }
bool RW_DATA_CALL dtaClose(int) { return true; }
