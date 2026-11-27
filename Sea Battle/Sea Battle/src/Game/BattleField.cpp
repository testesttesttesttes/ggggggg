#include "BattleField.h"

BattleField::BattleField()
{
    Reset();
}

void BattleField::Reset()
{
    for (auto& row : m_Grid)
        row.fill(CellState::Empty);

    m_Ships.clear();
    m_ShotLog.clear();
}

bool BattleField::CanPlaceShip(Coord bow, int16_t length, ShipOrientation orientation) const noexcept
{
    if (length < 1 || length > 4)
        return false;

    for (int16_t i = 0; i < length; ++i)
    {
        const int16_t cx = static_cast<int16_t>(bow.x + (orientation == ShipOrientation::Horizontal ? i : 0));
        const int16_t cy = static_cast<int16_t>(bow.y + (orientation == ShipOrientation::Vertical ? i : 0));

        if (!IsInsideGrid({ cx, cy }))
            return false;

        for (int16_t dy = -1; dy <= 1; ++dy)
        {
            for (int16_t dx = -1; dx <= 1; ++dx)
            {
                const Coord check{ static_cast<int16_t>(cx + dx), static_cast<int16_t>(cy + dy) };
                if (IsInsideGrid(check) && m_Grid[check.y][check.x] != CellState::Empty)
                    return false;
            }
        }
    }

    return true;
}

bool BattleField::PlaceShip(Coord bow, int16_t length, ShipOrientation orientation)
{
    if (!CanPlaceShip(bow, length, orientation))
        return false;

    Ship ship;
    ship.length = length;
    ship.bow = bow;
    ship.orientation = orientation;
    ship.hits = 0;

    for (int16_t i = 0; i < length; ++i)
    {
        const int16_t cx = static_cast<int16_t>(bow.x + (orientation == ShipOrientation::Horizontal ? i : 0));
        const int16_t cy = static_cast<int16_t>(bow.y + (orientation == ShipOrientation::Vertical ? i : 0));
        m_Grid[cy][cx] = CellState::Ship;
    }

    m_Ships.push_back(ship);
    return true;
}

bool BattleField::RemoveShipAt(Coord cell, Ship& outRemovedShip)
{
    if (!IsInsideGrid(cell))
        return false;

    for (size_t idx = 0; idx < m_Ships.size(); ++idx)
    {
        const Ship& ship = m_Ships[idx];
        for (int16_t i = 0; i < ship.length; ++i)
        {
            const int16_t cx = static_cast<int16_t>(ship.bow.x + (ship.orientation == ShipOrientation::Horizontal ? i : 0));
            const int16_t cy = static_cast<int16_t>(ship.bow.y + (ship.orientation == ShipOrientation::Vertical ? i : 0));

            if (cx == cell.x && cy == cell.y)
            {
                outRemovedShip = ship;
                for (int16_t k = 0; k < ship.length; ++k)
                {
                    const int16_t rx = static_cast<int16_t>(ship.bow.x + (ship.orientation == ShipOrientation::Horizontal ? k : 0));
                    const int16_t ry = static_cast<int16_t>(ship.bow.y + (ship.orientation == ShipOrientation::Vertical ? k : 0));
                    m_Grid[ry][rx] = CellState::Empty;
                }
                m_Ships.erase(m_Ships.begin() + static_cast<ptrdiff_t>(idx));
                return true;
            }
        }
    }

    return false;
}

bool BattleField::AutoPlaceFleet(uint32_t seed)
{
    static constexpr std::array<int16_t, 10> FleetSizes = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };

    std::mt19937 rng(seed == 0 ? std::random_device{}() : seed);
    std::uniform_int_distribution<int16_t> coordDist(0, GridSize - 1);
    std::uniform_int_distribution<int> orientDist(0, 1);

    for (int attempt = 0; attempt < 100; ++attempt)
    {
        Reset();
        bool allPlaced = true;

        for (int16_t shipLen : FleetSizes)
        {
            bool placed = false;
            for (int tries = 0; tries < 200; ++tries)
            {
                const Coord bow{ coordDist(rng), coordDist(rng) };
                const ShipOrientation orient = orientDist(rng) == 0 ? ShipOrientation::Horizontal : ShipOrientation::Vertical;

                if (PlaceShip(bow, shipLen, orient))
                {
                    placed = true;
                    break;
                }
            }

            if (!placed)
            {
                allPlaced = false;
                break;
            }
        }

        if (allPlaced)
            return true;
    }

    return false;
}

ShotResult BattleField::ReceiveShot(Coord target, std::wstring_view shooterName, int32_t turnNumber)
{
    if (!IsInsideGrid(target))
        return ShotResult::Invalid;

    CellState& cell = m_Grid[target.y][target.x];
    if (cell == CellState::Miss || cell == CellState::Hit || cell == CellState::Sunk)
        return ShotResult::AlreadyShot;

    ShotLogEntry logEntry;
    logEntry.turnNumber = turnNumber;
    logEntry.shooterName = std::wstring(shooterName);
    logEntry.target = target;

    if (cell == CellState::Empty)
    {
        cell = CellState::Miss;
        logEntry.result = ShotResult::Miss;
        m_ShotLog.push_back(std::move(logEntry));
        return ShotResult::Miss;
    }

    cell = CellState::Hit;
    Ship* hitShip = FindShipAt(target);
    if (hitShip != nullptr)
    {
        ++hitShip->hits;
        if (hitShip->IsSunk())
        {
            MarkShipAsSunk(*hitShip);
            logEntry.result = ShotResult::Sunk;
            logEntry.sunkShipLength = hitShip->length;
            m_ShotLog.push_back(std::move(logEntry));
            return ShotResult::Sunk;
        }
    }

    logEntry.result = ShotResult::Hit;
    m_ShotLog.push_back(std::move(logEntry));
    return ShotResult::Hit;
}

std::optional<Coord> BattleField::CalculateBestTarget() const
{
    std::array<std::array<int32_t, GridSize>, GridSize> heatMap{};
    std::vector<int16_t> aliveLengths;

    for (const Ship& ship : m_Ships)
    {
        if (!ship.IsSunk())
            aliveLengths.push_back(ship.length);
    }

    if (aliveLengths.empty())
        return std::nullopt;

    auto isBlocked = [this](Coord c) noexcept -> bool
        {
            const CellState st = m_Grid[c.y][c.x];
            if (st == CellState::Miss || st == CellState::Sunk)
                return true;

            for (int16_t dy = -1; dy <= 1; ++dy)
            {
                for (int16_t dx = -1; dx <= 1; ++dx)
                {
                    const Coord adj{ static_cast<int16_t>(c.x + dx), static_cast<int16_t>(c.y + dy) };
                    if (IsInsideGrid(adj) && m_Grid[adj.y][adj.x] == CellState::Sunk)
                        return true;
                }
            }
            return false;
        };

    for (int16_t length : aliveLengths)
    {
        for (int16_t orientIdx = 0; orientIdx < 2; ++orientIdx)
        {
            const ShipOrientation orient = (orientIdx == 0) ? ShipOrientation::Horizontal : ShipOrientation::Vertical;

            for (int16_t y = 0; y < GridSize; ++y)
            {
                for (int16_t x = 0; x < GridSize; ++x)
                {
                    bool valid = true;
                    int32_t hitOverlapCount = 0;

                    for (int16_t i = 0; i < length; ++i)
                    {
                        const int16_t cx = static_cast<int16_t>(x + (orient == ShipOrientation::Horizontal ? i : 0));
                        const int16_t cy = static_cast<int16_t>(y + (orient == ShipOrientation::Vertical ? i : 0));

                        if (!IsInsideGrid({ cx, cy }) || isBlocked({ cx, cy }))
                        {
                            valid = false;
                            break;
                        }

                        if (m_Grid[cy][cx] == CellState::Hit)
                            ++hitOverlapCount;
                    }

                    if (!valid)
                        continue;

                    const int32_t weight = 1 + hitOverlapCount * 50;
                    for (int16_t i = 0; i < length; ++i)
                    {
                        const int16_t cx = static_cast<int16_t>(x + (orient == ShipOrientation::Horizontal ? i : 0));
                        const int16_t cy = static_cast<int16_t>(y + (orient == ShipOrientation::Vertical ? i : 0));
                        heatMap[cy][cx] += weight;
                    }
                }
            }
        }
    }

    int32_t bestScore = -1;
    std::optional<Coord> bestCell;

    for (int16_t y = 0; y < GridSize; ++y)
    {
        for (int16_t x = 0; x < GridSize; ++x)
        {
            const CellState st = m_Grid[y][x];
            if (st != CellState::Empty && st != CellState::Ship)
                continue;

            if (heatMap[y][x] > bestScore)
            {
                bestScore = heatMap[y][x];
                bestCell = Coord{ x, y };
            }
        }
    }

    return bestCell;
}

void BattleField::SetCellStateManual(Coord pos, CellState state) noexcept
{
    if (!IsInsideGrid(pos))
        return;

    m_Grid[pos.y][pos.x] = state;
}

CellState BattleField::GetCellState(Coord pos) const noexcept
{
    if (!IsInsideGrid(pos))
        return CellState::Empty;

    return m_Grid[pos.y][pos.x];
}

bool BattleField::IsAllShipsSunk() const noexcept
{
    for (const Ship& ship : m_Ships)
    {
        if (!ship.IsSunk())
            return false;
    }
    return !m_Ships.empty();
}

size_t BattleField::GetRemainingShipsCount() const noexcept
{
    size_t count = 0;
    for (const Ship& ship : m_Ships)
    {
        if (!ship.IsSunk())
            ++count;
    }
    return count;
}

bool BattleField::IsInsideGrid(Coord pos) noexcept
{
    return pos.x >= 0 && pos.x < GridSize && pos.y >= 0 && pos.y < GridSize;
}

std::wstring BattleField::FormatCoord(Coord pos)
{
    static constexpr wchar_t ColLetters[] = L"АБВГДЕЖЗИК";
    if (!IsInsideGrid(pos))
        return L"--";

    return std::wstring(1, ColLetters[pos.x]) + std::to_wstring(pos.y + 1);
}


void BattleField::MarkShipAsSunk(const Ship& ship)
{
    for (int16_t i = 0; i < ship.length; ++i)
    {
        const int16_t cx = static_cast<int16_t>(ship.bow.x + (ship.orientation == ShipOrientation::Horizontal ? i : 0));
        const int16_t cy = static_cast<int16_t>(ship.bow.y + (ship.orientation == ShipOrientation::Vertical ? i : 0));
        m_Grid[cy][cx] = CellState::Sunk;

        for (int16_t dy = -1; dy <= 1; ++dy)
        {
            for (int16_t dx = -1; dx <= 1; ++dx)
            {
                const Coord around{ static_cast<int16_t>(cx + dx), static_cast<int16_t>(cy + dy) };
                if (IsInsideGrid(around) && m_Grid[around.y][around.x] == CellState::Empty)
                    m_Grid[around.y][around.x] = CellState::Miss;
            }
        }
    }
}

Ship* BattleField::FindShipAt(Coord pos) noexcept
{
    for (Ship& ship : m_Ships)
    {
        for (int16_t i = 0; i < ship.length; ++i)
        {
            const int16_t cx = static_cast<int16_t>(ship.bow.x + (ship.orientation == ShipOrientation::Horizontal ? i : 0));
            const int16_t cy = static_cast<int16_t>(ship.bow.y + (ship.orientation == ShipOrientation::Vertical ? i : 0));
            if (cx == pos.x && cy == pos.y)
                return &ship;
        }
    }
    return nullptr;
}