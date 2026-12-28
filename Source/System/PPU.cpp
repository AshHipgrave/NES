#include "pch.h"
#include "System/PPU.h"
#include "Core/Core.h"
#include "System/Bus.h"
#include "Core/Utils.h"
#include "Logging/Log.h"
#include "Enums/PPUFlags.h"
#include "Enums/MirrorMode.h"
#include "System/Cartridge.h"

PPU::PPU(Bus* InDataBus)
    : m_pDataBus(InDataBus)
{
    m_ScanLine = 0;
    m_CurrentCycle = 0;
    m_LastReadBuffer = 0;

    m_NametableVRAM.fill(0);
    m_OAMData.fill(0);
    m_PaletteTable.fill(0);
    m_pNametablePointers.fill(0);

    for (int i = 0; i < 4; i++)
    {
        m_pNametablePointers[i] = nullptr;
    }

    m_Registers = PPURegisters();

    m_Registers.SetFlag(m_Registers.Status, EPPUStatusFlag::VBlank, true);
    m_Registers.SetFlag(m_Registers.Status, EPPUStatusFlag::SpriteOverflow, true);

    m_bEvenOddFlag = false;
    m_bWriteLatchStatus = false;
}

PPU::~PPU()
{
    m_pCartridge = nullptr;
}

void PPU::Reset()
{
    m_ScanLine = 0;
    m_CurrentCycle = 0;
    m_LastReadBuffer = 0;

    m_Registers.Mask = 0;
    m_Registers.Scroll = 0;
    m_Registers.Control = 0;

    m_bEvenOddFlag = false;
    m_bWriteLatchStatus = false;
}

void PPU::Tick()
{
    // TODO: Fetch the pixel to draw from VRAM.

    if (m_ScanLine == 241 && m_CurrentCycle == 1)
    {
        m_Registers.SetFlag(m_Registers.Status, EPPUStatusFlag::VBlank, true);

        if (m_Registers.IsFlagSet(m_Registers.Control, EPPUControlFlags::VBlankNMIEnable))
        {
            m_pDataBus->NotifyVBlank();
        }
    }
    else if (m_ScanLine == 261 && m_CurrentCycle == 1)
    {
        m_Registers.Status = 0;
    }

    m_CurrentCycle++;

    if (m_CurrentCycle == 341)
    {
        m_CurrentCycle = 0;
        m_ScanLine++;

        if (m_ScanLine == 262)
        {
            m_ScanLine = 0;
            m_bEvenOddFlag = !m_bEvenOddFlag;

            m_pDataBus->NotifyFrameComplete();
        }
    }
}

void PPU::Draw()
{
    // TODO - Convert the NES framebuffer into an SDL_Texture and draw to the screen.
}

void PPU::LoadCartridge(Cartridge* InCartridge)
{
    Reset();

    m_pCartridge = InCartridge;

    ConfigureMirroring(InCartridge->GetMirrorMode());
}

void PPU::WriteData(const uint8_t InData, const uint16_t InAddress)
{
    switch (InAddress)
    {
        case 0x0000:
        {
            const bool bWasNMIEnabledBefore = m_Registers.IsFlagSet(m_Registers.Control, EPPUControlFlags::VBlankNMIEnable);

            m_Registers.Control = InData;

            const bool bIsNMIEnabledAfter = m_Registers.IsFlagSet(m_Registers.Control, EPPUControlFlags::VBlankNMIEnable);
            const bool bIsInVBlank = m_Registers.IsFlagSet(m_Registers.Status, EPPUStatusFlag::VBlank);

            // NMIEnable was changed from disabled to enabled during VBlank. Doing so should trigger an NMI immediately
            if (bWasNMIEnabledBefore == false && bIsNMIEnabledAfter == true && bIsInVBlank == true)
            {
                m_pDataBus->NotifyVBlank(true);
            }
            break;
        }
        case 0x0001:
        {
            m_Registers.Mask = InData;
            break;
        }
        case 0x0003:
        {
            m_Registers.OAMAddress = InData;
            break;
        }
        case 0x0004:
        {
            m_OAMData[m_Registers.OAMAddress++] = InData;
            break;
        }
        case 0x0005:
        {
            m_Registers.Scroll = InData;
            m_bWriteLatchStatus = !m_bWriteLatchStatus;

            break;
        }
        case 0x0006:
        {
            if (m_bWriteLatchStatus == false)
            {
                m_Registers.PPUAddress = (m_Registers.PPUAddress & 0x00FF) | ((InData & 0x3F) << 8);
            }
            else
            {
                m_Registers.PPUAddress = (m_Registers.PPUAddress & 0xFF00) | InData;
            }
            m_bWriteLatchStatus = !m_bWriteLatchStatus;
            break;
        }
        case 0x0007:
        {
            InternalWriteData(InData, m_Registers.PPUAddress);

            const bool bIsInVerticalIncrementMode = m_Registers.IsFlagSet(m_Registers.Control, EPPUControlFlags::VRAMIncrement);
            const uint8_t incrementAmount = bIsInVerticalIncrementMode ? 32 : 1;

            m_Registers.PPUAddress += incrementAmount;

            break;
        }
        default:
        {
            EMULATOR_LOG_DEBUG("Ignored write to invalid PPU register address {}", InAddress);
        }
    }
}

uint8_t PPU::ReadData(const uint16_t InAddress)
{
    switch (InAddress)
    {
        case 0x0002:
        {
            const uint8_t result = (m_Registers.GetStatusFlags() & 0xE0) | (m_LastReadBuffer & 0x1F);

            m_Registers.SetFlag(m_Registers.Status, EPPUStatusFlag::VBlank, false);
            m_bWriteLatchStatus = false;

            return result;
        }
        case 0x0004:
        {
            return m_OAMData[m_Registers.OAMAddress];
        }
        case 0x0007:
        {
            const uint8_t data = InternalReadData(m_Registers.PPUAddress);

            const bool bIsInVerticalIncrementMode = m_Registers.IsFlagSet(m_Registers.Control, EPPUControlFlags::VRAMIncrement);
            const uint8_t incrementAmount = bIsInVerticalIncrementMode ? 32 : 1;

            m_Registers.PPUAddress += incrementAmount;

            return data;
        }
    }

    EMULATOR_LOG_DEBUG("Ignored read from invalid PPU register address {}", InAddress);

    return 0;
}

int16_t PPU::GetCurrentScanLine() const
{
    return m_ScanLine;
}

uint16_t PPU::GetCurrentCycle() const
{
    return m_CurrentCycle;
}

uint16_t PPU::GetPaletteIndex(const uint16_t InAddress) const
{
    const uint16_t index = InAddress & 0x001F;

    return (index & 0x0013) == 0x0010 ? (index & 0x000F) : index;
}

uint8_t PPU::InternalReadData(const uint16_t InAddress)
{
    const uint16_t address = InAddress & 0x3FFF;
    const uint8_t bufferedData = m_LastReadBuffer;

    if (address <= 0x1FFF)
    {
        m_LastReadBuffer = m_pCartridge->ReadCharacterData(address);
        return bufferedData;
    }

    m_LastReadBuffer = m_pNametablePointers[(address >> 10) & 0x03][address & 0x03FF];

    if (address >= 0x3F00)
    {
        return m_PaletteTable[GetPaletteIndex(address)];
    }

    return bufferedData;
}

void PPU::InternalWriteData(const uint8_t InData, const uint16_t InAddress)
{
    const uint16_t address = InAddress & 0x3FFF;

    if (address >= 0x3F00)
    {
        m_PaletteTable[GetPaletteIndex(address)] = InData & 0x3F;
    }
    else if (address >= 0x2000)
    {
        m_pNametablePointers[(address >> 10) & 0x03][address & 0x03FF] = InData;
    }
    else
    {
        m_pCartridge->WriteCharacterData(InData, address);
    }
}

void PPU::ConfigureMirroring(const EMirrorMode InMirroringMode)
{
    switch (InMirroringMode)
    {
        case EMirrorMode::Horizontal:
            m_pNametablePointers[0] = m_NametableVRAM.data();
            m_pNametablePointers[1] = m_NametableVRAM.data();
            m_pNametablePointers[2] = m_NametableVRAM.data() + 0x0400;
            m_pNametablePointers[3] = m_NametableVRAM.data() + 0x0400;
            break;

        case EMirrorMode::Vertical:
            m_pNametablePointers[0] = m_NametableVRAM.data();
            m_pNametablePointers[1] = m_NametableVRAM.data() + 0x0400;
            m_pNametablePointers[2] = m_NametableVRAM.data();
            m_pNametablePointers[3] = m_NametableVRAM.data() + 0x0400;
            break;

        case EMirrorMode::FourScreen:
            m_pNametablePointers[0] = m_NametableVRAM.data();
            m_pNametablePointers[1] = m_NametableVRAM.data() + 0x0400;
            m_pNametablePointers[2] = m_NametableVRAM.data() + 0x0800;
            m_pNametablePointers[3] = m_NametableVRAM.data() + 0x0C00;
            break;
        case EMirrorMode::SingleScreen:
        default:
            // TODO.
            EMULATOR_DEBUG_BREAK();
            break;
    }
}
