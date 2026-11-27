#include "Label.h"

Label::Label(Coord position, std::wstring text, uint16_t attributes, TextOrientation orientation)
    : Widget(position, { 0, 0 }, false)
    , m_Text(std::move(text))
    , m_Attributes(attributes)
    , m_Orientation(orientation)
{
    RecalculateSize();
}

void Label::Render(ConsoleRenderer& renderer) const
{
    if (!IsVisible() || m_Text.empty())
        return;

    const Coord origin = GetPosition();
    if (m_Orientation == TextOrientation::Horizontal)
    {
        renderer.DrawString(origin, m_Text, m_Attributes);
        return;
    }

    for (size_t i = 0; i < m_Text.size(); ++i)
        renderer.DrawChar({ origin.x, static_cast<int16_t>(origin.y + i) }, m_Text[i], m_Attributes);
}

void Label::SetText(std::wstring text)
{
    m_Text = std::move(text);
    RecalculateSize();
}

void Label::SetOrientation(TextOrientation orientation) noexcept
{
    m_Orientation = orientation;
    RecalculateSize();
}

void Label::RecalculateSize() noexcept
{
    const int16_t len = static_cast<int16_t>(m_Text.size());
    if (m_Orientation == TextOrientation::Horizontal)
        SetSize({ len, 1 });
    else
        SetSize({ 1, len });
}