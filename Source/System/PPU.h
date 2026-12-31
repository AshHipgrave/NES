#pragma once

#include <cstdint>
#include <array>
#include <span>

#include "Types/SpriteSlot.h"
#include "Types/PPURegisters.h"

class Bus;
class Cartridge;

enum class EMirrorMode : uint8_t;

class PPU
{
public:
    explicit PPU(Bus& InDataBus);
    ~PPU();

    PPU(PPU&) = delete;
    PPU& operator=(PPU&) = delete;

    void Reset();
    void Tick();

    void LoadCartridge(Cartridge* InCartridge);

    void WriteData(const uint8_t InData, const uint16_t InAddress);

    uint8_t ReadData(const uint16_t InAddress);
    uint8_t PeekData(const uint16_t InAddress) const;

    int16_t GetCurrentScanLine() const;
    uint16_t GetCurrentCycle() const;

    uint16_t GetPaletteIndex(const uint16_t InAddress) const;

    uint8_t PeekPalette(const uint8_t InIndex) const;
    uint8_t PeekPatternTable(const uint16_t InAddress) const;

    std::span<const uint8_t> GetOAMData() const;
    std::span<const uint8_t> GetNametablesVRAM() const;

    std::span<const uint16_t> GetFrameBuffer() const;

private:
    uint8_t InternalReadData(const uint16_t InAddress);
    void InternalWriteData(const uint8_t InData, const uint16_t InAddress);

    uint8_t FetchMemory(const uint16_t InAddress);

    bool IsRenderingEnabled() const;
    bool IsPreRenderLine() const;
    bool IsFetchingScanline() const;

    void IncrementVRAMAddress();
    void IncrementCoarseX();
    void IncrementY();
    
    void ConfigureMirroring(const EMirrorMode InMirroringMode);

    void SetMask(const uint8_t InData);

    void DrawPixel();
    void DrawBackground();
    void DrawSprites();

    void LoadBackgroundShifters();

    void EvaluateSprites();
    void FetchSprite(const int InSlot);

public:
    static constexpr int k_ScreenWidth = 256;
    static constexpr int k_ScreenHeight = 240;

private:
    int m_SpriteCount = 0;

    uint16_t m_ScanLine;
    uint16_t m_CurrentCycle;

    uint8_t m_OpenBus;
    uint8_t m_LastReadBuffer;

    uint8_t m_ColourMask = 0x3F;
    uint16_t m_EmphasisBits = 0;

    PPURegisters m_Registers;

    uint8_t m_NextTileIndex = 0;
    uint8_t m_NextTilePalette = 0;
    uint8_t m_NextTileLow = 0;
    uint8_t m_NextTileHigh = 0;

    uint16_t m_PatternShifterLow = 0;
    uint16_t m_PatternShifterHigh = 0;

    uint16_t m_PaletteShifterLow = 0;
    uint16_t m_PaletteShifterHigh = 0;

    std::array<uint8_t, 256> m_OAMData;
    std::array<uint8_t, 32> m_PaletteTable;

    std::array<uint8_t, 4096> m_NametableVRAM;
    std::array<uint8_t*, 4> m_pNametablePointers;

    std::array<SpriteSlot, 8> m_SpriteSlots = {};
    std::array<uint8_t, k_ScreenWidth> m_SpriteLine = {};

    std::array<uint16_t, k_ScreenWidth* k_ScreenHeight> m_FrameBuffer = {};

    Bus& m_DataBus;
    Cartridge* m_pCartridge = nullptr;

    // On the NES this would be an internal 1-bit 'W Register' which is used to track if the scroll register is writing X-scroll bits or Y-scroll bits.
    // It's also used when writing to PPUADDR to track if we should write to the high bit or low bit. For our purposes we can just use a bool to represent this.
    bool m_bWriteLatchStatus = false;

    bool m_bEvenOddFlag = false;
};