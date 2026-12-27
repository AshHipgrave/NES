#pragma once

#include <cstdint>

struct TraceRecord
{
    uint64_t Cycles;

    uint16_t ProgramCounter;
    uint16_t PPUCycle;

    int16_t ScanLine;

    uint16_t Address;
    uint16_t Pointer;

    uint8_t OpData[3];

    uint8_t Accumulator;
    uint8_t X;
    uint8_t Y;

    uint8_t Flags;
    uint8_t StackPointer;
    uint8_t MemoryValue;
};