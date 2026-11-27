#pragma once
#include "../Game/Ship.h"

enum class CellState : uint8_t
{
    Empty,
    Ship,
    Miss,
    Hit,
    Sunk
};

enum class ShotResult : uint8_t
{
    Invalid,
    AlreadyShot,
    Miss,
    Hit,
    Sunk
};

struct ShotLogEntry
{
    int32_t turnNumber = 0;
    std::wstring shooterName;
    Coord target;
    ShotResult result = ShotResult::Invalid;
    int16_t sunkShipLength = 0;
};

class BattleField final
{
public:
    static constexpr int16_t GridSize = 10;

private:
    std::array<std::array<CellState, GridSize>, GridSize> m_Grid{};
    std::vector<Ship> m_Ships;
    std::vector<ShotLogEntry> m_ShotLog;

public:
    BattleField();

    void Reset();

    [[nodiscard]]
    bool CanPlaceShip(Coord bow, int16_t length, ShipOrientation orientation) const noexcept;
    bool PlaceShip(Coord bow, int16_t length, ShipOrientation orientation);
    bool RemoveShipAt(Coord cell, Ship& outRemovedShip);

    bool AutoPlaceFleet(uint32_t seed = 0);

    ShotResult ReceiveShot(Coord target, std::wstring_view shooterName, int32_t turnNumber);

    [[nodiscard]]
    std::optional<Coord> CalculateBestTarget() const;

    void SetCellStateManual(Coord pos, CellState state) noexcept;

    [[nodiscard]]
    CellState GetCellState(Coord pos) const noexcept;

    [[nodiscard]]
    bool IsAllShipsSunk() const noexcept;

    [[nodiscard]]
    size_t GetRemainingShipsCount() const noexcept;

    [[nodiscard]]
    size_t GetPlacedShipsCount() const noexcept { return m_Ships.size(); }

    [[nodiscard]]
    const std::vector<Ship>& GetShips() const noexcept { return m_Ships; }

    [[nodiscard]]
    const std::vector<ShotLogEntry>& GetShotLog() const noexcept { return m_ShotLog; }

    [[nodiscard]]
    static bool IsInsideGrid(Coord pos) noexcept;

    [[nodiscard]]
    static std::wstring FormatCoord(Coord pos);

private:
    void MarkShipAsSunk(const Ship& ship);
    [[nodiscard]]
    Ship* FindShipAt(Coord pos) noexcept;
};