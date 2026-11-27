#include "Button.h"

Button::Button(Coord position, Coord size, std::wstring caption, std::function<void()> onClick)
    : Widget(position, size, false)
    , m_Caption(std::move(caption))
    , m_OnClick(std::move(onClick))
{
}

void Button::HandleEvent(const Event& event)
{
    if (!IsVisible() || !IsFocused())
        return;

    const auto* key = event.GetIf<Event::KeyPressed>();
    if (key == nullptr)
        return;

    if (key->code == KeyCode::Enter || key->code == KeyCode::Space)
        OnClick();
}

void Button::OnClick()
{
    if (!IsVisible())
        return;

    m_ClickFeedbackTimer = 0.15f;

    if (m_OnClick)
        m_OnClick();
}

void Button::Update(float deltaTime)
{
    if (m_ClickFeedbackTimer <= 0.0f)
        return;

    m_ClickFeedbackTimer -= deltaTime;
    if (m_ClickFeedbackTimer < 0.0f)
        m_ClickFeedbackTimer = 0.0f;
}

void Button::Render(ConsoleRenderer& renderer) const
{
    if (!IsVisible())
        return;

    const Coord origin = GetPosition();
    const Coord size = GetSize();
    const bool isPressed = m_ClickFeedbackTimer > 0.0f;

    uint16_t borderAttr = IsFocused() ? MakeAttributes(Color::Yellow) : MakeAttributes(Color::Gray);
    uint16_t textAttr = IsFocused() ? MakeAttributes(Color::Black, Color::Yellow) : MakeAttributes(Color::White);

    if (isPressed)
    {
        borderAttr = MakeAttributes(Color::Black, Color::White);
        textAttr = MakeAttributes(Color::Black, Color::White);
    }

    renderer.DrawRect(origin, size, borderAttr);
    renderer.FillRect({ static_cast<int16_t>(origin.x + 1), static_cast<int16_t>(origin.y + 1) },
        { static_cast<int16_t>(size.x - 2), static_cast<int16_t>(size.y - 2) },
        L' ', textAttr);

    const int16_t textX = static_cast<int16_t>(origin.x + std::max<int16_t>(1, (size.x - static_cast<int16_t>(m_Caption.size())) / 2));
    const int16_t textY = static_cast<int16_t>(origin.y + size.y / 2);

    renderer.DrawString({ textX, textY }, m_Caption, textAttr);
}