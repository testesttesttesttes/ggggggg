#include "ProgressBar.h"

ProgressBar::ProgressBar(Coord position, int16_t width, bool showPercentage)
    : Widget(position, { width, 1 }, false)
    , m_FillAttributes(MakeAttributes(Color::Green))
    , m_EmptyAttributes(MakeAttributes(Color::DarkGray))
    , m_BorderAttributes(MakeAttributes(Color::Gray))
    , m_ShowPercentage(showPercentage)
{
}

void ProgressBar::Render(ConsoleRenderer& renderer) const
{
    if (!IsVisible())
        return;

    const Coord origin = GetPosition();
    const int16_t totalWidth = GetSize().x;
    if (totalWidth < 4)
        return;

    std::wstring percentText;
    if (m_ShowPercentage)
    {
        const int32_t percent = static_cast<int32_t>(std::round(m_Progress * 100.0f));
        percentText = L" " + std::to_wstring(percent) + L"%";
    }

    const int16_t barWidth = static_cast<int16_t>(totalWidth - 2 - static_cast<int16_t>(percentText.size()));
    if (barWidth <= 0)
        return;

    const int16_t filledCount = static_cast<int16_t>(std::round(static_cast<float>(barWidth) * m_Progress));

    renderer.DrawChar(origin, L'[', m_BorderAttributes);

    for (int16_t i = 0; i < barWidth; ++i)
    {
        const Coord cellPos{ static_cast<int16_t>(origin.x + 1 + i), origin.y };
        if (i < filledCount)
            renderer.DrawChar(cellPos, L'█', m_FillAttributes);
        else
            renderer.DrawChar(cellPos, L'░', m_EmptyAttributes);
    }

    renderer.DrawChar({ static_cast<int16_t>(origin.x + 1 + barWidth), origin.y }, L']', m_BorderAttributes);

    if (m_ShowPercentage)
        renderer.DrawString({ static_cast<int16_t>(origin.x + 2 + barWidth), origin.y }, percentText, MakeAttributes(Color::White));
}

void ProgressBar::SetProgress(float progress) noexcept
{
    if (progress < 0.0f)
        m_Progress = 0.0f;
    else if (progress > 1.0f)
        m_Progress = 1.0f;
    else
        m_Progress = progress;
}