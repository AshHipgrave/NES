#pragma once

struct MemoryEditor;

class UIManager
{
public:
    UIManager();
    ~UIManager();

    void Init(SDL_Window* InWindow, SDL_Renderer* InRenderer);

    void HandleUIEvents(const SDL_Event* InEvent);

    void Update();

    void Clear();
    void Draw();
    void Present(SDL_Renderer* InRenderer);

private:
    void DrawLogMenu();
    void DrawMainMenu();

    void DrawCpuStatusOverlay();
    void DrawLoadROMDialog();

    void DrawMemoryView(MemoryEditor& InEditor, const char* InTitle, void* InData, const size_t InDataSize, bool& bOutIsOpen);
    void DrawROMLoadErrorDialog();

    std::unique_ptr<MemoryEditor> CreateMemoryViewer() const;

private:
    std::string m_ROMLoadErrorReason;
    bool m_bShowLoadROMFailedDialog = false;

    // Toggles
    bool m_bShowLoadROMDialog = false;
    bool m_bShowCpuStatusOverlay = false;
    bool m_bEnableSingleStepMode = false;
    bool m_bShowImGuiDemoWindow = false;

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
};