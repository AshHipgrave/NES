#include "pch.h"
#include "Logging/TraceLine.h"

#include "Core/Utils.h"

void TraceLine::Text(const std::string_view InText)
{
    assert(m_Length + InText.size() <= sizeof(m_Buffer));

    m_Length += InText.copy(m_Buffer + m_Length, sizeof(m_Buffer) - m_Length);
}

void TraceLine::Hex8(const uint8_t InValue)
{
    static constexpr char k_HexDigits[] = "0123456789ABCDEF";

    const char digits[] = { k_HexDigits[InValue >> 4], k_HexDigits[InValue & 0x0F] };

    Text({ digits, sizeof(digits) });
}

void TraceLine::Hex16(const uint16_t InValue)
{
    Hex8(Utils::GetHighByte(InValue));
    Hex8(Utils::GetLowByte(InValue));
}

void TraceLine::Decimal(const uint64_t InValue, const size_t InMinWidth)
{
    char digits[20];

    const size_t digitCount = std::to_chars(digits, digits + sizeof(digits), InValue).ptr - digits;

    if (digitCount < InMinWidth)
    {
        PadTo(m_Length + InMinWidth - digitCount);
    }

    Text({ digits, digitCount });
}

void TraceLine::PadTo(const size_t InColumn)
{
    assert(InColumn <= sizeof(m_Buffer));

    while (m_Length < InColumn && m_Length < sizeof(m_Buffer))
    {
        m_Buffer[m_Length++] = ' ';
    }
}

std::string_view TraceLine::GetText()
{
    return { m_Buffer, m_Length };
}
