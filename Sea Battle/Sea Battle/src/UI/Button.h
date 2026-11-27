#pragma once
#include "Widget.h"

class Button final : public Widget
{
private:
    std::wstring m_Caption;
    std::function<void()> m_OnClick;
    float m_ClickFeedbackTimer = 0.0f;

public:
    Button(Coord position, Coord size, std::wstring caption, std::function<void()> onClick = nullptr);

    virtual void HandleEvent(const Event& event) override;
    virtual void OnClick() override;
    virtual void Update(float deltaTime) override;
    virtual void Render(ConsoleRenderer& renderer) const override;

    void SetCaption(std::wstring caption) { m_Caption = std::move(caption); }
    void SetOnClick(std::function<void()> onClick) { m_OnClick = std::move(onClick); }
};