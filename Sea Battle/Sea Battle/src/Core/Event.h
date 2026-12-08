#pragma once
#include "../pch.h"
#include "../Core/Types.h"

enum class KeyCode : uint16_t
{
    Unknown = 0,
    Up = VK_UP,
    Down = VK_DOWN,
    Left = VK_LEFT,
    Right = VK_RIGHT,
    W = 'W',
    A = 'A',
    S = 'S',
    D = 'D',
    R = 'R',
    Z = 'Z',
    Backspace = VK_BACK,
    Num0 = '0',
    Num1 = '1',
    Num2 = '2',
    Num3 = '3',
    Num4 = '4',
    Enter = VK_RETURN,
    Space = VK_SPACE,
    Escape = VK_ESCAPE,
    F1 = VK_F1,
    F2 = VK_F2,
    F3 = VK_F3,
    F4 = VK_F4,
};

enum class MouseButton : uint8_t
{
    Left,
    Right
};

class Event final
{
public:
    struct KeyPressed
    {
        KeyCode code = KeyCode::Unknown;
        wchar_t unicode = L'\0';
        bool alt = false;
        bool control = false;
        bool shift = false;
    };

    struct KeyReleased
    {
        KeyCode code = KeyCode::Unknown;
    };

    struct MouseMoved
    {
        Coord position;
    };

    struct MouseButtonPressed
    {
        MouseButton button = MouseButton::Left;
        Coord position;
    };

    struct Resized
    {
        Coord size;
    };

    struct FocusGained {};
    struct FocusLost {};
    struct Closed {};

    using EventData = std::variant<
        KeyPressed,
        KeyReleased,
        MouseMoved,
        MouseButtonPressed,
        Resized,
        FocusGained,
        FocusLost,
        Closed
    >;

private:
    EventData m_Data;

public:
    template <typename T>
    Event(T&& eventData) noexcept
        : m_Data(std::forward<T>(eventData))
    {
    }

    template <typename T>
    [[nodiscard]]
    bool Is() const noexcept
    {
        return std::holds_alternative<T>(m_Data);
    }

    template <typename T>
    [[nodiscard]]
    const T* GetIf() const noexcept
    {
        return std::get_if<T>(&m_Data);
    }
};