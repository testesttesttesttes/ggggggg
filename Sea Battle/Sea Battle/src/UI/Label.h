#pragma once
#include "Widget.h"

enum class TextOrientation : uint8_t
{
    Horizontal,
    Vertical
};

class Label final : public Widget
{
private:
    std::wstring m_Text;
    uint16_t m_Attributes = 0;
    TextOrientation m_Orientation = TextOrientation::Horizontal;

public:
    Label(Coord position, std::wstring text, uint16_t attributes = MakeAttributes(Color::White),
        TextOrientation orientation = TextOrientation::Horizontal);

    virtual void Render(ConsoleRenderer& renderer) const override;

    void SetText(std::wstring text);
    void SetAttributes(uint16_t attributes) noexcept { m_Attributes = attributes; }
    void SetOrientation(TextOrientation orientation) noexcept;

    [[nodiscard]]
    const std::wstring& GetText() const noexcept { return m_Text; }

private:
    void RecalculateSize() noexcept;
};