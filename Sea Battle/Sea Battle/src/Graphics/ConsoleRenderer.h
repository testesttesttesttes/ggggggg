#pragma once
#include "../pch.h"
#include "../Core/Types.h"

class ConsoleRenderer final
{
private:
    HANDLE m_hOutput = INVALID_HANDLE_VALUE;
    Coord m_Size;
    uint16_t m_DefaultAttributes = 0;
    bool m_IsValid = false;

    std::vector<CHAR_INFO> m_BackBuffer;
    std::vector<CHAR_INFO> m_FrontBuffer;

public:
    explicit ConsoleRenderer(std::wstring_view title = L"Sea Battle");
    ConsoleRenderer(int16_t width, int16_t height, std::wstring_view title = L"Sea Battle");
    ConsoleRenderer(bool fullscreen, std::wstring_view title = L"Sea Battle");

    ~ConsoleRenderer();

    ConsoleRenderer(const ConsoleRenderer&) = delete;
    ConsoleRenderer& operator=(const ConsoleRenderer&) = delete;
    ConsoleRenderer(ConsoleRenderer&&) noexcept = default;
    ConsoleRenderer& operator=(ConsoleRenderer&&) noexcept = default;

    void Clear();
    void Clear(wchar_t fillChar, uint16_t attributes);

    void DrawChar(Coord pos, wchar_t ch, uint16_t attributes) noexcept;
    void DrawString(Coord pos, std::wstring_view text, uint16_t attributes) noexcept;
    void DrawLine(Coord start, Coord end, wchar_t ch, uint16_t attributes) noexcept;
    void DrawRect(Coord topLeft, Coord size, uint16_t attributes, BorderStyle style = BorderStyle::Single()) noexcept;
    void FillRect(Coord topLeft, Coord size, wchar_t fillChar, uint16_t attributes) noexcept;

    void HighlightCursorCell(Coord pos) noexcept;
    void Present();

    void Resize(int16_t width, int16_t height);
    void SetFontSize(int16_t width, int16_t height, std::wstring_view fontName = L"Consolas") noexcept;
    void SyncBufferToWindow();

    [[nodiscard]]
    bool IsValid() const noexcept { return m_IsValid; }

    [[nodiscard]]
    Coord GetSize() const noexcept { return m_Size; }

    [[nodiscard]]
    bool IsValidPosition(Coord pos) const noexcept;

private:
    bool InitHandle(std::wstring_view title);
    void InitDefaultWindow();
    void InitFixedWindow(int16_t width, int16_t height);
    void InitFullscreenWindow();

    void ResizeBuffers(Coord newSize);
    void HideSystemCursor() const noexcept;
};