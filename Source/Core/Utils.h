#pragma once

#include <cstdint>
#include <string>

enum class ECpuFlag : uint8_t;

/**
 * Common utility functions that don't belong to a single component or class.
 */
namespace Utils
{
    /**
     * Tests if a specific bit is set in the provided value. Returns true if the bit is set, false otherwise.
     * For example: If the value 0b00000100 is provided and the position is 2 then this will return true.
     */
    template<typename T>
    bool IsBitSet(const T InValue, const int InPosition)
    {
        return (InValue & (1 << InPosition)) != 0;
    }

    /**
     * Returns the high byte of a 16-bit value.
     * For example: if 0xAAFF is provided this will return 0xAA
     */
    uint8_t GetHighByte(const uint16_t InValue);

    /**
     * Returns the lowbyte of a 16-bit value.
     * For example: if 0xAAFF is provided this will return 0xFF
     */
    uint8_t GetLowByte(const uint16_t InValue);

    /**
     * Combines the provided low and high bytes into a single 16-bit value (aka 'Word' size).
     * For example: If low = 0xFF and high = 0xAA then this will return 0xAAFF
     */
    uint16_t MakeWord(const uint8_t InLowByte, const uint8_t InHighByte);

    /**
     * Checks if a memory operation crossed a page boundry.
     * The 6502 CPU groups memory into 256 byte "pages". If an operation crosses the boundry between one page and another it can incur a performance penalty.
     */
    bool DidCrossPageBoundry(const uint16_t InStartAddress, const uint16_t InEndAddress);

    /**
     * Converts the specified flag name into its short-hand string representation.
     * For example: The 'Overflow' flag is returned as the string "V" (similar to how it would be shown in 6502 manuals/debuggers etc).
     */
    std::string ConvertFlagToString(const ECpuFlag InFlag);

    /**
     * Returns true if we should log every instructions execution or not.
     */
    bool IsInstructionLoggingEnabled();
}