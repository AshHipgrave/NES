#include "pch.h"
#include "UI/UIManager.h"
#include "Core/Core.h"
#include "System/Cpu.h"
#include "Core/Utils.h"
#include "System/Bus.h"
#include "System/PPU.h"
#include "Logging/Log.h"
#include "System/Memory.h"
#include "System/Cartridge.h"
#include "ImGui/imgui.h"
#include "ImGui/imgui_impl_sdl2.h"
#include "ImGui/imgui_impl_sdlrenderer2.h"
#include "ImGui/imgui_memory_editor.h"
#include "ImGui/ImGuiFileDialog.h"

namespace
{
    struct LogLevelOption
    {
        const char* Label;
        ELogLevel Level;
    };

    constexpr LogLevelOption k_LogLevelOptions[] =
    {
        { "Off",     ELogLevel::Off     },
        { "Trace",   ELogLevel::Trace   },
        { "Debug",   ELogLevel::Debug   },
        { "Info",    ELogLevel::Info    },
        { "Warning", ELogLevel::Warning },
        { "Error",   ELogLevel::Error   },
        { "Fatal",   ELogLevel::Fatal   },
    };
}

UIManager::UIManager()
{
#if EMULATOR_DEBUG_BUILD
    m_bShowCpuStatusOverlay = true;
    m_bShowProgramRAMViewer = true;
    m_bShowWorkRAMMemoryViewer = true;
    m_bShowCharacterMemoryViewer = true;

    m_bEnableSingleStepMode = true;
#endif
}

UIManager::~UIManager()
{
    if (ImGui::GetCurrentContext() != nullptr)
    {
        ImGui_ImplSDLRenderer2_Shutdown();
        ImGui_ImplSDL2_Shutdown();

        ImGui::DestroyContext();
    }
}

void UIManager::Init(SDL_Window* InWindow, SDL_Renderer* InRenderer)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

    ImGui::StyleColorsDark();

    ImGui_ImplSDL2_InitForSDLRenderer(InWindow, InRenderer);
    ImGui_ImplSDLRenderer2_Init(InRenderer);

    SDL_RenderSetScale(InRenderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);

    m_pWorkRAMViewer = CreateMemoryViewer();
    m_pProgramRAMViewer = CreateMemoryViewer();

    m_pProgramROMViewer = CreateMemoryViewer();
    m_pCharacterMemoryViewer = CreateMemoryViewer();

    m_pNametableMemoryViewer = CreateMemoryViewer();
    m_pOAMDataMemoryViewer = CreateMemoryViewer();
}

void UIManager::HandleUIEvents(const SDL_Event* InEvent)
{
    ImGui_ImplSDL2_ProcessEvent(InEvent);
}

void UIManager::Update()
{

}

void UIManager::Clear()
{
    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
}

void UIManager::Draw()
{
    DrawMainMenu();

    if (m_bShowCpuStatusOverlay)
        DrawCpuStatusOverlay();

    if (m_bShowLoadROMDialog)
        DrawLoadROMDialog();

    Bus* bus = Bus::Get();
    bus->SetSingleStepModeEnabled(m_bEnableSingleStepMode);

    if (m_bShowWorkRAMMemoryViewer)
        DrawMemoryView(*m_pWorkRAMViewer, "Work RAM", bus->GetMemory()->m_MemoryBuffer, sizeof(Memory::m_MemoryBuffer), m_bShowWorkRAMMemoryViewer);

    if (bus->HasCartridgeLoaded())
    {
        Cartridge* cartridge = bus->GetCartridge();
        PPU* ppu = bus->GetPPU();

        if (m_bShowProgramROMViewer)
            DrawMemoryView(*m_pProgramROMViewer, "Program ROM", cartridge->m_ProgramROM.data(), cartridge->m_ProgramROM.size(), m_bShowProgramROMViewer);

        if (m_bShowProgramRAMViewer)
            DrawMemoryView(*m_pProgramRAMViewer, "Program RAM", cartridge->m_ProgramRAM.data(), cartridge->m_ProgramRAM.size(), m_bShowProgramRAMViewer);

        if (m_bShowCharacterMemoryViewer)
            DrawMemoryView(*m_pCharacterMemoryViewer, "Character RAM", cartridge->m_CharacterROM.data(), cartridge->m_CharacterROM.size(), m_bShowCharacterMemoryViewer);

        if (m_bShowOAMDataMemoryViewer)
            DrawMemoryView(*m_pOAMDataMemoryViewer, "OAM Data", ppu->m_OAMData.data(), ppu->m_OAMData.size(), m_bShowOAMDataMemoryViewer);

        if (m_bShowNametableMemoryViewer)
            DrawMemoryView(*m_pNametableMemoryViewer, "Nametables", ppu->m_NametableVRAM.data(), ppu->m_NametableVRAM.size(), m_bShowNametableMemoryViewer);
    }

    if (m_bShowImGuiDemoWindow)
        ImGui::ShowDemoWindow(&m_bShowImGuiDemoWindow);

    DrawErrorDialog();
}

void UIManager::Present(SDL_Renderer* InRenderer)
{
    ImGui::Render();
    ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), InRenderer);
    SDL_RenderPresent(InRenderer);
}

void UIManager::RequestErrorDialog(std::string InMessageTitle, std::string InMessageText)
{
    m_PendingErrors.push_back({ std::move(InMessageTitle), std::move(InMessageText) });
}

void UIManager::DrawLogMenu()
{
    if (ImGui::BeginMenu("Log Level"))
    {
        const ELogLevel currentLevel = Log::GetInstance().GetLogLevel();

        for (const LogLevelOption& option : k_LogLevelOptions)
        {
            if (ImGui::MenuItem(option.Label, NULL, option.Level == currentLevel))
            {
                Log::GetInstance().SetLogLevel(option.Level);
            }
        }

        ImGui::EndMenu();
    }
}

void UIManager::DrawMainMenu()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Load ROM"))
            {
                IGFD::FileDialogConfig config;
                config.path = ".";
                config.flags |= ImGuiFileDialogFlags_CaseInsensitiveExtention;

                if (std::filesystem::is_directory("./ROMs"))
                    config.path = "./ROMs";

                ImGuiFileDialog::Instance()->OpenDialog("LoadRomKey", "Load ROM File", ".nes,.rom", config);
                
                m_bShowLoadROMDialog = true;
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Debug"))
        {
            ImGui::MenuItem("Enable Single-Step Mode", NULL, &m_bEnableSingleStepMode);
            ImGui::MenuItem("Enable CPU Status Overlay", NULL, &m_bShowCpuStatusOverlay);
            ImGui::Separator();

            ImGui::MenuItem("Enable Work RAM Viewer", NULL, &m_bShowWorkRAMMemoryViewer);
            ImGui::MenuItem("Enable Program RAM Viewer", NULL, &m_bShowProgramRAMViewer);
            ImGui::MenuItem("Enable Program ROM Viewer", NULL, &m_bShowProgramROMViewer);
            ImGui::MenuItem("Enable Character RAM Viewer", NULL, &m_bShowCharacterMemoryViewer);

            ImGui::Separator();

            ImGui::MenuItem("Enable OAM Data Viewer", NULL, &m_bShowOAMDataMemoryViewer);
            ImGui::MenuItem("Enable Nametable Viewer", NULL, &m_bShowNametableMemoryViewer);

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Log"))
        {
            DrawLogMenu();

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help"))
        {
            ImGui::MenuItem("Show ImGui Demo", NULL, &m_bShowImGuiDemoWindow);

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void UIManager::DrawCpuStatusOverlay()
{
    ImGuiIO& io = ImGui::GetIO();

    ImVec2 windowPosition = ImVec2(10.0f, io.DisplaySize.y - 10.0f);
    ImVec2 windowPostionPivot = ImVec2(0.0f, 1.0f);

    ImGui::SetNextWindowPos(windowPosition, ImGuiCond_Always, windowPostionPivot);
    ImGui::SetNextWindowBgAlpha(0.75f);

    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;

    if (ImGui::Begin("Register View", &m_bShowCpuStatusOverlay, windowFlags))
    {
        const char* format_byte_space = "%02X ";

        const Cpu* cpu = Bus::Get()->GetCPU();
        const CpuRegisters registers = cpu->GetRegisters();

        const ImU16 pc = registers.ProgramCounter;
        ImGui::Text("Program Counter: ");
        ImGui::SameLine();
        ImGui::Text("$%04X", pc);

        const ImU8 sp = registers.StackPointer;
        ImGui::Text("Stack Pointer:     ");
        ImGui::SameLine();
        ImGui::Text(format_byte_space, sp);

        const ImU8 accumulator = registers.Accumulator;
        ImGui::Text("Accumulator:       ");
        ImGui::SameLine();
        ImGui::Text(format_byte_space, accumulator);

        const ImU8 xReg = registers.X;
        ImGui::Text("X Register:        ");
        ImGui::SameLine();
        ImGui::Text(format_byte_space, xReg);

        const ImU8 yReg = registers.Y;
        ImGui::Text("Y Register:        ");
        ImGui::SameLine();
        ImGui::Text(format_byte_space, yReg);

        const std::string statusReg = std::format("{:02X}", registers.GetFlags());
        ImGui::Text("P Register:        ");
        ImGui::SameLine();
        ImGui::Text(statusReg.c_str());

        ImGui::Separator();

        for (int i = 0; i < 8; i++)
        {
            const ECpuFlag flag = static_cast<ECpuFlag>(i);

            const ImU8 flagBit = registers.IsFlagSet(flag) ? 1 : 0;
            const std::string flagStr = Utils::ConvertFlagToString(flag);

            ImGui::Text("%s .................. %d", flagStr.c_str(), flagBit);
        }
    }

    ImGui::End();
}

void UIManager::DrawLoadROMDialog()
{
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 windowSize = ImVec2(io.DisplaySize.x / 2.0f, io.DisplaySize.y / 2.0f);

    if (ImGuiFileDialog::Instance()->Display("LoadRomKey", ImGuiWindowFlags_NoCollapse, windowSize))
    {
        if (ImGuiFileDialog::Instance()->IsOk())
        {
            const std::string romFile = ImGuiFileDialog::Instance()->GetFilePathName();
            std::string errorMessage;

            const bool bWasSuccessful = Bus::Get()->LoadCartridge(romFile, errorMessage);

            if (!bWasSuccessful)
            {
                RequestErrorDialog("ROM Load Failed", std::format("Failed to load ROM file:\n{}", errorMessage));
            }
        }

        ImGuiFileDialog::Instance()->Close();
        m_bShowLoadROMDialog = false;
    }
}

void UIManager::DrawMemoryView(MemoryEditor& InEditor, const char* InTitle, void* InData, const size_t InDataSize, bool& bOutIsOpen)
{
    InEditor.DrawWindow(InTitle, InData, InDataSize);

    bOutIsOpen = InEditor.Open;
}

void UIManager::DrawErrorDialog()
{
    if (m_PendingErrors.empty())
    {
        return;
    }

    const std::string& title = m_PendingErrors.front().Title;
    const std::string& message = m_PendingErrors.front().Message;

    ImGui::OpenPopup(title.c_str());

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal(title.c_str(), NULL, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextUnformatted(message.c_str());
        ImGui::Spacing();

        if (ImGui::Button("OK", ImVec2(60, 0)))
        {
            ImGui::CloseCurrentPopup();

            m_PendingErrors.pop_front();
        }

        ImGui::EndPopup();
    }
}

std::unique_ptr<MemoryEditor> UIManager::CreateMemoryViewer() const
{
    auto result = std::make_unique<MemoryEditor>();
    result->ReadOnly = true;

    return result;
}
