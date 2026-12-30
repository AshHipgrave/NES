#pragma once

#include <cstdint>
#include <memory>
#include <SDL.h>

class PPU;

class PatternTableViewer
{
public:
    explicit PatternTableViewer(SDL_Renderer* InRenderer);

    void DrawWindow(const PPU& InPPU, bool& bOutIsOpen);

private:
    void UpdateTexture(const PPU& InPPU);

private:
    static constexpr int k_Width = 256;
    static constexpr int k_Height = 128;

    int m_SelectedPalette = 0;

    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> m_pTexture;
};