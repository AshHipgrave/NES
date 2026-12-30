#include "pch.h"
#include "UI/PatternTableViewer.h"
#include "System/PPU.h"
#include "ImGui/imgui.h"
#include "Types/SystemPalette.h"

PatternTableViewer::PatternTableViewer(SDL_Renderer* InRenderer)
    : m_pTexture(
        ::SDL_CreateTexture(InRenderer,
                            SDL_PIXELFORMAT_ARGB8888,
                            SDL_TEXTUREACCESS_STREAMING,
                            k_Width,
                            k_Height), ::SDL_DestroyTexture)
{
}

void PatternTableViewer::DrawWindow(const PPU& InPPU, bool& bOutIsOpen)
{
    if (ImGui::Begin("Pattern Tables", &bOutIsOpen, ImGuiWindowFlags_AlwaysAutoResize))
    {
        UpdateTexture(InPPU);

        ImGui::Image(reinterpret_cast<ImTextureID>(m_pTexture.get()), ImVec2(k_Width * 2.0f, k_Height * 2.0f));
        ImGui::SliderInt("Palette", &m_SelectedPalette, 0, 7);

        for (int i = 0; i < 32; i++)
        {
            const uint32_t colour = k_SystemPalette[InPPU.PeekPalette(static_cast<uint8_t>(i))];

            const ImVec4 buttonColour(
                ((colour >> 16) & 0xFF) / 255.0f,
                ((colour >>  8) & 0xFF) / 255.0f,
                (colour & 0xFF) / 255.0f, 1.0f);

            ImGui::PushID(i);

            if (ImGui::ColorButton("##Colour", buttonColour, ImGuiColorEditFlags_NoTooltip))
            {
                m_SelectedPalette = i / 4;
            }

            ImGui::PopID();

            if (i % 16 != 15)
            {
                ImGui::SameLine();
            }
        }
    }

    ImGui::End();
}

void PatternTableViewer::UpdateTexture(const PPU& InPPU)
{
    int pitch = 0;
    void* pixels = nullptr;

    if (m_pTexture == nullptr || ::SDL_LockTexture(m_pTexture.get(), nullptr, &pixels, &pitch) != 0)
    {
        return;
    }

    for (int y = 0; y < k_Height; y++)
    {
        uint32_t* row = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels) + static_cast<size_t>(y) * pitch);

        for (int x = 0; x < k_Width; x++)
        {
            // Each table is 16 x 16 tiles and each tile 16 bytes (8 rows of low bits and 8 rows of high bits)

            const int tile = (y / 8) * 16 + (x % 128) / 8;

            const uint16_t address = static_cast<uint16_t>((x / 128) * 0x1000 + tile * 16 + (y % 8));
            const int bit = 7 - (x % 8);

            const uint8_t lowBit  = (InPPU.PeekPatternTable(address) >> bit) & 0x01;
            const uint8_t highBit = (InPPU.PeekPatternTable(address + 8) >> bit) & 0x01;

            const uint8_t pixel = static_cast<uint8_t>((highBit << 1) | lowBit);

            // Pixel 0 is always transparent
            const uint8_t paletteIndex = pixel == 0 ? 0 : static_cast<uint8_t>(m_SelectedPalette * 4 + pixel);

            row[x] = k_SystemPalette[InPPU.PeekPalette(paletteIndex)];
        }
    }

    ::SDL_UnlockTexture(m_pTexture.get());
}