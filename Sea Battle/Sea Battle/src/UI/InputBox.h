#pragma once
#include "Widget.h"

enum class InputMode : uint8_t
{
    Text,
    Numeric
};

class InputBox final : public Widget
{
private:
    std::wstring m_Value;
    std::wstring m_Placeholder;
    size_t m_MaxLength = 16;
    InputMode m_Mode = InputMode::Text;
    uint16_t m_NormalAttributes = 0;
    uint16_t m_FocusedAttributes = 0;
    float m_BlinkTimer = 0.0f;
    bool m_ShowCaret = true;

public:
    InputBox(Coord position, int16_t width, InputMode mode = InputMode::Text, size_t maxLength = 16);

    virtual void HandleEvent(const Event& event) override;
    virtual void Update(float deltaTime) override;
    virtual void Render(ConsoleRenderer& renderer) const override;

    void SetValue(std::wstring value);
    void SetPlaceholder(std::wstring placeholder) { m_Placeholder = std::move(placeholder); }
    void SetMaxLength(size_t maxLength) noexcept { m_MaxLength = maxLength; }

    [[nodiscard]]
    const std::wstring& GetValue() const noexcept { return m_Value; }

    [[nodiscard]]
    int32_t GetIntValue(int32_t fallback = 0) const noexcept;

private:
    [[nodiscard]]
    bool IsCharAllowed(wchar_t ch) const noexcept;
};