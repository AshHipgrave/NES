#include "pch.h"
#include "System/PPU.h"
#include "Core/Core.h"
#include "System/Bus.h"
#include "Logging/Log.h"
#include "Enums/PPUFlags.h"
#include "Enums/MirrorMode.h"
#include "System/Cartridge.h"

constexpr uint8_t k_SpriteZero = 0x40;
constexpr uint8_t k_SpriteBehindBackground = 0x20;

PPU::PPU(Bus& InDataBus)
    : m_DataBus(InDataBus)
{
    m_OpenBus = 0;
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

    m_Registers.SetFlag(EPPUStatusFlag::VBlank, true);
    m_Registers.SetFlag(EPPUStatusFlag::SpriteOverflow, true);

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

    m_Registers.Control = 0;
    m_Registers.FineXScroll = 0;
    m_Registers.TempVRAMAddress = 0;

    SetMask(0);

    m_bEvenOddFlag = false;
    m_bWriteLatchStatus = false;
}

void PPU::Tick()
{
    if (IsFetchingScanline())
    {
        DrawBackground();
        DrawSprites();
    }

    if (m_ScanLine < k_ScreenHeight && m_CurrentCycle >= 1 && m_CurrentCycle <= k_ScreenWidth)
    {
        DrawPixel();
    }

    if (m_ScanLine == 241 && m_CurrentCycle == 1)
    {
        m_Registers.SetFlag(EPPUStatusFlag::VBlank, true);

        if (m_Registers.IsFlagSet(EPPUControlFlags::VBlankNMIEnable))
        {
            m_DataBus.NotifyVBlank();
        }
    }
    else if (m_ScanLine == 261 && m_CurrentCycle == 1)
    {
        m_Registers.Status = 0;
    }

    m_CurrentCycle++;

    if (m_CurrentCycle == 340 && m_bEvenOddFlag && IsPreRenderLine() && IsRenderingEnabled())
    {
        m_CurrentCycle++;
    }
    
    if (m_CurrentCycle == 341)
    {
        m_CurrentCycle = 0;
        m_ScanLine++;

        if (m_ScanLine == 262)
        {
            m_ScanLine = 0;
            m_bEvenOddFlag = !m_bEvenOddFlag;

            m_DataBus.NotifyFrameComplete();
        }
    }
}

void PPU::LoadCartridge(Cartridge* InCartridge)
{
    Reset();

    m_pCartridge = InCartridge;

    ConfigureMirroring(InCartridge->GetMirrorMode());
}

void PPU::WriteData(const uint8_t InData, const uint16_t InAddress)
{
    m_OpenBus = InData;

    switch (InAddress)
    {
        case 0x0000:
        {
            const bool bWasNMIEnabledBefore = m_Registers.IsFlagSet(EPPUControlFlags::VBlankNMIEnable);

            m_Registers.Control = InData;

            // The 2 low bits select the nametable, which is stored in bits 10 and 11 of the T register
            m_Registers.TempVRAMAddress = (m_Registers.TempVRAMAddress & 0x73FF) | ((InData & 0x03) << 10);

            const bool bIsNMIEnabledAfter = m_Registers.IsFlagSet(EPPUControlFlags::VBlankNMIEnable);
            const bool bIsInVBlank = m_Registers.IsFlagSet(EPPUStatusFlag::VBlank);

            // NMIEnable was changed from disabled to enabled during VBlank. Doing so should trigger an NMI after the next instruction
            if (bWasNMIEnabledBefore == false && bIsNMIEnabledAfter == true && bIsInVBlank == true)
            {
                m_DataBus.NotifyVBlank(true);
            }
            break;
        }
        case 0x0001:
        {
            SetMask(InData);
            break;
        }
        case 0x0003:
        {
            m_Registers.OAMAddress = InData;
            break;
        }
        case 0x0004:
        {
            const bool bIsAttributeByte = (m_Registers.OAMAddress & 0x03) == 2;

            m_OAMData[m_Registers.OAMAddress++] = bIsAttributeByte ? (InData & 0xE3) : InData;

            break;
        }
        case 0x0005:
        {
            if (!m_bWriteLatchStatus)
            {
                // First write is for the X: Low 3 bits are the pixel within the tile and the high 5 bits are the tile column
                m_Registers.FineXScroll = InData & 0x07;
                m_Registers.TempVRAMAddress = (m_Registers.TempVRAMAddress & 0x7FE0) | (InData >> 3);
            }
            else
            {
                // Second write is for the Y: Low 3 bits go into bits 12 - 14 and the high 5 bits go into bits 5 - 9
                m_Registers.TempVRAMAddress = (m_Registers.TempVRAMAddress & 0x0C1F) | ((InData & 0x07) << 12) | ((InData & 0xF8) << 2);
            }

            m_bWriteLatchStatus = !m_bWriteLatchStatus;

            break;
        }
        case 0x0006:
        {
            if (!m_bWriteLatchStatus)
            {
                m_Registers.TempVRAMAddress = (m_Registers.TempVRAMAddress & 0x00FF) | ((InData & 0x3F) << 8);
            }
            else
            {
                m_Registers.TempVRAMAddress = (m_Registers.TempVRAMAddress & 0x7F00) | InData;

                // Write is done now, so we promote it to the live address
                m_Registers.VRAMAddress = m_Registers.TempVRAMAddress;
            }
            m_bWriteLatchStatus = !m_bWriteLatchStatus;
            break;
        }
        case 0x0007:
        {
            InternalWriteData(InData, m_Registers.VRAMAddress);
            IncrementVRAMAddress();
            
            break;
        }
        default:
        {
            EMULATOR_LOG_WARN_ONCE(InAddress, "Ignored write to invalid PPU register address {:04X}", InAddress);
        }
    }
}

uint8_t PPU::ReadData(const uint16_t InAddress)
{
    switch (InAddress)
    {
        case 0x0002:
        {
            m_OpenBus = (m_Registers.GetStatusFlags() & 0xE0) | (m_OpenBus & 0x1F);

            m_Registers.SetFlag(EPPUStatusFlag::VBlank, false);
            m_bWriteLatchStatus = false;

            return m_OpenBus;
        }
        case 0x0004:
        {
            m_OpenBus = m_OAMData[m_Registers.OAMAddress];

            return m_OpenBus;
        }
        case 0x0007:
        {
            m_OpenBus = InternalReadData(m_Registers.VRAMAddress);

            IncrementVRAMAddress();

            return m_OpenBus;
        }
    }

    EMULATOR_LOG_WARN_ONCE(InAddress, "Ignored read from invalid PPU register address {:04X}", InAddress);

    return m_OpenBus;
}

uint8_t PPU::PeekData(const uint16_t InAddress) const
{
    switch (InAddress)
    {
        case 0x0002:
        {
            return (m_Registers.GetStatusFlags() & 0xE0) | (m_OpenBus & 0x1F);
        }
        case 0x0004:
        {
            return m_OAMData[m_Registers.OAMAddress];
        }
        case 0x0007:
        {
            const uint16_t address = m_Registers.VRAMAddress & 0x3FFF;

            if (address >= 0x3F00)
            {
                return (m_OpenBus & 0xC0) | (m_PaletteTable[GetPaletteIndex(address)] & m_ColourMask);
            }

            return m_LastReadBuffer;
        }
    }

    return m_OpenBus;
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

uint8_t PPU::PeekPalette(const uint8_t InIndex) const
{
    return m_PaletteTable[GetPaletteIndex(InIndex)];
}

uint8_t PPU::PeekPatternTable(const uint16_t InAddress) const
{
    return m_pCartridge->ReadCharacterData(InAddress & 0x1FFF);
}

std::span<const uint8_t> PPU::GetOAMData() const
{
    return m_OAMData;
}

std::span<const uint8_t> PPU::GetNametablesVRAM() const
{
    return m_NametableVRAM;
}

std::span<const uint16_t> PPU::GetFrameBuffer() const
{
    return m_FrameBuffer;
}

uint8_t PPU::InternalReadData(const uint16_t InAddress)
{
    const uint16_t address = InAddress & 0x3FFF;
    const uint8_t bufferedData = m_LastReadBuffer;

    m_LastReadBuffer = FetchMemory(address);

    if (address >= 0x3F00)
    {
        return (m_OpenBus & 0xC0) | m_PaletteTable[GetPaletteIndex(address)];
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

uint8_t PPU::FetchMemory(const uint16_t InAddress)
{
    const uint16_t address = InAddress & 0x3FFF;

    if (address <= 0x1FFF)
    {
        return m_pCartridge->ReadCharacterData(address);
    }

    return m_pNametablePointers[(address >> 10) & 0x03][address & 0x03FF];
}

bool PPU::IsRenderingEnabled() const
{
    return m_Registers.IsFlagSet(EPPUMaskFlags::EnableBackgroundRendering) || 
           m_Registers.IsFlagSet(EPPUMaskFlags::EnableSpriteRendering);
}

bool PPU::IsPreRenderLine() const
{
    return m_ScanLine == 261;
}

bool PPU::IsFetchingScanline() const
{
    return (m_ScanLine < k_ScreenHeight || IsPreRenderLine()) && IsRenderingEnabled();
}

void PPU::IncrementVRAMAddress()
{
    if (IsFetchingScanline())
    {
        IncrementCoarseX();
        IncrementY();

        return;
    }

    const bool bIsInVerticalIncrementMode = m_Registers.IsFlagSet(EPPUControlFlags::VRAMIncrement);

    const uint8_t incrementAmount = bIsInVerticalIncrementMode ? 32 : 1;

    m_Registers.VRAMAddress = (m_Registers.VRAMAddress + incrementAmount) & 0x7FFF;
}

void PPU::IncrementCoarseX()
{
    if ((m_Registers.VRAMAddress & 0x001F) == 31)
    {
        // Wrap to the first tile of next nametable
        m_Registers.VRAMAddress &= ~0x001F;
        m_Registers.VRAMAddress ^=  0x0400;
    }
    else
    {
        m_Registers.VRAMAddress++;
    }
}

void PPU::IncrementY()
{
    if ((m_Registers.VRAMAddress & 0x7000) != 0x7000)
    {
        m_Registers.VRAMAddress += 0x1000;
        return;
    }

    m_Registers.VRAMAddress &= ~0x7000;

    uint16_t tileRow = (m_Registers.VRAMAddress >> 5) & 0x001F;

    if (tileRow == 29)
    {
        tileRow = 0;
        m_Registers.VRAMAddress ^= 0x0800;
    }
    else
    {
        tileRow = (tileRow + 1) & 0x001F;
    }

    m_Registers.VRAMAddress = (m_Registers.VRAMAddress & ~0x03E0) | (tileRow << 5);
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

void PPU::SetMask(const uint8_t InData)
{
    m_Registers.Mask = InData;

    m_ColourMask = m_Registers.IsFlagSet(EPPUMaskFlags::RenderGreyscale) ? 0x30 : 0x3F;
    m_EmphasisBits = (InData & 0xE0) << 1;
}

void PPU::DrawPixel()
{
    const int x = m_CurrentCycle - 1;

    uint8_t backgroundPixel = 0;
    uint8_t spritePixel = 0;

    if (m_Registers.IsFlagSet(EPPUMaskFlags::EnableBackgroundRendering) && (x >= 8 || m_Registers.IsFlagSet(EPPUMaskFlags::ShowBackgroundLeftMost)))
    {
        const int bit = 15 - m_Registers.FineXScroll;
        const uint8_t pixel = static_cast<uint8_t>((((m_PatternShifterHigh >> bit) & 0x01) << 1) |
                                                    ((m_PatternShifterLow  >> bit) & 0x01));

        if (pixel != 0)
        {
            backgroundPixel = static_cast<uint8_t>((((m_PaletteShifterHigh >> bit) & 0x01) << 3) |
                (((m_PaletteShifterLow >> bit) & 0x01) << 2) | pixel);
        }
    }

    if (m_Registers.IsFlagSet(EPPUMaskFlags::EnableSpriteRendering) && (x >= 8 || m_Registers.IsFlagSet(EPPUMaskFlags::ShowSpritesLeftMode)))
    {
        spritePixel = m_SpriteLine[x];
    }

    if ((spritePixel & k_SpriteZero) != 0 && backgroundPixel != 0 && x != 255)
    {
        m_Registers.SetFlag(EPPUStatusFlag::SpriteZeroHit, true);
    }

    uint16_t paletteIndex = backgroundPixel;

    if (spritePixel != 0 && (backgroundPixel == 0 || (spritePixel & k_SpriteBehindBackground) == 0))
    {
        paletteIndex = spritePixel & 0x1F;
    }
    else if (IsRenderingEnabled() == false && (m_Registers.VRAMAddress & 0x3F00) == 0x3F00)
    {
        paletteIndex = m_Registers.VRAMAddress & 0x1F;
    }

    m_FrameBuffer[m_ScanLine * k_ScreenWidth + x] = m_EmphasisBits | (m_PaletteTable[GetPaletteIndex(paletteIndex)] & m_ColourMask);
}

void PPU::DrawBackground()
{
    const uint16_t dot = m_CurrentCycle;

    if ((dot >= 2 && dot <= 257) || (dot >= 322 && dot <= 337))
    {
        m_PaletteShifterLow  <<= 1;
        m_PaletteShifterHigh <<= 1;

        m_PatternShifterLow  <<= 1;
        m_PatternShifterHigh <<= 1;
    }

    if ((dot >= 1 && dot <= 256) || (dot >= 321 && dot <= 336))
    {
        const uint16_t vRegister = m_Registers.VRAMAddress;

        switch (dot & 0x07)
        {
            case 0:
            {
                IncrementCoarseX();
                break;
            }
            case 1:
            {
                LoadBackgroundShifters();

                m_NextTileIndex = FetchMemory(0x2000 | (vRegister & 0x0FFF));

                break;
            }
            case 3:
            {
                const uint8_t attributes = FetchMemory(0x23C0 | (vRegister & 0x0C00) | ((vRegister >> 4) & 0x38) | ((vRegister >> 2) & 0x07));
                const uint8_t shift = ((vRegister >> 4) & 0x04) | (vRegister & 0x02);

                m_NextTilePalette = (attributes >> shift) & 0x03;

                break;
            }
            case 5:
            case 7:
            {
                const uint16_t table = m_Registers.IsFlagSet(EPPUControlFlags::BackgroundPatternTableAddress) ? 0x1000 : 0x0000;
                const uint16_t address = table | (m_NextTileIndex << 4) | (vRegister >> 12);

                if ((dot & 0x07) == 5)
                {
                    m_NextTileLow = FetchMemory(address);
                }
                else
                {
                    m_NextTileHigh = FetchMemory(address | 0x08);
                }
                break;
            }
        }
    }

    if (dot == 256)
    {
        IncrementY();
    }
    else if (dot == 257)
    {
        LoadBackgroundShifters();

        m_Registers.VRAMAddress = (m_Registers.VRAMAddress & ~0x041F) | (m_Registers.TempVRAMAddress & 0x041F);
    }
    else if (dot == 337)
    {
        LoadBackgroundShifters();
    }
    else if (IsPreRenderLine() && dot >= 280 && dot <= 304)
    {
        m_Registers.VRAMAddress = (m_Registers.VRAMAddress & ~0x7BE0) | (m_Registers.TempVRAMAddress & 0x7BE0);
    }
}

void PPU::DrawSprites()
{
    if (m_CurrentCycle < 257 || m_CurrentCycle > 320)
    {
        return;
    }

    m_Registers.OAMAddress = 0;

    if (m_CurrentCycle == 257)
    {
        EvaluateSprites();
    }

    if ((m_CurrentCycle & 0x07) == 0)
    {
        FetchSprite((m_CurrentCycle - 257) / 8);
    }
}

void PPU::LoadBackgroundShifters()
{
    m_PatternShifterLow  = (m_PatternShifterLow  & 0xFF00) | m_NextTileLow;
    m_PatternShifterHigh = (m_PatternShifterHigh & 0xFF00) | m_NextTileHigh;

    m_PaletteShifterLow  = (m_PaletteShifterLow & 0xFF00)  | ((m_NextTilePalette & 0x01) ? 0xFF : 0x00);
    m_PaletteShifterHigh = (m_PaletteShifterHigh & 0xFF00) | ((m_NextTilePalette & 0x02) ? 0xFF : 0x00);
}

void PPU::EvaluateSprites()
{
    m_SpriteCount = 0;
    m_SpriteLine.fill(0);

    if (IsPreRenderLine())
    {
        return;
    }

    const int spriteHeight = m_Registers.IsFlagSet(EPPUControlFlags::SpriteSize) ? 16 : 8;

    for (int i = 0; i < 64; i++)
    {
        const uint8_t* sprite = &m_OAMData[i * 4];

        const int row = m_ScanLine - sprite[0];

        if (row < 0 || row >= spriteHeight)
        {
            continue;
        }

        if (m_SpriteCount == 8)
        {
            m_Registers.SetFlag(EPPUStatusFlag::SpriteOverflow, true);
            break;
        }

        SpriteSlot& slot = m_SpriteSlots[m_SpriteCount++];
        slot.Row = static_cast<uint8_t>(row);
        slot.Tile = sprite[1];
        slot.Attributes = sprite[2];
        slot.X = sprite[3];
        slot.bIsZeroSprite = i == 0;
    }
}

void PPU::FetchSprite(const int InSlot)
{
    const bool bIsTallSprite = m_Registers.IsFlagSet(EPPUControlFlags::SpriteSize);

    const SpriteSlot slot = InSlot < m_SpriteCount ? m_SpriteSlots[InSlot] : SpriteSlot{ 0, 0xFF, 0, 0xFF, false };

    const bool bIsFlippedX = (slot.Attributes & 0x40) != 0;
    const bool bIsFlippedY = (slot.Attributes & 0x80) != 0;

    uint16_t row = slot.Row;
    uint16_t address = 0;

    if (bIsTallSprite)
    {
        row = bIsFlippedY ? 15 - row : row;

        address = ((slot.Tile & 0x01) << 12) | ((slot.Tile & 0xFE) << 4) | ((row & 0x08) << 1) | (row & 0x07);
    }
    else
    {
        row = bIsFlippedY ? 7 - row : row;

        address = (m_Registers.IsFlagSet(EPPUControlFlags::SpritePatternTableAddress) ? 0x1000 : 0x0000) | (slot.Tile << 4) | row;
    }

    const uint8_t patternLow  = FetchMemory(address);
    const uint8_t patternHigh = FetchMemory(address | 0x08);

    if (InSlot >= m_SpriteCount)
    {
        return;
    }

    for (int i = 0; i < 8 && slot.X + i < k_ScreenWidth; i++)
    {
        const int bit = bIsFlippedX ? i : 7 - i;

        const uint8_t pixel = static_cast<uint8_t>((((patternHigh >> bit) & 0x01) << 1) | ((patternLow >> bit) & 0x01));

        uint8_t& linePixel = m_SpriteLine[slot.X + i];

        if (pixel == 0 || linePixel != 0)
        {
            continue;
        }

        linePixel = 0x10 | ((slot.Attributes & 0x03) << 2) | pixel;

        if (slot.Attributes & 0x20)
        {
            linePixel |= k_SpriteBehindBackground;
        }

        if (slot.bIsZeroSprite)
        {
            linePixel |= k_SpriteZero;
        }
    }
}
