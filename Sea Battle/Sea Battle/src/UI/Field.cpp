#include "Field.h"

Field::Field(Coord position, Coord size, uint16_t defaultAttributes, bool hasBorder)
    : Widget(position, size, false)
    , m_DefaultAttributes(defaultAttributes)
    , m_HasBorder(hasBorder)
    , m_BorderAttributes(MakeAttributes(Color::Cyan))
{
    const size_t total = static_cast<size_t>(size.x) * static_cast<size_t>(size.y);
    m_Cells.resize(total);
    Clear(L' ', m_DefaultAttributes);
}

void Field::Render(ConsoleRenderer& renderer) const
{
    if (!IsVisible())
        return;

    const Coord origin = GetPosition();
    const Coord size = GetSize();

    if (m_HasBorder)
        renderer.DrawRect({ static_cast<int16_t>(origin.x - 1), static_cast<int16_t>(origin.y - 1) },
            { static_cast<int16_t>(size.x + 2), static_cast<int16_t>(size.y + 2) },
            m_BorderAttributes);

    for (int16_t y = 0; y < size.y; ++y)
    {
        for (int16_t x = 0; x < size.x; ++x)
        {
            const CHAR_INFO& cell = m_Cells[static_cast<size_t>(y) * size.x + x];
            renderer.DrawChar({ static_cast<int16_t>(origin.x + x), static_cast<int16_t>(origin.y + y) },
                cell.Char.UnicodeChar,
                cell.Attributes);
        }
    }
}

void Field::Clear(wchar_t fillChar)
{
    Clear(fillChar, m_DefaultAttributes);
}

void Field::Clear(wchar_t fillChar, uint16_t attributes)
{
    CHAR_INFO cell{};
    cell.Char.UnicodeChar = fillChar;
    cell.Attributes = attributes;
    std::fill(m_Cells.begin(), m_Cells.end(), cell);
}

void Field::SetCell(Coord localPos, wchar_t ch, uint16_t attributes) noexcept
{
    if (!IsValidLocal(localPos))
        return;

    const size_t index = static_cast<size_t>(localPos.y) * GetSize().x + localPos.x;
    m_Cells[index].Char.UnicodeChar = ch;
    m_Cells[index].Attributes = attributes;
}

void Field::SetString(Coord localPos, std::wstring_view text, uint16_t attributes) noexcept
{
    for (size_t i = 0; i < text.size(); ++i)
        SetCell({ static_cast<int16_t>(localPos.x + i), localPos.y }, text[i], attributes);
}

void Field::SetBorder(bool hasBorder, uint16_t borderAttributes) noexcept
{
    m_HasBorder = hasBorder;
    m_BorderAttributes = borderAttributes;
}

CHAR_INFO Field::GetCell(Coord localPos) const noexcept
{
    if (!IsValidLocal(localPos))
        return CHAR_INFO{};

    const size_t index = static_cast<size_t>(localPos.y) * GetSize().x + localPos.x;
    return m_Cells[index];
}

bool Field::IsValidLocal(Coord localPos) const noexcept
{
    const Coord size = GetSize();
    return localPos.x >= 0 && localPos.x < size.x && localPos.y >= 0 && localPos.y < size.y;
}