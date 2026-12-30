#pragma once

#include <memory>
#include <string>

class Bus;
class Screen;
class UIManager;

struct SDL_Window;
struct SDL_Renderer;

struct SDLDeleter
{
    void operator()(SDL_Window* InWindow) const;
    void operator()(SDL_Renderer* InRenderer) const;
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
    void HandleCpuFault();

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
};