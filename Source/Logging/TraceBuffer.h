#pragma once

#include <vector>
#include <string>

#include "Core/Core.h"
#include "Types/TraceRecord.h"

class Bus;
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

    void Add(const Bus& InDataBus, const uint8_t InFetchedOpCode, const OpCode& InOpCode, const CpuRegisters& InRegisterState, const uint64_t InTotalCycles);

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

#if EMULATOR_DEBUG_BUILD
    #define EMULATOR_WRITE_TRACE()        TraceBuffer::GetInstance().WriteToFile("Trace.log");
    #define EMULATOR_CLEAR_TRACE_BUFFER() TraceBuffer::GetInstance().Clear();
#else
    #define EMULATOR_WRITE_TRACE()        ((void)0)
    #define EMULATOR_CLEAR_TRACE_BUFFER() ((void)0)
#endif