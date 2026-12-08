#include "Label.h"

Label::Label(Coord position, std::wstring text, uint16_t attributes, TextOrientation orientation)
    : Widget(position, { 0, 0 }, false)
    , m_Text(std::move(text))
    , m_Attributes(attributes)
    , m_Orientation(orientation)
{
    RecalculateSize();
}

void Label::Update(float deltaTime)
{
    if (!m_IsGradientEnabled || m_GradientPalette.empty())
        return;

    m_GradientPhase += deltaTime * m_GradientSpeed;
    const float paletteSize = static_cast<float>(m_GradientPalette.size());
    if (m_GradientPhase >= paletteSize)
        m_GradientPhase = std::fmod(m_GradientPhase, paletteSize);
}

void Label::Render(ConsoleRenderer& renderer) const
{
    if (!IsVisible() || m_Text.empty())
        return;

    const Coord origin = GetPosition();

    if (!m_IsGradientEnabled || m_GradientPalette.empty())
    {
        if (m_Orientation == TextOrientation::Horizontal)
        {
            renderer.DrawString(origin, m_Text, m_Attributes);
            return;
        }

        for (size_t i = 0; i < m_Text.size(); ++i)
            renderer.DrawChar({ origin.x, static_cast<int16_t>(origin.y + i) }, m_Text[i], m_Attributes);
        return;
    }

    const size_t paletteCount = m_GradientPalette.size();
    const float spread = 0.35f;

    for (size_t i = 0; i < m_Text.size(); ++i)
    {
        const float wavePos = static_cast<float>(i) * spread + m_GradientPhase;
        const size_t colorIdx = static_cast<size_t>(wavePos) % paletteCount;
        const uint16_t charAttr = MakeAttributes(m_GradientPalette[colorIdx]);

        const Coord charPos = (m_Orientation == TextOrientation::Horizontal)
            ? Coord{ static_cast<int16_t>(origin.x + i), origin.y }
        : Coord{ origin.x, static_cast<int16_t>(origin.y + i) };

        renderer.DrawChar(charPos, m_Text[i], charAttr);
    }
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

void Label::SetGradient(std::vector<Color> palette, float speed, bool enabled)
{
    m_GradientPalette = std::move(palette);
    m_GradientSpeed = speed;
    m_IsGradientEnabled = enabled;
}

void Label::RecalculateSize() noexcept
{
    const int16_t len = static_cast<int16_t>(m_Text.size());
    if (m_Orientation == TextOrientation::Horizontal)
        SetSize({ len, 1 });
    else
        SetSize({ 1, len });
}