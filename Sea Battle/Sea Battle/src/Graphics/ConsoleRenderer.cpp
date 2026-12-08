#include "ConsoleRenderer.h"

ConsoleRenderer::ConsoleRenderer(std::wstring_view title)
{
    if (!InitHandle(title))
        return;

    InitDefaultWindow();
    HideSystemCursor();
    Clear();
    m_IsValid = true;
}

ConsoleRenderer::ConsoleRenderer(int16_t width, int16_t height, std::wstring_view title)
{
    if (!InitHandle(title))
        return;

    InitFixedWindow(width, height);
    HideSystemCursor();
    Clear();
    m_IsValid = true;
}

ConsoleRenderer::ConsoleRenderer(bool fullscreen, std::wstring_view title)
{
    if (!InitHandle(title))
        return;

    if (fullscreen)
        InitFullscreenWindow();
    else
        InitDefaultWindow();

    HideSystemCursor();
    Clear();
    m_IsValid = true;
}

ConsoleRenderer::~ConsoleRenderer()
{
    if (m_hOutput == INVALID_HANDLE_VALUE || m_hOutput == nullptr)
        return;

    CONSOLE_CURSOR_INFO cursorInfo{};
    if (::GetConsoleCursorInfo(m_hOutput, &cursorInfo))
    {
        cursorInfo.bVisible = TRUE;
        ::SetConsoleCursorInfo(m_hOutput, &cursorInfo);
    }
}

void ConsoleRenderer::Clear()
{
    Clear(L' ', m_DefaultAttributes);
}

void ConsoleRenderer::Clear(wchar_t fillChar, uint16_t attributes)
{
    CHAR_INFO cell{};
    cell.Char.UnicodeChar = fillChar;
    cell.Attributes = attributes;

    std::fill(m_BackBuffer.begin(), m_BackBuffer.end(), cell);
}

void ConsoleRenderer::DrawChar(Coord pos, wchar_t ch, uint16_t attributes) noexcept
{
    if (!IsValidPosition(pos))
        return;

    const size_t index = static_cast<size_t>(pos.y) * m_Size.x + pos.x;
    m_BackBuffer[index].Char.UnicodeChar = ch;
    m_BackBuffer[index].Attributes = attributes;
}

void ConsoleRenderer::DrawString(Coord pos, std::wstring_view text, uint16_t attributes) noexcept
{
    for (size_t i = 0; i < text.size(); ++i)
    {
        const Coord charPos{ static_cast<int16_t>(pos.x + i), pos.y };
        if (!IsValidPosition(charPos))
            break;

        DrawChar(charPos, text[i], attributes);
    }
}

void ConsoleRenderer::DrawLine(Coord start, Coord end, wchar_t ch, uint16_t attributes) noexcept
{
    int16_t x0 = start.x;
    int16_t y0 = start.y;
    const int16_t x1 = end.x;
    const int16_t y1 = end.y;

    const int16_t dx = static_cast<int16_t>(std::abs(x1 - x0));
    const int16_t dy = static_cast<int16_t>(-std::abs(y1 - y0));
    const int16_t sx = x0 < x1 ? 1 : -1;
    const int16_t sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy;

    while (true)
    {
        DrawChar({ x0, y0 }, ch, attributes);
        if (x0 == x1 && y0 == y1)
            break;

        const int16_t e2 = static_cast<int16_t>(2 * err);
        if (e2 >= dy)
        {
            err = static_cast<int16_t>(err + dy);
            x0 = static_cast<int16_t>(x0 + sx);
        }
        if (e2 <= dx)
        {
            err = static_cast<int16_t>(err + dx);
            y0 = static_cast<int16_t>(y0 + sy);
        }
    }
}

void ConsoleRenderer::DrawRect(Coord topLeft, Coord size, uint16_t attributes, BorderStyle style) noexcept
{
    if (size.x < 2 || size.y < 2)
        return;

    const int16_t right = static_cast<int16_t>(topLeft.x + size.x - 1);
    const int16_t bottom = static_cast<int16_t>(topLeft.y + size.y - 1);

    DrawChar(topLeft, style.topLeft, attributes);
    DrawChar({ right, topLeft.y }, style.topRight, attributes);
    DrawChar({ topLeft.x, bottom }, style.bottomLeft, attributes);
    DrawChar({ right, bottom }, style.bottomRight, attributes);

    if (size.x > 2)
    {
        DrawLine({ static_cast<int16_t>(topLeft.x + 1), topLeft.y }, { static_cast<int16_t>(right - 1), topLeft.y }, style.horizontal, attributes);
        DrawLine({ static_cast<int16_t>(topLeft.x + 1), bottom }, { static_cast<int16_t>(right - 1), bottom }, style.horizontal, attributes);
    }

    if (size.y > 2)
    {
        DrawLine({ topLeft.x, static_cast<int16_t>(topLeft.y + 1) }, { topLeft.x, static_cast<int16_t>(bottom - 1) }, style.vertical, attributes);
        DrawLine({ right, static_cast<int16_t>(topLeft.y + 1) }, { right, static_cast<int16_t>(bottom - 1) }, style.vertical, attributes);
    }
}

void ConsoleRenderer::FillRect(Coord topLeft, Coord size, wchar_t fillChar, uint16_t attributes) noexcept
{
    if (size.x <= 0 || size.y <= 0)
        return;

    for (int16_t y = 0; y < size.y; ++y)
    {
        for (int16_t x = 0; x < size.x; ++x)
            DrawChar({ static_cast<int16_t>(topLeft.x + x), static_cast<int16_t>(topLeft.y + y) }, fillChar, attributes);
    }
}

void ConsoleRenderer::HighlightCursorCell(Coord pos) noexcept
{
    if (!IsValidPosition(pos))
        return;

    const size_t index = static_cast<size_t>(pos.y) * m_Size.x + pos.x;
    m_BackBuffer[index].Attributes = MakeAttributes(Color::Black, Color::White);
}

void ConsoleRenderer::Present()
{
    const COORD bufferSize{ m_Size.x, m_Size.y };
    const COORD bufferCoord{ 0, 0 };
    SMALL_RECT writeRegion{ 0, 0, static_cast<SHORT>(m_Size.x - 1), static_cast<SHORT>(m_Size.y - 1) };

    ::WriteConsoleOutputW(m_hOutput, m_BackBuffer.data(), bufferSize, bufferCoord, &writeRegion);
    std::swap(m_BackBuffer, m_FrontBuffer);
}

void ConsoleRenderer::Resize(int16_t width, int16_t height)
{
    if (width < 60 || height < 20)
        return;

    InitFixedWindow(width, height);
    HideSystemCursor();
    Clear();
}

void ConsoleRenderer::SetFontSize(int16_t width, int16_t height, std::wstring_view fontName) noexcept
{
    if (m_hOutput == INVALID_HANDLE_VALUE || m_hOutput == nullptr)
        return;

    CONSOLE_FONT_INFOEX cfi{};
    cfi.cbSize = sizeof(CONSOLE_FONT_INFOEX);
    if (!::GetCurrentConsoleFontEx(m_hOutput, FALSE, &cfi))
        return;

    cfi.dwFontSize.X = width;
    cfi.dwFontSize.Y = height;
    cfi.FontFamily = FF_DONTCARE;
    cfi.FontWeight = FW_NORMAL;

    const size_t copyLen = std::min<size_t>(fontName.size(), LF_FACESIZE - 1);
    std::memcpy(cfi.FaceName, fontName.data(), copyLen * sizeof(wchar_t));
    cfi.FaceName[copyLen] = L'\0';

    ::SetCurrentConsoleFontEx(m_hOutput, FALSE, &cfi);
}

void ConsoleRenderer::SyncBufferToWindow()
{
    if (m_hOutput == INVALID_HANDLE_VALUE || m_hOutput == nullptr)
        return;

    HWND consoleWindow = ::GetConsoleWindow();
    if (consoleWindow != nullptr)
        ::ShowWindow(consoleWindow, SW_MAXIMIZE);

    const COORD maxWindow = ::GetLargestConsoleWindowSize(m_hOutput);
    if (maxWindow.X <= 0 || maxWindow.Y <= 0)
        return;

    const SMALL_RECT windowRect{ 0, 0, static_cast<SHORT>(maxWindow.X - 1), static_cast<SHORT>(maxWindow.Y - 1) };
    ::SetConsoleScreenBufferSize(m_hOutput, maxWindow);
    ::SetConsoleWindowInfo(m_hOutput, TRUE, &windowRect);

    ResizeBuffers({ maxWindow.X, maxWindow.Y });
}

bool ConsoleRenderer::IsValidPosition(Coord pos) const noexcept
{
    return pos.x >= 0 && pos.x < m_Size.x && pos.y >= 0 && pos.y < m_Size.y;
}

bool ConsoleRenderer::InitHandle(std::wstring_view title)
{
    m_DefaultAttributes = MakeAttributes(Color::Gray, Color::Black);
    m_hOutput = ::GetStdHandle(STD_OUTPUT_HANDLE);

    if (m_hOutput == INVALID_HANDLE_VALUE || m_hOutput == nullptr)
        return false;

    ::SetConsoleTitleW(title.data());
    return true;
}

void ConsoleRenderer::InitDefaultWindow()
{
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (!::GetConsoleScreenBufferInfo(m_hOutput, &csbi))
        return;

    const int16_t width = static_cast<int16_t>(csbi.srWindow.Right - csbi.srWindow.Left + 1);
    const int16_t height = static_cast<int16_t>(csbi.srWindow.Bottom - csbi.srWindow.Top + 1);

    ResizeBuffers({ width, height });
    ::SetConsoleScreenBufferSize(m_hOutput, { width, height });
}

void ConsoleRenderer::InitFixedWindow(int16_t width, int16_t height)
{
    const SMALL_RECT minRect{ 0, 0, 1, 1 };
    ::SetConsoleWindowInfo(m_hOutput, TRUE, &minRect);

    const COORD bufferSize{ width, height };
    if (!::SetConsoleScreenBufferSize(m_hOutput, bufferSize))
        return;

    const SMALL_RECT windowRect{ 0, 0, static_cast<SHORT>(width - 1), static_cast<SHORT>(height - 1) };
    if (!::SetConsoleWindowInfo(m_hOutput, TRUE, &windowRect))
        return;

    ResizeBuffers({ width, height });
}

void ConsoleRenderer::InitFullscreenWindow()
{
    COORD fullscreenSize{};
    if (!::SetConsoleDisplayMode(m_hOutput, CONSOLE_FULLSCREEN_MODE, &fullscreenSize))
    {
        HWND consoleWindow = ::GetConsoleWindow();
        ::ShowWindow(consoleWindow, SW_MAXIMIZE);

        CONSOLE_SCREEN_BUFFER_INFO csbi{};
        ::GetConsoleScreenBufferInfo(m_hOutput, &csbi);
        fullscreenSize.X = csbi.srWindow.Right - csbi.srWindow.Left + 1;
        fullscreenSize.Y = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
    }

    ::SetConsoleScreenBufferSize(m_hOutput, fullscreenSize);
    ResizeBuffers({ fullscreenSize.X, fullscreenSize.Y });
}

void ConsoleRenderer::ResizeBuffers(Coord newSize)
{
    m_Size = newSize;
    const size_t totalCells = static_cast<size_t>(m_Size.x) * static_cast<size_t>(m_Size.y);

    CHAR_INFO emptyCell{};
    emptyCell.Char.UnicodeChar = L' ';
    emptyCell.Attributes = m_DefaultAttributes;

    m_BackBuffer.assign(totalCells, emptyCell);
    m_FrontBuffer.assign(totalCells, emptyCell);
}

void ConsoleRenderer::HideSystemCursor() const noexcept
{
    CONSOLE_CURSOR_INFO cursorInfo{};
    cursorInfo.dwSize = 1;
    cursorInfo.bVisible = FALSE;
    ::SetConsoleCursorInfo(m_hOutput, &cursorInfo);
}