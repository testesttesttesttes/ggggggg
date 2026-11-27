#include "IController.h"

class BotController final : public IController
{
private:
    int32_t m_Difficulty = 3;
    float m_ThinkDelay = 0.45f;
    float m_ThinkTimer = 0.0f;

    std::mt19937 m_Rng;
    std::vector<Coord> m_CurrentHits;
    std::deque<Coord> m_TargetQueue;

public:
    explicit BotController(int32_t difficulty = 3, std::wstring name = L"Admiral AI");

    virtual void Reset() override;
    virtual void Update(float deltaTime) override;

    [[nodiscard]]
    virtual std::optional<Coord> RequestShot(const BattleField& enemyField) override;

    virtual void NotifyShotResult(Coord target, ShotResult result) override;

    void SetDifficulty(int32_t difficulty) noexcept;

private:
    void EnqueueAdjacentTargets(Coord hit);
    void FilterDirectionalTargets();

    [[nodiscard]]
    Coord PickRandomAvailableCell(const BattleField& enemyField);

    [[nodiscard]]
    static bool IsCellAvailable(const BattleField& enemyField, Coord pos) noexcept;
};