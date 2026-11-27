#pragma once
#include "Widget.h"

class ProgressBar final : public Widget
{
private:
    float m_Progress = 0.0f;
    uint16_t m_FillAttributes = 0;
    uint16_t m_EmptyAttributes = 0;
    uint16_t m_BorderAttributes = 0;
    bool m_ShowPercentage = true;

public:
    ProgressBar(Coord position, int16_t width, bool showPercentage = true);

    virtual void Render(ConsoleRenderer& renderer) const override;

    void SetProgress(float progress) noexcept;
    void SetShowPercentage(bool show) noexcept { m_ShowPercentage = show; }
    void SetFillAttributes(uint16_t attributes) noexcept { m_FillAttributes = attributes; }

    [[nodiscard]]
    float GetProgress() const noexcept { return m_Progress; }
};