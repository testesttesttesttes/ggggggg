#pragma once

#include "../pch.h"

struct Coord
{
    int16_t x = 0;
    int16_t y = 0;

    [[nodiscard]]
    constexpr bool operator==(const Coord&) const noexcept = default;
};

enum class Color : uint16_t
{
    Black = 0,
    DarkBlue = FOREGROUND_BLUE,
    DarkGreen = FOREGROUND_GREEN,
    DarkCyan = FOREGROUND_GREEN | FOREGROUND_BLUE,
    DarkRed = FOREGROUND_RED,
    DarkMagenta = FOREGROUND_RED | FOREGROUND_BLUE,
    DarkYellow = FOREGROUND_RED | FOREGROUND_GREEN,
    Gray = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
    DarkGray = FOREGROUND_INTENSITY,
    Blue = FOREGROUND_BLUE | FOREGROUND_INTENSITY,
    Green = FOREGROUND_GREEN | FOREGROUND_INTENSITY,
    Cyan = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY,
    Red = FOREGROUND_RED | FOREGROUND_INTENSITY,
    Magenta = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY,
    Yellow = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY,
    White = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY
};

struct BorderStyle
{
    wchar_t topLeft = L'┌';
    wchar_t topRight = L'┐';
    wchar_t bottomLeft = L'└';
    wchar_t bottomRight = L'┘';
    wchar_t horizontal = L'─';
    wchar_t vertical = L'│';

    static constexpr BorderStyle Single() noexcept
    {
        return { L'┌', L'┐', L'└', L'┘', L'─', L'│' };
    }

    static constexpr BorderStyle Double() noexcept
    {
        return { L'╔', L'╗', L'╚', L'╝', L'═', L'║' };
    }
};

[[nodiscard]]
constexpr uint16_t MakeAttributes(Color foreground, Color background = Color::Black) noexcept
{
    return static_cast<uint16_t>(foreground) | (static_cast<uint16_t>(background) << 4);
}