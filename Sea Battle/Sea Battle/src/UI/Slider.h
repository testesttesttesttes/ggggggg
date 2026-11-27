#pragma once
#include "Widget.h"

class Slider final : public Widget
{
private:
    int32_t m_TrackWidth = 10;
    int32_t m_Min = 0;
    int32_t m_Max = 100;
    int32_t m_Step = 1;
    int32_t m_Value = 0;
    bool m_ShowValue = true;

public:
    Slider(Coord position, int32_t trackWidth, int32_t minVal, int32_t maxVal, int32_t initialVal, int32_t step = 1);

    virtual void HandleEvent(const Event& event) override;
    virtual void OnClickAt(Coord point) override;
    virtual void Render(ConsoleRenderer& renderer) const override;

    void SetValueFromScreenX(int16_t screenX) noexcept;
    void SetValue(int32_t value) noexcept;
    void SetStep(int32_t step) noexcept { m_Step = std::max(1, step); }

    [[nodiscard]]
    int32_t GetValue() const noexcept { return m_Value; }
};