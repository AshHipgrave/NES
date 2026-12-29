#pragma once

#include <cstdint>
#include <array>
#include <memory>
#include <span>
#include <string>
#include <vector>

enum class EMirrorMode : uint8_t;

class Cartridge
{
public:
    Cartridge();
    ~Cartridge();

    static std::unique_ptr<Cartridge> LoadFromFile(const std::string& InFileName, std::string& OutError);

    uint8_t ReadProgramData(const uint16_t InAddress) const;
    uint8_t ReadCharacterData(const uint16_t InAddress) const;

    void WriteProgramData(const uint8_t InData, const uint16_t InAddress);
    void WriteCharacterData(const uint8_t InData, const uint16_t InAddress);

    EMirrorMode GetMirrorMode() const;

    std::span<const uint8_t> GetProgramROM() const;
    std::span<const uint8_t> GetProgramRAM() const;
    std::span<const uint8_t> GetCharacterMemory() const;

private:
    uint8_t m_MapperID = 0;
    EMirrorMode m_MirrorMode = {};

    bool m_bHasCharacterRAM = false;

    std::vector<uint8_t> m_ProgramROM = {};
    std::vector<uint8_t> m_CharacterROM = {};

    std::array<uint8_t, 8192> m_ProgramRAM = {};
};