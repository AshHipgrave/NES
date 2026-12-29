#pragma once

#include <cstdint>
#include <array>
#include <span>

class Memory
{
public:
    uint8_t ReadByte(const uint16_t InAddress) const;
    void WriteByte(const uint8_t InData, const uint16_t InAddress);

    std::span<const uint8_t> GetData() const;

private:
    static constexpr uint16_t k_MaxMemory = 2048;

    std::array<uint8_t, k_MaxMemory> m_MemoryBuffer = {};
};