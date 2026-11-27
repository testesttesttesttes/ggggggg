#include "PlayerController.h"

PlayerController::PlayerController(std::wstring name)
    : IController(std::move(name))
{
}

void PlayerController::Reset()
{
    m_PendingShot.reset();
}

void PlayerController::Update(float deltaTime)
{
    (void)deltaTime;
}

std::optional<Coord> PlayerController::RequestShot(const BattleField& enemyField)
{
    (void)enemyField;
    std::optional<Coord> shot = m_PendingShot;
    m_PendingShot.reset();
    return shot;
}

void PlayerController::NotifyShotResult(Coord target, ShotResult result)
{
    (void)target;
    (void)result;
}

void PlayerController::SubmitTarget(Coord target) noexcept
{
    m_PendingShot = target;
}