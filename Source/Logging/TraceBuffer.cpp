#include "pch.h"
#include "Core/Utils.h"
#include "System/Bus.h"
#include "System/Cpu.h"
#include "System/PPU.h"
#include "Logging/Log.h"
#include "Types/OpCodes.h"
#include "Logging/TraceLine.h"
#include "Types/CpuRegisters.h"
#include "Logging/TraceBuffer.h"
#include "Enums/AddressingMode.h"

TraceBuffer::TraceBuffer()
    : m_Records(k_BufferCapacity)
{
}

void TraceBuffer::AppendOperand(TraceLine& OutLine, const OpCode& InOpCode, const TraceRecord& InRecord) const
{
    const uint8_t operand = InRecord.OpData[1];
    const uint16_t operandAddress = Utils::MakeWord(InRecord.OpData[1], InRecord.OpData[2]);

    switch (InOpCode.AddressingMode)
    {
        case EAddressingMode::Implied:
        {
            return;
        }
        case EAddressingMode::Accumulator:
        {
            OutLine.Text(" A");
            return;
        }
        case EAddressingMode::Immediate:
        {
            OutLine.Text(" #$");
            OutLine.Hex8(operand);
            return;
        }
        case EAddressingMode::Relative:
        {
            OutLine.Text(" $");
            OutLine.Hex16(InRecord.Address);
            return;
        }
        case EAddressingMode::Indirect:
        {
            OutLine.Text(" ($");
            OutLine.Hex16(operandAddress);
            OutLine.Text(") = ");
            OutLine.Hex16(InRecord.Address);
            return;
        }
        case EAddressingMode::ZeroPage:
        {
            OutLine.Text(" $");
            OutLine.Hex8(operand);
            break;
        }
        case EAddressingMode::ZeroPageX:
        case EAddressingMode::ZeroPageY:
        {
            OutLine.Text(" $");
            OutLine.Hex8(operand);
            OutLine.Text(InOpCode.AddressingMode == EAddressingMode::ZeroPageX ? ",X @ " : ",Y @ ");
            OutLine.Hex8(Utils::GetLowByte(InRecord.Address));
            break;
        }
        case EAddressingMode::IndirectX:
        {
            OutLine.Text(" ($");
            OutLine.Hex8(operand);
            OutLine.Text(",X) @ ");
            OutLine.Hex8(Utils::GetLowByte(InRecord.Pointer));
            OutLine.Text(" = ");
            OutLine.Hex16(InRecord.Address);
            break;
        }
        case EAddressingMode::IndirectY:
        {
            OutLine.Text(" ($");
            OutLine.Hex8(operand);
            OutLine.Text("),Y = ");
            OutLine.Hex16(InRecord.Pointer);
            OutLine.Text(" @ ");
            OutLine.Hex16(InRecord.Address);
            break;
        }
        case EAddressingMode::Absolute:
        {
            OutLine.Text(" $");
            OutLine.Hex16(operandAddress);

            // These instructions don't operate on memory, so no need to print the data contained at the target address
            if (InOpCode.AssemblyCodeString == "JSR" || InOpCode.AssemblyCodeString == "JMP")
            {
                return;
            }
            break;
        }
        case EAddressingMode::AbsoluteX:
        case EAddressingMode::AbsoluteY:
        {
            OutLine.Text(" $");
            OutLine.Hex16(operandAddress);
            OutLine.Text(InOpCode.AddressingMode == EAddressingMode::AbsoluteX ? ",X @ " : ",Y @ ");
            OutLine.Hex16(InRecord.Address);
            break;
        }
    }

    OutLine.Text(" = ");
    OutLine.Hex8(InRecord.MemoryValue);
}

void TraceBuffer::AppendRecord(TraceLine& OutLine, const TraceRecord& InRecord)
{
    constexpr size_t k_AssemblyColumn = 15;
    constexpr size_t k_RegistersColumn = k_AssemblyColumn + 33;

    const OpCode& opcode = Bus::Get()->GetCPU()->GetOpCode(InRecord.OpData[0]);

    OutLine.Hex16(InRecord.ProgramCounter);
    OutLine.Text("  ");
    OutLine.Hex8(InRecord.OpData[0]);

    for (uint8_t i = 1; i < opcode.Size; i++)
    {
        OutLine.Text(" ");
        OutLine.Hex8(InRecord.OpData[i]);
    }

    OutLine.PadTo(k_AssemblyColumn + 4 - opcode.AssemblyCodeString.size());
    OutLine.Text(opcode.AssemblyCodeString);
    AppendOperand(OutLine, opcode, InRecord);

    OutLine.PadTo(k_RegistersColumn);
    OutLine.Text("A:");
    OutLine.Hex8(InRecord.Accumulator);
    OutLine.Text(" X:");
    OutLine.Hex8(InRecord.X);
    OutLine.Text(" Y:");
    OutLine.Hex8(InRecord.Y);
    OutLine.Text(" P:");
    OutLine.Hex8(InRecord.Flags);
    OutLine.Text(" SP:");
    OutLine.Hex8(InRecord.StackPointer);

    OutLine.Text(" PPU:");
    OutLine.Decimal(static_cast<uint64_t>(InRecord.ScanLine), 3);
    OutLine.Text(",");
    OutLine.Decimal(InRecord.PPUCycle, 3);
    OutLine.Text(" CYC:");
    OutLine.Decimal(InRecord.Cycles);
}

void TraceBuffer::Add(const uint8_t InFetchedOpCode, const OpCode& InOpCode, const CpuRegisters& InRegisterState, const uint64_t InTotalCycles)
{
    const Bus* dataBus = Bus::Get();
    const PPU* ppu = dataBus->GetPPU();

    TraceRecord& record = m_Records[m_RecordCount % k_BufferCapacity];
    m_RecordCount++;

    record.Cycles = InTotalCycles;
    record.ProgramCounter = InRegisterState.ProgramCounter;
    record.PPUCycle = ppu->GetCurrentCycle();
    record.ScanLine = ppu->GetCurrentScanLine();
    record.Accumulator = InRegisterState.Accumulator;
    record.X = InRegisterState.X;
    record.Y = InRegisterState.Y;
    record.Flags = InRegisterState.GetFlags();
    record.StackPointer = InRegisterState.StackPointer;

    record.OpData[0] = InFetchedOpCode;

    for (uint8_t i = 1; i < InOpCode.Size; i++)
    {
        record.OpData[i] = dataBus->PeekData(InRegisterState.ProgramCounter + i);
    }

    const uint8_t operand = record.OpData[1];
    const uint16_t operandAddress = Utils::MakeWord(record.OpData[1], record.OpData[2]);

    switch (InOpCode.AddressingMode)
    {
        case EAddressingMode::Implied:
        case EAddressingMode::Accumulator:
        case EAddressingMode::Immediate:
        {
            return;
        }
        case EAddressingMode::Relative:
        {
            record.Address = InRegisterState.ProgramCounter + 2 + static_cast<int8_t>(operand);
            return;
        }
        case EAddressingMode::ZeroPage:
        {
            record.Address = operand;
            break;
        }
        case EAddressingMode::ZeroPageX:
        {
            record.Address = (operand + InRegisterState.X) & 0xFF;
            break;
        }
        case EAddressingMode::ZeroPageY:
        {
            record.Address = (operand + InRegisterState.Y) & 0xFF;
            break;
        }
        case EAddressingMode::IndirectX:
        {
            record.Pointer = (operand + InRegisterState.X) & 0xFF;
            record.Address = Utils::MakeWord(dataBus->PeekData(record.Pointer), dataBus->PeekData((record.Pointer + 1) & 0xFF));
            break;
        }
        case EAddressingMode::IndirectY:
        {
            record.Pointer = Utils::MakeWord(dataBus->PeekData(operand), dataBus->PeekData((operand + 1) & 0xFF));
            record.Address = record.Pointer + InRegisterState.Y;
            break;
        }
        case EAddressingMode::Absolute:
        {
            record.Address = operandAddress;
            break;
        }
        case EAddressingMode::AbsoluteX:
        {
            record.Address = operandAddress + InRegisterState.X;
            break;
        }
        case EAddressingMode::AbsoluteY:
        {
            record.Address = operandAddress + InRegisterState.Y;
            break;
        }
        case EAddressingMode::Indirect:
        {
            // The 6502 doesn't carry into the high byte here, so a pointer at $xxFF wraps to the start of its page
            const uint16_t highByteAddress = (operandAddress & 0xFF) == 0xFF ? (operandAddress & 0xFF00) : (operandAddress + 1);

            record.Address = Utils::MakeWord(dataBus->PeekData(operandAddress), dataBus->PeekData(highByteAddress));
            return;
        }
    }

    record.MemoryValue = dataBus->PeekData(record.Address);
}

void TraceBuffer::WriteLatest()
{
    if (m_RecordCount == 0)
    {
        return;
    }

    TraceLine line;
    AppendRecord(line, m_Records[(m_RecordCount - 1) % k_BufferCapacity]);

    EMULATOR_LOG_TRACE(line.GetText());
}

void TraceBuffer::WriteToFile(const std::string& InFileName)
{
    if (m_RecordCount == 0 || Log::GetInstance().GetLogLevel() == ELogLevel::Trace)
    {
        return;
    }

    std::ofstream file(InFileName);

    if (!file)
    {
        EMULATOR_LOG_ERROR("Failed to write instruction trace. The log file {} could not be created", InFileName);
        return;
    }

    constexpr size_t k_MaxLines = 50000;
    const size_t lineCount = std::min({ m_RecordCount, k_BufferCapacity, k_MaxLines });

    for (size_t i = m_RecordCount - lineCount; i < m_RecordCount; i++)
    {
        TraceLine line;
        AppendRecord(line, m_Records[i % k_BufferCapacity]);
        line.Text("\n");

        file << line.GetText();
    }
}

void TraceBuffer::Clear()
{
    m_RecordCount = 0;
}