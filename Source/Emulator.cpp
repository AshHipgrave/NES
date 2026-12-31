#include "pch.h"
#include "Emulator.h"
#include "UI/Screen.h"
#include "System/PPU.h"
#include "System/Bus.h"
#include "System/Cpu.h"
#include "Logging/Log.h"
#include "UI/UIManager.h"
#include "System/Controller.h"
#include "Logging/TraceBuffer.h"

#include <SDL.h>

void SDLDeleter::operator()(SDL_Window* InWindow) const
{
    ::SDL_DestroyWindow(InWindow);
}

void SDLDeleter::operator()(SDL_Renderer* InRenderer) const
{
    ::SDL_DestroyRenderer(InRenderer);
}

void SDLDeleter::operator()(SDL_GameController* InController) const
{
    ::SDL_GameControllerClose(InController);
}

Emulator::Emulator()
    : m_pDataBus(nullptr)
    , m_pUIManager(nullptr)
{
}

Emulator::~Emulator()
{
    m_pUIManager.reset();
    m_pScreen.reset();

    m_pRenderer.reset();
    m_pWindow.reset();

    for (auto& controller : m_pControllers)
    {
        controller.reset();
    }

    ::SDL_Quit();
}

bool Emulator::Run()
{
    if (Init() == false)
    {
        return false;
    }

    m_bIsRunning = true;

    double pendingTime = 0.0;
    uint64_t previousTime = ::SDL_GetPerformanceCounter();

    // TODO: Add PAL support
    constexpr double k_SecondsPerFrame = 1.0 / 60.0988; // NTSC

    while (m_bIsRunning)
    {
        HandleEvents();
        HandleGameInput();

        const uint64_t timeNow = ::SDL_GetPerformanceCounter();
        const double elapsedTime = static_cast<double>(timeNow - previousTime) / ::SDL_GetPerformanceFrequency();

        previousTime = timeNow;

        // Never try to catch up by more than two frames (e.g. if we were paused by a breakpoint)
        pendingTime = std::min(pendingTime + elapsedTime, 2.0 * k_SecondsPerFrame);

        // Re-check because 'HandleEvents' can set this to false.
        if (m_bIsRunning)
        {
            if (SDL_GetWindowFlags(m_pWindow.get()) & SDL_WINDOW_MINIMIZED)
            {
                SDL_Delay(50);
                continue;
            }

            if (m_pDataBus->HasCartridgeLoaded())
            {
                if (m_pDataBus->GetIsSingleStepEnabled())
                {
                    m_pDataBus->Tick();

                    pendingTime = 0.0;
                }
                else
                {
                    while (pendingTime >= k_SecondsPerFrame)
                    {
                        while (m_pDataBus->ConsumeFrameComplete() == false)
                        {
                            m_pDataBus->Tick();
                        }

                        pendingTime -= k_SecondsPerFrame;

                        const uint64_t timeSpent = ::SDL_GetPerformanceCounter() - timeNow;

                        if (static_cast<double>(timeSpent) / ::SDL_GetPerformanceFrequency() > k_SecondsPerFrame)
                        {
                            pendingTime = std::fmod(pendingTime, k_SecondsPerFrame);
                        }
                    }
                }
            }

            HandleCpuFault();

            Clear();
            Draw();
            Present();
        }
    }

    return true;
}

void Emulator::Stop()
{
    m_bIsRunning = false;
}

bool Emulator::Init()
{
    m_pDataBus = std::make_unique<Bus>();
    m_pDataBus->InitDevices();

#if EMULATOR_DEBUG_BUILD
    m_pDataBus->SetSingleStepModeEnabled(true);
#endif

    m_pUIManager = std::make_unique<UIManager>(*m_pDataBus);

    if (InitSDL())
    {
        m_pScreen = std::make_unique<Screen>(m_pRenderer.get());

        m_pUIManager->Init(m_pWindow.get(), m_pRenderer.get());

        return true;
    }

    return false;
}

bool Emulator::InitSDL()
{
    if (SDL_Init(SDL_INIT_EVERYTHING) != 0)
    {
        HandleStartupFailure("Failed to initialise SDL2");
        return false;
    }

    m_pWindow.reset(
        SDL_CreateWindow("NES Emulator", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI));

    if (m_pWindow == nullptr)
    {
        HandleStartupFailure("Failed to create an SDL2 window");
        return false;
    }

    m_pRenderer.reset(
        SDL_CreateRenderer(m_pWindow.get(), -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC));

    if (m_pRenderer == nullptr)
    {
        HandleStartupFailure("Failed to initialise SDL2 renderer");
        return false;
    }

    SDL_SetRenderDrawColor(m_pRenderer.get(), 100, 149, 237, 255);

    return true;
}

void Emulator::HandleEvents()
{
    SDL_Event sdlEvent;

    while (SDL_PollEvent(&sdlEvent))
    {
        m_pUIManager->HandleUIEvents(&sdlEvent);

        switch (sdlEvent.type)
        {
            case SDL_QUIT:
            {
                Stop();
                break;
            }
            case SDL_WINDOWEVENT:
            {
                if (sdlEvent.window.event == SDL_WINDOWEVENT_CLOSE)
                {
                    Stop();
                }
                break;
            }
            case SDL_KEYDOWN:
            {
                if (m_pDataBus->GetIsSingleStepEnabled() && sdlEvent.key.keysym.sym == SDLK_F5)
                {
                    m_pDataBus->SetCanPerformSingleStep();
                }
                else if (sdlEvent.key.keysym.sym == SDLK_F6)
                {
                    EMULATOR_WRITE_TRACE();
                }
                break;
            }
            case SDL_CONTROLLERDEVICEADDED:
            {
                OnControllerConnected(sdlEvent.cdevice.which);
                break;
            }
            case SDL_CONTROLLERDEVICEREMOVED:
            {
                OnControllerDisconnected(sdlEvent.cdevice.which);
                break;
            }
        }
    }
}

void Emulator::HandleGameInput()
{
    struct InputBinding
    {
        EControllerButton Button;
        SDL_Scancode Key;
        SDL_GameControllerButton GamepadButton;
    };

    static constexpr InputBinding k_InputBindings[] =
    {
        { EControllerButton::A,      SDL_SCANCODE_X,      SDL_CONTROLLER_BUTTON_A          },
        { EControllerButton::B,      SDL_SCANCODE_Z,      SDL_CONTROLLER_BUTTON_X          },
        { EControllerButton::Select, SDL_SCANCODE_RSHIFT, SDL_CONTROLLER_BUTTON_BACK       },
        { EControllerButton::Start,  SDL_SCANCODE_RETURN, SDL_CONTROLLER_BUTTON_START      },
        { EControllerButton::Up,     SDL_SCANCODE_UP,     SDL_CONTROLLER_BUTTON_DPAD_UP    },
        { EControllerButton::Down,   SDL_SCANCODE_DOWN,   SDL_CONTROLLER_BUTTON_DPAD_DOWN  },
        { EControllerButton::Left,   SDL_SCANCODE_LEFT,   SDL_CONTROLLER_BUTTON_DPAD_LEFT  },
        { EControllerButton::Right,  SDL_SCANCODE_RIGHT,  SDL_CONTROLLER_BUTTON_DPAD_RIGHT }
    };

    const Uint8* keyboardState = ::SDL_GetKeyboardState(nullptr);

    const bool bUIHasFocus = m_pUIManager->WantsTextInput();

    for (size_t port = 0; port < m_pControllers.size(); port++)
    {
        SDL_GameController* controller = m_pControllers[port].get();

        for (const InputBinding& binding : k_InputBindings)
        {
            bool bIsPressed = port == 0 && !bUIHasFocus && keyboardState[binding.Key] != 0;

            if (controller != nullptr)
            {
                bIsPressed |= ::SDL_GameControllerGetButton(controller, binding.GamepadButton) != 0;
            }

            m_pDataBus->GetController(port).SetButtonState(binding.Button, bIsPressed);
        }
    }
}

void Emulator::HandleCpuFault()
{
    if (const std::optional<CpuFault> fault = m_pDataBus->GetCPU()->ConsumeFault())
    {
        m_pUIManager->RequestErrorDialog("Illegal Instruction", std::format("Program attempted to run an unsupported opcode 0x{:02X} at address 0x{:04X}.\nThe CPU has been halted.", fault->OpCode, fault->Address));    
    }
}

void Emulator::OnControllerConnected(const int InDeviceId)
{
    for (size_t port = 0; port < m_pControllers.size(); port++)
    {
        if (m_pControllers[port] != nullptr)
        {
            continue;
        }

        m_pControllers[port].reset(::SDL_GameControllerOpen(InDeviceId));

        if (m_pControllers[port] == nullptr)
        {
            EMULATOR_LOG_ERROR("Failed to connect to gamepad {}: {}", InDeviceId, ::SDL_GetError());
            return;
        }

        const char* name = ::SDL_GameControllerName(m_pControllers[port].get());

        EMULATOR_LOG_INFO("Controller '{}' assigned to player {}", name ? name : "Unknown", port + 1);
        return;
    }
}

void Emulator::OnControllerDisconnected(const int InDeviceId)
{
    for (auto& controller : m_pControllers)
    {
        if (controller != nullptr && ::SDL_JoystickInstanceID(::SDL_GameControllerGetJoystick(controller.get())) == InDeviceId)
        {
            controller.reset();
            break;
        }
    }
}

void Emulator::Clear()
{
    SDL_RenderClear(m_pRenderer.get());

    m_pUIManager->Clear();
}

void Emulator::Draw()
{
    if (m_pDataBus->HasCartridgeLoaded())
    {
        m_pScreen->Update(m_pDataBus->GetPPU()->GetFrameBuffer());
        m_pScreen->Draw();
    }

    m_pUIManager->Draw();
}

void Emulator::Present()
{
    m_pUIManager->Present(m_pRenderer.get());
}

void Emulator::HandleStartupFailure(const std::string& InMessage)
{
    const std::string message = std::format("{}: {}", InMessage, ::SDL_GetError());

    EMULATOR_LOG_ERROR("Emulator start-up failed! {}", message);

    ::SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL2 Error", message.c_str(), nullptr);
}