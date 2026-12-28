#pragma once

#include <vector>
#include <string>

#include "Core/Core.h"
#include "Types/TraceRecord.h"

struct OpCode;
struct CpuRegisters;

class TraceLine;

class TraceBuffer
{
public:
    TraceBuffer(TraceBuffer const&) = delete;
    void operator=(TraceBuffer const&) = delete;

    static TraceBuffer& GetInstance()
    {
        static TraceBuffer instance;

        return instance;
    }

    void Add(const uint8_t InFetchedOpCode, const OpCode& InOpCode, const CpuRegisters& InRegisterState, const uint64_t InTotalCycles);

    void WriteLatest();
    void WriteToFile(const std::string& InFileName);

    void Clear();

private:
    TraceBuffer();

    void AppendOperand(TraceLine& OutLine, const OpCode& InOpCode, const TraceRecord& InRecord) const;
    void AppendRecord(TraceLine& OutLine, const TraceRecord& InRecord);

private:
    size_t m_RecordCount = 0;

    std::vector<TraceRecord> m_Records;

    static constexpr size_t k_BufferCapacity = 1024 * 1024;
};

#define EMULATOR_WRITE_TRACE() TraceBuffer::GetInstance().WriteToFile("Trace.log");