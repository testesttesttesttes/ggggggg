#include "BotController.h"

BotController::BotController(int32_t difficulty, std::wstring name)
    : IController(std::move(name))
    , m_Difficulty(difficulty)
    , m_Rng(std::random_device{}())
{
}

void BotController::Reset()
{
    m_ThinkTimer = 0.0f;
    m_CurrentHits.clear();
    m_TargetQueue.clear();
}

void BotController::Update(float deltaTime)
{
    m_ThinkTimer += deltaTime;
}

std::optional<Coord> BotController::RequestShot(const BattleField& enemyField)
{
    if (m_ThinkTimer < m_ThinkDelay)
        return std::nullopt;

    m_ThinkTimer = 0.0f;

    while (!m_TargetQueue.empty())
    {
        const Coord candidate = m_TargetQueue.front();
        m_TargetQueue.pop_front();

        if (IsCellAvailable(enemyField, candidate))
            return candidate;
    }

    return PickRandomAvailableCell(enemyField);
}

void BotController::NotifyShotResult(Coord target, ShotResult result)
{
    if (result == ShotResult::Sunk)
    {
        m_CurrentHits.clear();
        m_TargetQueue.clear();
        return;
    }

    if (result == ShotResult::Hit && m_Difficulty >= 2)
    {
        m_CurrentHits.push_back(target);
        EnqueueAdjacentTargets(target);

        if (m_Difficulty >= 3 && m_CurrentHits.size() >= 2)
            FilterDirectionalTargets();
    }
}

void BotController::SetDifficulty(int32_t difficulty) noexcept
{
    m_Difficulty = std::clamp(difficulty, 1, 5);
}

void BotController::EnqueueAdjacentTargets(Coord hit)
{
    static constexpr std::array<Coord, 4> Offsets = {
        Coord{ 0, -1 }, Coord{ 0, 1 }, Coord{ -1, 0 }, Coord{ 1, 0 }
    };

    for (Coord offset : Offsets)
    {
        const Coord next{ static_cast<int16_t>(hit.x + offset.x), static_cast<int16_t>(hit.y + offset.y) };
        if (BattleField::IsInsideGrid(next))
            m_TargetQueue.push_back(next);
    }
}

void BotController::FilterDirectionalTargets()
{
    const bool isHorizontal = m_CurrentHits[0].y == m_CurrentHits[1].y;
    const Coord anchor = m_CurrentHits[0];

    std::deque<Coord> filtered;
    for (Coord pos : m_TargetQueue)
    {
        if (isHorizontal && pos.y == anchor.y)
            filtered.push_back(pos);
        else if (!isHorizontal && pos.x == anchor.x)
            filtered.push_back(pos);
    }

    m_TargetQueue = std::move(filtered);
}

Coord BotController::PickRandomAvailableCell(const BattleField& enemyField)
{
    std::vector<Coord> parityCells;
    std::vector<Coord> allAvailable;

    for (int16_t y = 0; y < BattleField::GridSize; ++y)
    {
        for (int16_t x = 0; x < BattleField::GridSize; ++x)
        {
            const Coord pos{ x, y };
            if (!IsCellAvailable(enemyField, pos))
                continue;

            allAvailable.push_back(pos);
            if (m_Difficulty >= 4 && ((x + y) % 2 == 0))
                parityCells.push_back(pos);
        }
    }

    const auto& pool = !parityCells.empty() ? parityCells : allAvailable;
    if (pool.empty())
        return Coord{ 0, 0 };

    std::uniform_int_distribution<size_t> dist(0, pool.size() - 1);
    return pool[dist(m_Rng)];
}

bool BotController::IsCellAvailable(const BattleField& enemyField, Coord pos) noexcept
{
    const CellState state = enemyField.GetCellState(pos);
    return state == CellState::Empty || state == CellState::Ship;
}