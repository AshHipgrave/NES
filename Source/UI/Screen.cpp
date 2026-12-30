#include "pch.h"
#include "UI/Screen.h"
#include "System/PPU.h"
#include "Logging/Log.h"
#include "Types/SystemPalette.h"

Screen::Screen(SDL_Renderer* InRenderer)
    : m_pRenderer(InRenderer)
    , m_pRenderTexture(
        ::SDL_CreateTexture(InRenderer, 
                            SDL_PIXELFORMAT_ARGB8888, 
                            SDL_TEXTUREACCESS_STREAMING, 
                            PPU::k_ScreenWidth, 
                            PPU::k_ScreenHeight), ::SDL_DestroyTexture)
{
    if (!m_pRenderTexture)
    {
        EMULATOR_LOG_ERROR("Failed to create render texture: {}", ::SDL_GetError());
    }

    for (uint16_t i = 0; i < m_Colours.size(); i++)
    {
        m_Colours[i] = ConvertPixel(i);
    }
}

void Screen::Update(const std::span<const uint16_t> InFrameBuffer)
{
    void* pixelBuffer = nullptr;
    int pitch = 0;

    if (m_pRenderTexture == nullptr || ::SDL_LockTexture(m_pRenderTexture.get(), nullptr, &pixelBuffer, &pitch) != 0)
    {
        return;
    }

    for (size_t y = 0; y < PPU::k_ScreenHeight; y++)
    {
        uint32_t* row = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixelBuffer) + y * pitch);

        for (size_t x = 0; x < PPU::k_ScreenWidth; x++)
        {
            row[x] = m_Colours[InFrameBuffer[y * PPU::k_ScreenWidth + x] & 0x01FF];
        }
    }

    ::SDL_UnlockTexture(m_pRenderTexture.get());
}

void Screen::Draw()
{
    if (!m_pRenderTexture)
    {
        return;
    }

    int windowWidth  = 0;
    int windowHeight = 0;

    ::SDL_GetRendererOutputSize(m_pRenderer, &windowWidth, &windowHeight);

    const int scale = std::max(1, std::min(windowWidth / PPU::k_ScreenWidth, windowHeight / PPU::k_ScreenHeight));

    SDL_Rect target;

    target.w = PPU::k_ScreenWidth  * scale;
    target.h = PPU::k_ScreenHeight * scale;
    target.x = (windowWidth  - target.w) / 2;
    target.y = (windowHeight - target.h) / 2;

    ::SDL_RenderCopy(m_pRenderer, m_pRenderTexture.get(), nullptr, &target);
}

uint32_t Screen::ConvertPixel(const uint16_t InPixel)
{
    constexpr float k_Attenuation = 0.75f;

    const uint32_t colour = k_SystemPalette[InPixel & 0x3F];

    float red   = static_cast<float>((colour >> 16) & 0xFF);
    float green = static_cast<float>((colour >>  8) & 0xFF);
    float blue  = static_cast<float>(colour & 0xFF);

    const bool bEmphasizeRed   = (InPixel & 0x0040) != 0;
    const bool bEmphasizeBlue  = (InPixel & 0x0080) != 0;
    const bool bEmphasizeGreen = (InPixel & 0x0100) != 0;

    if (bEmphasizeGreen || bEmphasizeBlue)
    {
        red *= k_Attenuation;
    }

    if (bEmphasizeRed || bEmphasizeBlue)
    {
        green *= k_Attenuation;
    }

    if (bEmphasizeRed || bEmphasizeBlue)
    {
        blue *= k_Attenuation;
    }

    return 0xFF000000 |
        (static_cast<uint32_t>(red)   << 16) |
        (static_cast<uint32_t>(green) << 8)  |
         static_cast<uint32_t>(blue);
}
