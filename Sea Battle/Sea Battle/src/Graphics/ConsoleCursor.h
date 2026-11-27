#pragma once
#include "../Core/Types.h"
#include "../Core/Event.h"
#include "../Graphics/ConsoleRenderer.h"

class ConsoleCursor final
{
private:
    Coord m_Position;
    Coord m_Step{ 1, 1 };
    bool m_IsVisible = true;

public:
    ConsoleCursor() = default;
    explicit ConsoleCursor(Coord startPos, Coord step = { 1, 1 }) noexcept;

    void Move(int16_t dx, int16_t dy) noexcept;
    void MoveByStep(int16_t stepX, int16_t stepY) noexcept;
    void Render(ConsoleRenderer& renderer) const noexcept;

    void SetPosition(Coord pos) noexcept { m_Position = pos; }
    void SetStep(Coord step) noexcept { m_Step = step; }
    void SetVisible(bool visible) noexcept { m_IsVisible = visible; }

    [[nodiscard]]
    Coord GetPosition() const noexcept { return m_Position; }

    [[nodiscard]]
    Coord GetStep() const noexcept { return m_Step; }

    [[nodiscard]]
    bool IsVisible() const noexcept { return m_IsVisible; }
};