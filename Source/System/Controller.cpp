#include "pch.h"
#include "System/Controller.h"

void Controller::SetButtonState(const EControllerButton InButton, const bool bInIsPressed)
{
    m_ButtonStates.set(std::size_t(InButton), bInIsPressed);
}

void Controller::WriteStrobe(const uint8_t InData)
{
    const bool bWasStrobeActive = m_bIsStrobeActive;

    m_bIsStrobeActive = (InData & 0x01) != 0;

    if (m_bIsStrobeActive || bWasStrobeActive)
    {
        m_ShiftRegister = static_cast<uint8_t>(m_ButtonStates.to_ulong());
    }
}

uint8_t Controller::ReadState()
{
    const uint8_t state = PeekState();

    if (!m_bIsStrobeActive)
    {
        m_ShiftRegister = (m_ShiftRegister >> 1) | 0x80;
    }

    return state;
}

uint8_t Controller::PeekState() const
{
    // Button states are copied 1 bytes at a time, if the shift register is active then we're still copying them.
    // In which case just return the state of the first button
    if (m_bIsStrobeActive)
    {
        return m_ButtonStates.test(std::size_t(EControllerButton::A)) ? 1 : 0;
    }

    return m_ShiftRegister & 0x01;
}
