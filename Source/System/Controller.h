#pragma once

#include <bitset>
#include <cstdint>

enum class EControllerButton : uint8_t
{
    A      = 0,
    B      = 1,
    Select = 2,
    Start  = 3,
    Up     = 4,
    Down   = 5,
    Left   = 6,
    Right  = 7
};

/**
 * Represents a standard NES controller
 */
class Controller
{
public:
    void SetButtonState(const EControllerButton InButton, const bool bInIsPressed);

    void WriteStrobe(const uint8_t InData);

    uint8_t ReadState();

    uint8_t PeekState() const;

private:
    std::bitset<8> m_ButtonStates;

    uint8_t m_ShiftRegister = 0;

    bool m_bIsStrobeActive = false;
};