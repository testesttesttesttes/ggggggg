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

    bool m_IsGradientEnabled = false;
    std::vector<Color> m_GradientPalette;
    float m_GradientSpeed = 3.0f;
    float m_GradientPhase = 0.0f;
public:
    Label(Coord position, std::wstring text, uint16_t attributes = MakeAttributes(Color::White),
        TextOrientation orientation = TextOrientation::Horizontal);

    virtual void Update(float deltaTime) override;
    virtual void Render(ConsoleRenderer& renderer) const override;

    void SetText(std::wstring text);
    void SetAttributes(uint16_t attributes) noexcept { m_Attributes = attributes; }
    void SetOrientation(TextOrientation orientation) noexcept;

    void SetGradient(std::vector<Color> palette, float speed = 3.0f, bool enabled = true);
    void SetGradientEnabled(bool enabled) noexcept { m_IsGradientEnabled = enabled; }

    [[nodiscard]]
    const std::wstring& GetText() const noexcept { return m_Text; }

    [[nodiscard]]
    bool IsGradientEnabled() const noexcept { return m_IsGradientEnabled; }

private:
    void RecalculateSize() noexcept;
};