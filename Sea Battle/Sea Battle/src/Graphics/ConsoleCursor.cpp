#include "ConsoleCursor.h"


ConsoleCursor::ConsoleCursor(Coord startPos, Coord step) noexcept
    : m_Position(startPos)
    , m_Step(step)
{
}

void ConsoleCursor::Move(int16_t dx, int16_t dy) noexcept
{
    m_Position.x = static_cast<int16_t>(m_Position.x + dx);
    m_Position.y = static_cast<int16_t>(m_Position.y + dy);
}

void ConsoleCursor::MoveByStep(int16_t stepX, int16_t stepY) noexcept
{
    Move(static_cast<int16_t>(stepX * m_Step.x), static_cast<int16_t>(stepY * m_Step.y));
}

void ConsoleCursor::Render(ConsoleRenderer& renderer) const noexcept
{
    if (!m_IsVisible)
        return;

    renderer.HighlightCursorCell(m_Position);
}