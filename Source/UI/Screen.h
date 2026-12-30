#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <SDL.h>

class Screen
{
public:
    explicit Screen(SDL_Renderer* InRenderer);

    void Update(const std::span<const uint16_t> InFrameBuffer);
    void Draw();

private:
    static uint32_t ConvertPixel(const uint16_t InPixel);

private:
    SDL_Renderer* m_pRenderer = nullptr;

    std::array<uint32_t, 512> m_Colours = {};

    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> m_pRenderTexture;
};