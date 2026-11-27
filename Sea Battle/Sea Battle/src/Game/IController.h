#pragma once
#include "BattleField.h"

class IController
{
private:
    std::wstring m_Name;

protected:
    explicit IController(std::wstring name)
        : m_Name(std::move(name))
    {
    }

public:
    virtual ~IController() = default;

    virtual void Reset() = 0;
    virtual void Update(float deltaTime) = 0;

    [[nodiscard]]
    virtual std::optional<Coord> RequestShot(const BattleField& enemyField) = 0;

    virtual void NotifyShotResult(Coord target, ShotResult result) = 0;

    void SetName(std::wstring name) { m_Name = std::move(name); }

    [[nodiscard]]
    const std::wstring& GetName() const noexcept { return m_Name; }
};