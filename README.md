# NES

An emualtor for the Nintendo Entertainment System (NES).

> **Work in progress.** Graphics are implemented, but controller input and sound are not.

![Screenshot](Screenshots/Mario.png)

## Status

| Component | State |
|---|---|
| CPU | All official opcodes and some unofficial ones used by games (nestest passes) |
| PPU | Backgrounds, sprites, scrolling, sprite 0 hit, greyscale and colour emphasis |
| Cartridges | iNES ROMs using mapper 0 (NROM) |
| Controllers | Not implemented |
| Sound (APU) | Not implemented |
| Other mappers | Not implemented |
| NES 2.0 ROMs | Not implemented |
| PAL timing | Not implemented |

## Building

### Prerequisites

- Visual Studio 2026 with the **Desktop development with C++** workload

### Compiling

1. Clone the repository:

   ```powershell
   git clone https://github.com/AshHipgrave/NES.git
   ```

2. Open `Emulator.sln` in Visual Studio.
3. Select the `Debug` or `Release` configuration and build.

The compiled program is written to `Build\x64\<Configuration>\NES.exe`.

## Running the Emulator

1. Open `NES.exe` compiled in the steps above.
2. Navigate to **File > Load ROM** and select a `.nes` file.

**Debug defaults to single-step mode**, this can be disabled by navigating to **Debug > Enable Single-Step Mode**.

### Debug Controls

| Key | Action |
|---|---|
| `F5` | Advance one instruction (single-step mode only) |
| `F6` | Save the last 50,000 instructions to `Trace.log` (Debug builds only) |

## Debugging

An ImGui menu is provided with several debug tools:

- Single-step mode - Advances a single instruction at a time, useful for inspecting the before/after state when an instruction executes
- A CPU overlay showing the status of CPU registers and flags
- Several memory viewers for work RAM, program RAM, program ROM, character memory, OAM and nametables
- A pattern table viewer

The emulator will write diagnostic messages to `Emulator.log`. The log level can be changed by navigating to **Log > Log Level**.

![Screenshot](Screenshots/Debuggers.png)

## Running nestest

1. Set `EMULATOR_RUN_NES_TEST_ROM` to `1` in `Source/Core/Core.h`
2. Load `ROMs/nestest/nestest.nes`
3. Wait for the **Illegal Instruction** message.
4. Press `F6`, then compare `Trace.log` with the reference log.

## Project structure

| Path | Contents |
|---|---|
| `Source/System` | CPU, PPU, memory, cartridge and data bus |
| `Source/UI` | Screen output, menus and debug windows |
| `Source/Logging` | Logging and instruction tracing |
| `Source/Types`, `Source/Enums` | Registers, opcodes, palette and flags |
| `Source/Core` | Platform detection and shared helpers |
| `Source/ImGui` | Dear ImGui and its extensions |
| `ThirdParty` | SDL2 and spdlog |
| `ROMs` | CPU test ROMs |

## Roadmap

- [ ] Controller input
- [ ] More mappers, starting with MMC1
- [ ] Sound
- [ ] Reset button
- [ ] PAL support
- [ ] Battery-backed saves

## Acknowledgements

- [SDL2](https://www.libsdl.org/), [Dear ImGui](https://github.com/ocornut/imgui), [ImGuiFileDialog](https://github.com/aiekick/ImGuiFileDialog) and [spdlog](https://github.com/gabime/spdlog)
- [NESdev Wiki](https://www.nesdev.org/wiki/) and the [masswerk 6502 instruction set reference](https://www.masswerk.at/6502/6502_instruction_set.html)
- Kevin Horton for nestest, and blargg for the NES CPU tests

## License

Released under the [MIT License](LICENSE). Third-party libraries and test ROMs remain under their own licences.

This project is not affiliated with or endorsed by Nintendo.