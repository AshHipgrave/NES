#pragma once

#include <cstdint>

struct SpriteSlot
{
    uint8_t Row = 0;
    uint8_t Tile = 0;
    uint8_t Attributes = 0;
    uint8_t X = 0;

    bool bIsZeroSprite = false;
};