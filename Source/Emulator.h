#pragma once

class Bus;
class UIManager;

struct SDL_Window;
struct SDL_Renderer;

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
    std::unique_ptr<UIManager> m_pUIManager;

    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> m_pWindow;
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> m_pRenderer;
};