#include "InputBox.h"

InputBox::InputBox(Coord position, int16_t width, InputMode mode, size_t maxLength)
    : Widget(position, { width, 3 }, true)
    , m_MaxLength(maxLength)
    , m_Mode(mode)
    , m_NormalAttributes(MakeAttributes(Color::Gray))
    , m_FocusedAttributes(MakeAttributes(Color::Yellow))
{
}

void InputBox::HandleEvent(const Event& event)
{
    if (!IsVisible() || !IsFocused())
        return;

    const auto* key = event.GetIf<Event::KeyPressed>();
    if (key == nullptr)
        return;

    if (key->unicode == L'\b')
    {
        if (!m_Value.empty())
            m_Value.pop_back();
        return;
    }

    if (m_Value.size() >= m_MaxLength)
        return;

    if (IsCharAllowed(key->unicode))
        m_Value.push_back(key->unicode);
}

void InputBox::Update(float deltaTime)
{
    if (!IsFocused())
    {
        m_ShowCaret = false;
        return;
    }

    m_BlinkTimer += deltaTime;
    if (m_BlinkTimer >= 0.5f)
    {
        m_BlinkTimer = 0.0f;
        m_ShowCaret = !m_ShowCaret;
    }
}

void InputBox::Render(ConsoleRenderer& renderer) const
{
    if (!IsVisible())
        return;

    const Coord origin = GetPosition();
    const Coord size = GetSize();
    const uint16_t borderAttr = IsFocused() ? m_FocusedAttributes : m_NormalAttributes;

    renderer.DrawRect(origin, size, borderAttr);
    renderer.FillRect({ static_cast<int16_t>(origin.x + 1), static_cast<int16_t>(origin.y + 1) },
        { static_cast<int16_t>(size.x - 2), 1 }, L' ', m_NormalAttributes);

    const Coord textPos{ static_cast<int16_t>(origin.x + 1), static_cast<int16_t>(origin.y + 1) };
    const size_t innerWidth = static_cast<size_t>(std::max<int16_t>(0, size.x - 2));

    if (m_Value.empty() && !IsFocused())
    {
        renderer.DrawString(textPos, std::wstring_view(m_Placeholder).substr(0, innerWidth), MakeAttributes(Color::DarkGray));
        return;
    }

    std::wstring_view view(m_Value);
    if (view.size() > innerWidth)
        view = view.substr(view.size() - innerWidth);

    renderer.DrawString(textPos, view, MakeAttributes(Color::White));

    if (IsFocused() && m_ShowCaret && view.size() < innerWidth)
        renderer.DrawChar({ static_cast<int16_t>(textPos.x + view.size()), textPos.y }, L'_', MakeAttributes(Color::Yellow));
}

void InputBox::SetValue(std::wstring value)
{
    if (value.size() > m_MaxLength)
        value.resize(m_MaxLength);

    m_Value = std::move(value);
}

int32_t InputBox::GetIntValue(int32_t fallback) const noexcept
{
    if (m_Value.empty())
        return fallback;

    int32_t result = 0;
    for (wchar_t ch : m_Value)
    {
        if (ch < L'0' || ch > L'9')
            return fallback;

        result = result * 10 + (ch - L'0');
    }
    return result;
}

bool InputBox::IsCharAllowed(wchar_t ch) const noexcept
{
    if (ch < 32)
        return false;

    if (m_Mode == InputMode::Numeric)
        return ch >= L'0' && ch <= L'9';

    return true;
}