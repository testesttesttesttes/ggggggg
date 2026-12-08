#include "ConsoleInput.h"

ConsoleInput::ConsoleInput()
{
    m_hInput = ::GetStdHandle(STD_INPUT_HANDLE);
    if (m_hInput == INVALID_HANDLE_VALUE || m_hInput == nullptr)
        return;

    if (!::GetConsoleMode(m_hInput, &m_OriginalMode))
        return;

    DWORD newMode = ENABLE_EXTENDED_FLAGS | ENABLE_WINDOW_INPUT | ENABLE_MOUSE_INPUT;
    newMode &= ~ENABLE_QUICK_EDIT_MODE;

    if (!::SetConsoleMode(m_hInput, newMode))
        return;

    m_IsValid = true;
}

ConsoleInput::~ConsoleInput()
{
    if (m_IsValid && m_hInput != INVALID_HANDLE_VALUE)
        ::SetConsoleMode(m_hInput, m_OriginalMode);
}

std::optional<Event> ConsoleInput::PollEvent()
{
    if (!m_IsValid)
        return std::nullopt;

    DWORD eventsCount = 0;
    while (::GetNumberOfConsoleInputEvents(m_hInput, &eventsCount) && eventsCount > 0)
    {
        INPUT_RECORD record{};
        DWORD eventsRead = 0;

        if (!::ReadConsoleInputW(m_hInput, &record, 1, &eventsRead) || eventsRead == 0)
            return std::nullopt;

        std::optional<Event> event = TranslateRecord(record);
        if (event.has_value())
            return event;
    }

    return std::nullopt;
}

std::optional<Event> ConsoleInput::TranslateRecord(const INPUT_RECORD& record) noexcept
{
    switch (record.EventType)
    {
    case KEY_EVENT:
        return TranslateKeyEvent(record.Event.KeyEvent);

    case MOUSE_EVENT:
        return TranslateMouseEvent(record.Event.MouseEvent);

    case WINDOW_BUFFER_SIZE_EVENT:
        return Event::Resized{ { record.Event.WindowBufferSizeEvent.dwSize.X, record.Event.WindowBufferSizeEvent.dwSize.Y } };

    case FOCUS_EVENT:
        if (record.Event.FocusEvent.bSetFocus)
            return Event::FocusGained{};
        return Event::FocusLost{};

    default:
        return std::nullopt;
    }
}

Event ConsoleInput::TranslateKeyEvent(const KEY_EVENT_RECORD& keyEvent) const noexcept
{
    const KeyCode code = MapVirtualKey(keyEvent.wVirtualKeyCode);

    if (!keyEvent.bKeyDown)
        return Event::KeyReleased{ code };

    Event::KeyPressed pressed{};
    pressed.code = code;
    pressed.unicode = keyEvent.uChar.UnicodeChar;
    pressed.alt = (keyEvent.dwControlKeyState & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED)) != 0;
    pressed.control = (keyEvent.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) != 0;
    pressed.shift = (keyEvent.dwControlKeyState & SHIFT_PRESSED) != 0;

    return pressed;
}

KeyCode ConsoleInput::MapVirtualKey(WORD virtualKeyCode) const noexcept
{
    switch (virtualKeyCode)
    {
    case VK_UP:     return KeyCode::Up;
    case VK_DOWN:   return KeyCode::Down;
    case VK_LEFT:   return KeyCode::Left;
    case VK_RIGHT:  return KeyCode::Right;
    case 'W':       return KeyCode::W;
    case 'A':       return KeyCode::A;
    case 'S':       return KeyCode::S;
    case 'D':       return KeyCode::D;
    case 'R':       return KeyCode::R;
    case '0':       return KeyCode::Num0;
    case '1':       return KeyCode::Num1;
    case '2':       return KeyCode::Num2;
    case '3':       return KeyCode::Num3;
    case '4':       return KeyCode::Num4;
    case 'Z':     return KeyCode::Z;
    case VK_BACK: return KeyCode::Backspace;
    case VK_RETURN: return KeyCode::Enter;
    case VK_SPACE:  return KeyCode::Space;
    case VK_ESCAPE: return KeyCode::Escape;
    case VK_F3: return KeyCode::F3;
    case VK_F4: return KeyCode::F4;
    default:        return KeyCode::Unknown;
    }
}

void ConsoleInput::SetMouseEnabled(bool enabled) noexcept
{
    m_IsMouseEnabled = enabled;
    if (!m_IsValid || m_hInput == INVALID_HANDLE_VALUE)
        return;

    DWORD mode = ENABLE_EXTENDED_FLAGS | ENABLE_WINDOW_INPUT;
    mode &= ~ENABLE_QUICK_EDIT_MODE;

    if (m_IsMouseEnabled)
        mode |= ENABLE_MOUSE_INPUT;

    ::SetConsoleMode(m_hInput, mode);
}

std::optional<Event> ConsoleInput::TranslateMouseEvent(const MOUSE_EVENT_RECORD& mouseEvent) noexcept
{
    if (!m_IsMouseEnabled)
        return std::nullopt;

    const Coord pos{ mouseEvent.dwMousePosition.X, mouseEvent.dwMousePosition.Y };

    if (mouseEvent.dwEventFlags == MOUSE_MOVED)
    {
        m_PreviousMouseButtons = mouseEvent.dwButtonState;
        if (pos == m_LastMousePos)
            return std::nullopt;

        m_LastMousePos = pos;
        return Event::MouseMoved{ pos };
    }

    if (mouseEvent.dwEventFlags == 0)
    {
        const DWORD newlyPressed = mouseEvent.dwButtonState & ~m_PreviousMouseButtons;
        m_PreviousMouseButtons = mouseEvent.dwButtonState;

        if ((newlyPressed & FROM_LEFT_1ST_BUTTON_PRESSED) != 0)
            return Event::MouseButtonPressed{ MouseButton::Left, pos };

        if ((newlyPressed & RIGHTMOST_BUTTON_PRESSED) != 0)
            return Event::MouseButtonPressed{ MouseButton::Right, pos };
    }

    return std::nullopt;
}