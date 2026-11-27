#pragma once
#include "../pch.h"
#include "../Core/Event.h"

class ConsoleInput final
{
private:
    HANDLE m_hInput = INVALID_HANDLE_VALUE;
    DWORD m_OriginalMode = 0;
    DWORD m_PreviousMouseButtons = 0;
    Coord m_LastMousePos{ -1, -1 };
    bool m_IsMouseEnabled = true;
    bool m_IsValid = false;



public:
    ConsoleInput();
    ~ConsoleInput();

    ConsoleInput(const ConsoleInput&) = delete;
    ConsoleInput& operator=(const ConsoleInput&) = delete;

    [[nodiscard]]
    std::optional<Event> PollEvent();

    [[nodiscard]]
    bool IsValid() const noexcept { return m_IsValid; }

    void SetMouseEnabled(bool enabled) noexcept;

    [[nodiscard]]
    bool IsMouseEnabled() const noexcept { return m_IsMouseEnabled; }

private:
    [[nodiscard]]
    std::optional<Event> TranslateRecord(const INPUT_RECORD& record) noexcept;

    [[nodiscard]]
    Event TranslateKeyEvent(const KEY_EVENT_RECORD& keyEvent) const noexcept;

    [[nodiscard]]
    std::optional<Event> TranslateMouseEvent(const MOUSE_EVENT_RECORD& mouseEvent) noexcept;

    [[nodiscard]]
    KeyCode MapVirtualKey(WORD virtualKeyCode) const noexcept;
};