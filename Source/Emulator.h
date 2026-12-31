#pragma once

#include <memory>
#include <string>
#include <array>

class Bus;
class Screen;
class UIManager;

struct SDL_Window;
struct SDL_Renderer;
typedef struct _SDL_GameController SDL_GameController;

struct SDLDeleter
{
    void operator()(SDL_Window* InWindow) const;
    void operator()(SDL_Renderer* InRenderer) const;
    void operator()(SDL_GameController* InController) const;
};

class Emulator
{
public:
    Emulator();
    ~Emulator();

    bool Run();
    void Stop();

private:
    bool Init();
    bool InitSDL();

    void HandleEvents();
    void HandleGameInput();
    void HandleCpuFault();

    void OnControllerConnected(const int InDeviceId);
    void OnControllerDisconnected(const int InDeviceId);

    void Clear();
    void Draw();
    void Present();

    void HandleStartupFailure(const std::string& InMessage);

private:
    bool m_bIsRunning = false;

    std::unique_ptr<Bus> m_pDataBus;
    std::unique_ptr<Screen> m_pScreen;
    std::unique_ptr<UIManager> m_pUIManager;

    std::unique_ptr<SDL_Window, SDLDeleter> m_pWindow;
    std::unique_ptr<SDL_Renderer, SDLDeleter> m_pRenderer;

    std::array<std::unique_ptr<SDL_GameController, SDLDeleter>, 2> m_pControllers;
};