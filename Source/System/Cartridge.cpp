#include "pch.h"
#include "System/Cartridge.h"
#include "Enums/MirrorMode.h"
#include "Logging/Log.h"

Cartridge::Cartridge()
{

}

Cartridge::~Cartridge()
{

}

std::unique_ptr<Cartridge> Cartridge::LoadFromFile(const std::string& InFileName, std::string& OutError)
{
    std::ifstream romFile(InFileName, std::ios::binary);

    if (!romFile)
    {
        OutError = "The file could not be opened.";
        return nullptr;
    }

    // Read 'NES' magic header to ensure it's correct
    uint8_t header[16] = {};
    romFile.read(reinterpret_cast<char*>(header), 16);

    if (!romFile || header[0] != 'N' || header[1] != 'E' || header[2] != 'S' || header[3] != 0x1A)
    {
        OutError = "It does not appear to be a valid NES ROM (missing magic header).";
        return nullptr;
    }

    // PRG and CHR sizes
    int programROMSize = header[4] * 16 * 1024; // PRG-ROM in 16KB units
    int charROMSize = header[5] * 8 * 1024;     // CHR-ROM in 8KB units

    // Mapper and mirroring
    const bool bIsVerticalMirroring = (header[6] & 0x01) != 0;
    const bool bHasTrainer = (header[6] & 0x04) != 0;
    const bool bIsFourScreen = (header[6] & 0x08) != 0;
    
    // Some NES ROMs have junk text (e.g. "DiskDude!" in their header), which needs to be skipped so it doesn't mess up parsing.
    const bool bIsNES2Header = (header[7] & 0x0C) == 0x08;
    const bool bHasJunkInHeader = !bIsNES2Header && (header[12] | header[13] | header[14] | header[15]) != 0;

    const uint8_t mapperLow = header[6] >> 4;
    const uint8_t mapperHigh = bHasJunkInHeader ? 0 : (header[7] & 0xF0);
    const uint8_t mapperId = mapperHigh | mapperLow;

    // TODO: Add NES 2.0 support
    if (bIsNES2Header && ((header[8] & 0x0F) != 0 || header[9] != 0))
    {
        OutError = "It contains NES 2.0 features which are not supported.";
        return nullptr;
    }

    if (programROMSize == 0)
    {
        OutError = "It does not contain any program ROM data";
        return nullptr;
    }

    // TODO: Add support for mappers
    if (mapperId != 0)
    {
        OutError = std::format("It uses mapper {} which is not supported.", mapperId);
        return nullptr;
    }

    // Trainer has 512 bytes of extra code between the header and PRG-ROM which we should skip
    if (bHasTrainer)
    {
        romFile.seekg(512, std::ios::cur);
    }

    std::unique_ptr<Cartridge> cartridge = std::make_unique<Cartridge>();

    cartridge->m_MapperID = mapperId;

    if (bIsFourScreen)
    {
        cartridge->m_MirrorMode = EMirrorMode::FourScreen;
    }
    else
    {
        cartridge->m_MirrorMode = bIsVerticalMirroring ? EMirrorMode::Vertical : EMirrorMode::Horizontal;
    }

    // Load PRG-ROM
    cartridge->m_ProgramROM.resize(programROMSize);
    romFile.read(reinterpret_cast<char*>(cartridge->m_ProgramROM.data()), programROMSize);

    // Load CHR-ROM (optional)
    if (charROMSize == 0)
    {
        cartridge->m_bHasCharacterRAM = true;
        cartridge->m_CharacterROM.resize(8 * 1024);
    }
    else
    {
        cartridge->m_CharacterROM.resize(charROMSize);
        romFile.read(reinterpret_cast<char*>(cartridge->m_CharacterROM.data()), charROMSize);
    }

    if (!romFile)
    {
        OutError = "It's size does not match the stated size in the header";
        return nullptr;
    }

    return cartridge;
}

uint8_t Cartridge::ReadProgramData(const uint16_t InAddress) const
{
    if (InAddress < 0x8000)
    {
        return m_ProgramRAM[InAddress & 0x1FFF];
    }
    
    return m_ProgramROM[(InAddress - 0x8000) % m_ProgramROM.size()];
}

uint8_t Cartridge::ReadCharacterData(const uint16_t InAddress) const
{
    return m_CharacterROM[InAddress];
}

void Cartridge::WriteProgramData(const uint8_t InData, const uint16_t InAddress)
{
    if (InAddress < 0x8000)
    {
        m_ProgramRAM[InAddress & 0x1FFF] = InData;
    }
}

void Cartridge::WriteCharacterData(const uint8_t InData, const uint16_t InAddress)
{
    if (m_bHasCharacterRAM)
    {
        m_CharacterROM[InAddress] = InData;
    }
}

EMirrorMode Cartridge::GetMirrorMode() const
{
    return m_MirrorMode;
}

std::span<const uint8_t> Cartridge::GetProgramROM() const
{
    return m_ProgramROM;
}

std::span<const uint8_t> Cartridge::GetProgramRAM() const
{
    return m_ProgramRAM;
}

std::span<const uint8_t> Cartridge::GetCharacterMemory() const
{
    return m_CharacterROM;
}
