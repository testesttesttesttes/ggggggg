#pragma once
#include "Widget.h"

class Field final : public Widget
{
private:
    std::vector<CHAR_INFO> m_Cells;
    uint16_t m_DefaultAttributes = 0;
    bool m_HasBorder = false;
    uint16_t m_BorderAttributes = 0;

public:
    Field(Coord position, Coord size, uint16_t defaultAttributes = MakeAttributes(Color::Gray), bool hasBorder = false);

    virtual void Render(ConsoleRenderer& renderer) const override;

    void Clear(wchar_t fillChar = L' ');
    void Clear(wchar_t fillChar, uint16_t attributes);

    void SetCell(Coord localPos, wchar_t ch, uint16_t attributes) noexcept;
    void SetString(Coord localPos, std::wstring_view text, uint16_t attributes) noexcept;
    void SetBorder(bool hasBorder, uint16_t borderAttributes = MakeAttributes(Color::Cyan)) noexcept;

    [[nodiscard]]
    CHAR_INFO GetCell(Coord localPos) const noexcept;

private:
    [[nodiscard]]
    bool IsValidLocal(Coord localPos) const noexcept;
};