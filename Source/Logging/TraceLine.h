#pragma once

#include <cstdint>
#include <string_view>

class TraceLine
{
public:
    void Text(const std::string_view InText);

    void Hex8(const uint8_t InValue);
    void Hex16(const uint16_t InValue);

    void Decimal(const uint64_t InValue, const size_t InMinWidth = 0);

    void PadTo(const size_t InColumn);

    std::string_view GetText();

private:
    char m_Buffer[128];

    size_t m_Length = 0;
};