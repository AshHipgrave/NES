#include "pch.h"
#include "Core/Core.h"
#include "System/Bus.h"
#include "System/Cpu.h"
#include "System/PPU.h"
#include "Logging/Log.h"
#include "System/Memory.h"
#include "System/Cartridge.h"

Bus::Bus()
    : m_pPPU(nullptr)
    , m_pCpu(nullptr)
    , m_pMemory(nullptr)
    , m_pCartridge(nullptr)
{
}

Bus::~Bus() = default;

void Bus::InitDevices()
{
    m_pCpu = std::make_unique<Cpu>(*this);
    m_pPPU = std::make_unique<PPU>(*this);

    m_pMemory = std::make_unique<Memory>();
}

bool Bus::LoadCartridge(const std::string& InFileName, std::string& OutError)
{
    std::unique_ptr<Cartridge> cartridge = Cartridge::LoadFromFile(InFileName, OutError);

    if (cartridge == nullptr)
    {
        EMULATOR_LOG_ERROR("Failed to load ROM file '{}': {}", InFileName.c_str(), OutError);
        return false;
    }

    m_bIsFrameComplete = false;

    m_pCartridge = std::move(cartridge);
    InitDevices();

    EMULATOR_CLEAR_TRACE_BUFFER();

    m_pPPU->LoadCartridge(m_pCartridge.get());
    m_pCpu->Reset();

    // PPU advances 3 pixels per cycle during a CPU reset (at 7 cycles that means the PPU needs to advance 7 * 3 steps)
    for (int i = 0; i < 7 * 3; i++)
    {
        m_pPPU->Tick();
    }

    EMULATOR_LOG_INFO("Successfully loaded '{}'", InFileName);

    return true;
}

void Bus::Tick()
{
    if (m_bEnableSingleStepMode == true && m_bCanSingleStep == false)
    {
        return;
    }

    const uint16_t cpuCycles = m_pCpu->Tick();

    for (int i = 0; i < cpuCycles * 3; i++)
    {
        m_pPPU->Tick();
    }

    m_bCanSingleStep = false;
}

bool Bus::HasCartridgeLoaded() const
{
    return m_pCartridge != nullptr;
}

void Bus::NotifyVBlank(const bool bHandleAfterNextInstruction)
{
    m_pCpu->RequestNMI(bHandleAfterNextInstruction);
}

void Bus::NotifyFrameComplete()
{
    m_bIsFrameComplete = true;
}

void Bus::WriteData(const uint8_t InData, const uint16_t InAddress)
{
    m_LastBusData = InData;

    if (InAddress >= 0x0000 && InAddress <= 0x1FFF)
    {
        m_pMemory->WriteByte(InData, (InAddress & 0x07FF));
    }
    else if (InAddress >= 0x2000 && InAddress <= 0x3FFF)
    {
        m_pPPU->WriteData(InData, (InAddress & 0x0007));
    }
    else if ((InAddress >= 0x4000 && InAddress <= 0x4013) || InAddress == 0x4015 || InAddress == 0x4017)
    {
        // TODO: Add APU support
        
        EMULATOR_LOG_WARN_ONCE(InAddress, "Attempting to write to APU register {:04X}. This has not been implemented yet!", InAddress);
    }
    else if (InAddress == 0x4014)
    {
        const uint16_t sourceAddress = static_cast<uint16_t>(InData << 8);

        for (uint16_t i = 0; i < 256; i++)
        {
            m_pPPU->WriteData(ReadData(sourceAddress + i), 0x0004);
        }

        m_pCpu->RequestDMAStall();
    }
    else if (InAddress >= 0x4016)
    {
        m_Controllers[0].WriteStrobe(InData);
        m_Controllers[1].WriteStrobe(InData);
    }
    else if (InAddress >= 0x4018 && InAddress <= 0x401F)
    {
        EMULATOR_LOG_WARN("Attempting to write into CPU Test Mode memory region (4018 - 401F). This is not allowed!");
    }
    else if (InAddress >= 0x6000 && InAddress <= 0xFFFF)
    {
        m_pCartridge->WriteProgramData(InData, InAddress);
    }
    else
    {
        EMULATOR_LOG_WARN_ONCE(InAddress, "Ignored write to invalid memory location {:04X}", InAddress);
    }
}

uint8_t Bus::ReadData(const uint16_t InAddress)
{
    const uint8_t value = ReadDeviceMemory(InAddress);

    // 0x4015 is inside the CPU chip, so reads from this address won't touch the data bus
    if (InAddress != 0x4015)
    {
        m_LastBusData = value;
    }

    return value;
}

uint8_t Bus::ReadDeviceMemory(const uint16_t InAddress)
{
    if (InAddress >= 0x0000 && InAddress <= 0x1FFF)
    {
        return m_pMemory->ReadByte((InAddress & 0x07FF));
    }
    else if (InAddress >= 0x2000 && InAddress <= 0x3FFF)
    {
        return m_pPPU->ReadData((InAddress & 0x0007));
    }
    else if (InAddress >= 0x4000 && InAddress <= 0x4014)
    {
        return m_LastBusData;
    }
    else if (InAddress == 0x4015)
    {
        return 0x00;
    }
    else if (InAddress >= 0x4016 && InAddress <= 0x4017)
    {
        return (m_LastBusData & 0xE0) | m_Controllers[InAddress - 0x4016].ReadState();
    }
    else if (InAddress >= 0x4018 && InAddress <= 0x401F)
    {
        EMULATOR_LOG_WARN("Attempting to read from CPU Test Mode memory region (4018 - 401F). This is not allowed!");

        return m_LastBusData;
    }
    else if (InAddress >= 0x6000 && InAddress <= 0xFFFF)
    {
        return m_pCartridge->ReadProgramData(InAddress);
    }
    else
    {
        EMULATOR_LOG_WARN_ONCE(InAddress, "Ignored read from invalid memory location {:04X}", InAddress);

        return m_LastBusData;
    }
}

uint8_t Bus::PeekData(const uint16_t InAddress) const
{
    if (InAddress <= 0x1FFF)
    {
        return m_pMemory->ReadByte(InAddress & 0x07FF);
    }
    else if (InAddress <= 0x3FFF)
    {
        return m_pPPU->PeekData(InAddress & 0x007);
    }
    else if (InAddress == 0x4016 || InAddress == 0x4017)
    {
        return (m_LastBusData & 0xE0) | m_Controllers[InAddress - 0x4016].PeekState();
    }
    else if (InAddress >= 0x6000)
    {
        return m_pCartridge->ReadProgramData(InAddress);
    }

    EMULATOR_LOG_WARN_ONCE(InAddress, "Attempting to peek address {:04X} which corresponds to an unsupported feature", InAddress);

    // TODO: Read APU, IO, mapper etc addressess when implemented
    return 0xFF;
}

Controller& Bus::GetController(const size_t InPort)
{
    return m_Controllers[InPort];
}

Cpu* Bus::GetCPU() const
{
    return m_pCpu.get();
}

PPU* Bus::GetPPU() const
{
    return m_pPPU.get();
}

Memory* Bus::GetMemory() const
{
    return m_pMemory.get();
}

Cartridge* Bus::GetCartridge() const
{
    return m_pCartridge.get();
}

bool Bus::GetIsSingleStepEnabled() const
{
    return m_bEnableSingleStepMode;
}

void Bus::SetSingleStepModeEnabled(const bool bInIsEnabled)
{
    if (bInIsEnabled == m_bEnableSingleStepMode) return;

    EMULATOR_LOG_INFO("Toggle single-step mode: {}", bInIsEnabled);

    m_bEnableSingleStepMode = bInIsEnabled;
}

void Bus::SetCanPerformSingleStep()
{
    m_bCanSingleStep = true;
}

bool Bus::ConsumeFrameComplete()
{
    const bool bWasFrameComplete = m_bIsFrameComplete;
    m_bIsFrameComplete = false;

    return bWasFrameComplete;
}
