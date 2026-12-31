#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <array>

#include "System/Controller.h"

class Cpu;
class PPU;
class Memory;
class Cartridge;

/**
 * Represents the NES data bus.
 * Devices can be attached to the bus and independantly read/write to it
 */
class Bus
{
public:
    Bus();
    ~Bus();

    Cpu* GetCPU() const;
    PPU* GetPPU() const;
    Memory* GetMemory() const;
    Cartridge* GetCartridge() const;

    /**
    * Initialises the devices connected to the bus
    */
    void InitDevices();

    /**
     * Loads the specified ROM file into program memory and begins executing it.
     */
    bool LoadCartridge(const std::string& InFileName, std::string& OutError);

    /**
     * Executes a single CPU instruction and advances the PPU
     */
    void Tick();

    /**
     * Checks if we've loaded a ROM cartridge or not
     */
    bool HasCartridgeLoaded() const;

    /**
     * Called by the PPU to trigger an NMI on the next CPU instruction
     */
    void NotifyVBlank(const bool bHandleAfterNextInstruction = false);

    /**
     * Called by the PPU when it completes rendering a full frame
     */
    void NotifyFrameComplete();

    /**
     * Writes the specified data to the address on the bus.
     * Different devices can be mapped to different addressess so the bus will determine which device receives this value.
     */
    void WriteData(const uint8_t InData, const uint16_t InAddress);

    /**
     * Reads the data stored at the specified address from the bus.
     * Different devices can be mapped to different addressess so the bus will determine which device we read this value from.
     * 
     *  Note: Reading PPU addressess will modify machine state.
     */
    uint8_t ReadData(const uint16_t InAddress);

    /**
     * Reads the data stored at the specified address from the bus without modifying machine state.
     */
    uint8_t PeekData(const uint16_t InAddress) const;

    /**
     * Returns the controller attached to the specified port (either 0 or 1)
     */
    Controller& GetController(const size_t InPort);

    /**
    * [Debug] Returns true if the emulator is in single-step mode (only executes 1 opcode before waiting for the F5 key to be pressed).
    * Designed to allow for debugging the execution of a single instruction to confirm it's executed and set the emulator state as expected.
    */
    bool GetIsSingleStepEnabled() const;

    /**
     * [Debug] Enables (or disables) single-step mode. When enabled the emulator will not execute any instructions until prompted via the F5 key.
     * Once prompted it will only execute a single instruction before pausing and waiting for the next prompt. When disabled the emulator will run normally.
     */
    void SetSingleStepModeEnabled(const bool bInIsEnabled);

    /**
     * [Debug] Tells the emualtor it is allowed to execute a single instruction (i.e. the user has pressed F5 to perform a single-step).
     * The flag is reset after the step has been performed to re-enter the waiting state.
     */
    void SetCanPerformSingleStep();

    /**
     * Checks if the NES has completed a single frame or not
     */
    bool ConsumeFrameComplete();

private:
    /**
     * Reads from the memory of which ever device is mapped to the specified address
     */
    uint8_t ReadDeviceMemory(const uint16_t InAddress);

private:
    uint8_t m_LastBusData = 0;

    std::unique_ptr<Cpu> m_pCpu;
    std::unique_ptr<PPU> m_pPPU;
    std::unique_ptr<Memory> m_pMemory;
    std::unique_ptr<Cartridge> m_pCartridge;

    std::array<Controller, 2> m_Controllers;

    bool m_bCanSingleStep = false;
    bool m_bIsFrameComplete = false;
    bool m_bEnableSingleStepMode = false;
};