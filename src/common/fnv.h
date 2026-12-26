// (Port) FNV-1a, 32 bits: whether two machines have the same data, not a protection against anybody.
#pragma once

#include <cstddef>
#include <cstdint>

class C_Fnv {
public:
    void Add(const void *data, size_t size)
    {
        const auto *bytes = static_cast<const uint8_t *>(data);
        for (size_t i = 0; i < size; ++i)
            m_sum = (m_sum ^ bytes[i]) * 0x01000193u;
    }
    // (The bytes in the same order on every machine.)
    void Add(uint32_t value)
    {
        const uint8_t bytes[4] = {static_cast<uint8_t>(value), static_cast<uint8_t>(value >> 8),
                                  static_cast<uint8_t>(value >> 16), static_cast<uint8_t>(value >> 24)};
        Add(bytes, sizeof bytes);
    }
    uint32_t Get() const { return m_sum; }

private:
    uint32_t m_sum = 0x811C9DC5u;
};
