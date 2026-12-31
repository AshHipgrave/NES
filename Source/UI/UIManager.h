#pragma once

#include <cstdint>
#include <deque>
#include <memory>
#include <span>
#include <string>

class Bus;
union SDL_Event;
struct SDL_Window;
struct SDL_Renderer;
struct MemoryEditor;
class PatternTableViewer;

struct ErrorDialog
{
    std::string Title;
    std::string Message;
};

class UIManager
{
public:
    explicit UIManager(Bus& InDataBus);
    ~UIManager();

    void Init(SDL_Window* InWindow, SDL_Renderer* InRenderer);

    void HandleUIEvents(const SDL_Event* InEvent);

    void Update();

    void Clear();
    void Draw();
    void Present(SDL_Renderer* InRenderer);

    bool WantsTextInput() const;

    void RequestErrorDialog(std::string InMessageTitle, std::string InMessageText);

private:
    void DrawLogMenu();
    void DrawMainMenu();

    void DrawCpuStatusOverlay();
    void DrawLoadROMDialog();

    void DrawMemoryView(MemoryEditor& InEditor, const char* InTitle, const std::span<const uint8_t> InData, bool& bOutIsOpen);
    void DrawErrorDialog();

    std::unique_ptr<MemoryEditor> CreateMemoryViewer() const;

private:
    Bus& m_DataBus;

    std::deque<ErrorDialog> m_PendingErrors;

    // Toggles
    bool m_bShowLoadROMDialog = false;
    bool m_bShowImGuiDemoWindow = false;
    bool m_bShowCpuStatusOverlay = false;
    bool m_bShowPatternTableViewer = false;

    // Memory Viewers
    bool m_bShowProgramROMViewer = false;
    bool m_bShowProgramRAMViewer = false;
    bool m_bShowWorkRAMMemoryViewer = false;
    bool m_bShowCharacterMemoryViewer = false;

    // PPU Memory Viewers
    bool m_bShowOAMDataMemoryViewer = false;
    bool m_bShowNametableMemoryViewer = false;

    std::unique_ptr<MemoryEditor> m_pWorkRAMViewer;
    std::unique_ptr<MemoryEditor> m_pProgramROMViewer;
    std::unique_ptr<MemoryEditor> m_pProgramRAMViewer;
    std::unique_ptr<MemoryEditor> m_pOAMDataMemoryViewer;
    std::unique_ptr<MemoryEditor> m_pCharacterMemoryViewer;
    std::unique_ptr<MemoryEditor> m_pNametableMemoryViewer;

    std::unique_ptr<PatternTableViewer> m_pPatternTableViewer;
};