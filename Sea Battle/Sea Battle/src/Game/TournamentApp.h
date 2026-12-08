#pragma once

#include "../Core/Application.h"
#include "GameConfig.h"
#include "../Graphics/ConsoleCursor.h"
#include "../UI/Field.h"
#include "../UI/InputBox.h"
#include "../UI/Button.h"
#include "../UI/Label.h"
#include "BattleField.h"

enum class TournamentPhase : uint8_t
{
    EnterPlayer1Name,
    EnterPlayer2Name,
    MatchBoard
};

struct FleetStatusItem
{
    int16_t length = 1;
    bool isDestroyed = false;
};

enum class ShotAnimType : uint8_t
{
    Miss,
    Hit,
    Sunk
};

struct HitAnimation
{
    bool isLeftField = true;
    Coord gridPos;
    ShotAnimType type = ShotAnimType::Miss;
    float elapsed = 0.0f;
    float duration = 0.28f;
};

struct BoardSnapshot
{
    std::array<std::array<CellState, BattleField::GridSize>, BattleField::GridSize> leftGrid{};
    std::array<std::array<CellState, BattleField::GridSize>, BattleField::GridSize> rightGrid{};
};

class TournamentApp final : public Application
{
private:
    static constexpr size_t TotalFleetShips = 10;
    static constexpr int16_t CellDisplayWidth = 2;

    GameConfig m_Config;
    TournamentPhase m_Phase = TournamentPhase::EnterPlayer1Name;

    std::wstring m_Player1Name;
    std::wstring m_Player2Name;

    BattleField m_LeftFieldModel;
    BattleField m_RightFieldModel;

    std::vector<FleetStatusItem> m_LeftFleetStatus;
    std::vector<FleetStatusItem> m_RightFleetStatus;

    ConsoleCursor m_Cursor;
    Widget* m_FocusedWidget = nullptr;

    std::unique_ptr<InputBox> m_NameInputBox;
    std::unique_ptr<Button> m_BtnConfirmName;

    std::unique_ptr<Field> m_LeftGridWidget;
    std::unique_ptr<Field> m_RightGridWidget;

    std::vector<HitAnimation> m_ActiveAnimations;
    std::vector<BoardSnapshot> m_UndoHistory;

public:
    explicit TournamentApp(GameConfig config = {});

    void SetShotAnimationsEnabled(bool enabled) noexcept { m_Config.enableShotAnimations = enabled; }
    void SetCursorVisible(bool visible) noexcept;
    void SetAutoMarkAroundSunk(bool enabled) noexcept { m_Config.autoMarkAroundSunk = enabled; }
    void SetSingleFieldMode(bool singleField) noexcept;

protected:
    virtual bool OnInit() override;
    virtual void OnEvent(const Event& event) override;
    virtual void OnUpdate(float deltaTime) override;
    virtual void OnRender(ConsoleRenderer& renderer) override;

private:
    void InitNameInputWidgets();
    void InitBoardWidgets();
    void UpdateLayout();
    void InitDefaultFleets();

    void ConfirmCurrentName();
    void HandleCursorMovement(KeyCode pressedCode) noexcept;
    void HandleBoardClick();
    void HandleBoardMarkKey(KeyCode code);

    void PromoteShipToSunk(BattleField& model, Coord origin) noexcept;
    void RecalculateAndSortFleet(const BattleField& model, std::vector<FleetStatusItem>& fleetStatus);

    void TriggerHitAnimation(bool isLeftField, Coord gridPos, ShotAnimType type);
    void UpdateAnimations(float deltaTime);

    void SyncBoardWidgets();
    void RenderFieldModel(const BattleField& model, Field& widget) const;
    void RenderHitAnimations();
    void RenderGridCoordinates(ConsoleRenderer& renderer, Coord gridOrigin, std::optional<Coord> hoveredCell) const;
    void RenderVerticalFleetList(ConsoleRenderer& renderer, Coord gridOrigin, const std::vector<FleetStatusItem>& fleetStatus) const;

    void PushUndoState();
    void UndoLastAction();
    void RestoreFieldFromSnapshot(BattleField& model, const std::array<std::array<CellState, BattleField::GridSize>, BattleField::GridSize>& gridData);

    [[nodiscard]]
    std::optional<Coord> ScreenToGridCoord(const Field& fieldWidget, Coord screenPos) const noexcept;

    [[nodiscard]]
    bool IsMoveKey(KeyCode code) const noexcept;

    [[nodiscard]]
    static bool IsKeyPressedAsync(KeyCode code) noexcept;
};