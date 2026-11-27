#pragma once
#include "../pch.h"
#include "../Core/Types.h"
#include "../Core/Event.h"
#include "../Graphics/ConsoleRenderer.h"

class Widget
{
private:
    Coord m_Position;
    Coord m_Size;
    bool m_IsVisible = true;
    bool m_IsFocused = false;
    bool m_IsFocusable = true;

protected:
    Widget(Coord position, Coord size, bool isFocusable = true) noexcept
        : m_Position(position)
        , m_Size(size)
        , m_IsFocusable(isFocusable)
    {
    }

    virtual void OnFocusChanged(bool focused) noexcept
    {
        (void)focused;
    }

public:
    virtual ~Widget() = default;

    virtual void HandleEvent(const Event& event)
    {
        (void)event;
    }

    virtual void OnClick()
    {
        if (m_IsFocusable)
            SetFocused(true);
    }

    virtual void OnClickAt(Coord point)
    {
        (void)point;
        OnClick();
    }

    virtual void Update(float deltaTime)
    {
        (void)deltaTime;
    }

    virtual void Render(ConsoleRenderer& renderer) const = 0;

    void SetPosition(Coord position) noexcept { m_Position = position; }
    void SetSize(Coord size) noexcept { m_Size = size; }
    void SetVisible(bool visible) noexcept { m_IsVisible = visible; }
    void SetFocusable(bool focusable) noexcept { m_IsFocusable = focusable; }

    void SetFocused(bool focused) noexcept
    {
        if (!m_IsFocusable && focused)
            return;

        if (m_IsFocused != focused)
        {
            m_IsFocused = focused;
            OnFocusChanged(m_IsFocused);
        }
    }

    [[nodiscard]]
    Coord GetPosition() const noexcept { return m_Position; }

    [[nodiscard]]
    Coord GetSize() const noexcept { return m_Size; }

    [[nodiscard]]
    bool IsVisible() const noexcept { return m_IsVisible; }

    [[nodiscard]]
    bool IsFocused() const noexcept { return m_IsFocused; }

    [[nodiscard]]
    bool IsFocusable() const noexcept { return m_IsFocusable; }

    [[nodiscard]]
    bool Contains(Coord point) const noexcept
    {
        return point.x >= m_Position.x && point.x < (m_Position.x + m_Size.x) &&
            point.y >= m_Position.y && point.y < (m_Position.y + m_Size.y);
    }
};