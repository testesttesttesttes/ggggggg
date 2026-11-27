#include "Slider.h"

Slider::Slider(Coord position, int32_t trackWidth, int32_t minVal, int32_t maxVal, int32_t initialVal, int32_t step)
    : Widget(position, { static_cast<int16_t>(trackWidth + 4), 1 }, true)
    , m_TrackWidth(trackWidth)
    , m_Min(minVal)
    , m_Max(std::max(minVal + 1, maxVal))
    , m_Step(std::max(1, step))
    , m_Value(initialVal)
{
    SetValue(initialVal);
}

void Slider::HandleEvent(const Event& event)
{
    if (!IsVisible() || !IsFocused())
        return;

    const auto* key = event.GetIf<Event::KeyPressed>();
    if (key == nullptr)
        return;

    if (key->code == KeyCode::Left || key->code == KeyCode::A)
        SetValue(m_Value - m_Step);
    else if (key->code == KeyCode::Right || key->code == KeyCode::D)
        SetValue(m_Value + m_Step);
}

void Slider::OnClickAt(Coord point)
{
    Widget::OnClick();
    SetValueFromScreenX(point.x);
}

void Slider::SetValueFromScreenX(int16_t screenX) noexcept
{
    if (m_TrackWidth <= 1)
        return;

    const int16_t localX = static_cast<int16_t>(screenX - GetPosition().x);
    const float clampedRatio = std::clamp(static_cast<float>(localX) / static_cast<float>(m_TrackWidth - 1), 0.0f, 1.0f);
    const float rawValue = static_cast<float>(m_Min) + clampedRatio * static_cast<float>(m_Max - m_Min);

    const int32_t steppedOffset = static_cast<int32_t>(std::round((rawValue - static_cast<float>(m_Min)) / static_cast<float>(m_Step))) * m_Step;
    SetValue(m_Min + steppedOffset);
}

void Slider::Render(ConsoleRenderer& renderer) const
{
    if (!IsVisible())
        return;

    const Coord origin = GetPosition();
    if (m_TrackWidth < 3)
        return;

    const uint16_t trackAttr = IsFocused() ? MakeAttributes(Color::Yellow) : MakeAttributes(Color::DarkGray);
    const uint16_t thumbAttr = IsFocused() ? MakeAttributes(Color::Black, Color::Yellow) : MakeAttributes(Color::White);

    const float ratio = static_cast<float>(m_Value - m_Min) / static_cast<float>(m_Max - m_Min);
    const int16_t thumbOffset = static_cast<int16_t>(std::round(ratio * static_cast<float>(m_TrackWidth - 1)));

    for (int16_t i = 0; i < m_TrackWidth; ++i)
    {
        const Coord cellPos{ static_cast<int16_t>(origin.x + i), origin.y };
        if (i == thumbOffset)
            renderer.DrawChar(cellPos, L'◆', thumbAttr);
        else
            renderer.DrawChar(cellPos, L'─', trackAttr);
    }

    if (m_ShowValue)
    {
        const std::wstring valStr = L" " + std::to_wstring(m_Value);
        renderer.DrawString({ static_cast<int16_t>(origin.x + m_TrackWidth), origin.y }, valStr, MakeAttributes(Color::White));
    }
}

void Slider::SetValue(int32_t value) noexcept
{
    if (value < m_Min)
        m_Value = m_Min;
    else if (value > m_Max)
        m_Value = m_Max;
    else
        m_Value = value;
}