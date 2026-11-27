#include "IController.h"

class PlayerController final : public IController
{
private:
    std::optional<Coord> m_PendingShot;

public:
    explicit PlayerController(std::wstring name = L"Player");

    virtual void Reset() override;
    virtual void Update(float deltaTime) override;

    [[nodiscard]]
    virtual std::optional<Coord> RequestShot(const BattleField& enemyField) override;

    virtual void NotifyShotResult(Coord target, ShotResult result) override;

    void SubmitTarget(Coord target) noexcept;
};