#pragma once
#include "../Core/Types.h"

enum class ShipOrientation : uint8_t
{
    Horizontal,
    Vertical
};

struct Ship
{
    int16_t length = 1;
    Coord bow;
    ShipOrientation orientation = ShipOrientation::Horizontal;
    int16_t hits = 0;

    [[nodiscard]]
    bool IsSunk() const noexcept { return hits >= length; }
};