#pragma once

#include "../Core/Application.h"
#include "../Graphics/ConsoleCursor.h"
#include "../UI/Field.h"
#include "../UI/Label.h"
#include "../UI/InputBox.h"
#include "../UI/Slider.h"
#include "../UI/Button.h"
#include "BattleField.h"
#include "PlayerController.h"
#include "BotController.h"
#include "MatchRecorder.h"
#include "GameConfig.h"

enum class AppScreen : uint8_t
{
    MainMenu,
    Settings,
    ModeSelect,
    Setup,
    PassDevice,
    Battle,
    GameOver,
    ReplaySelect,
    ReplayView
};

enum class GameMode : uint8_t
{
    VsBot,
    HotSeat,
    RemotePlayers
};

enum class PlayerSlot : uint8_t
{
    First = 0,
    Second = 1
};

struct HarborShipSlot
{
    int16_t length = 1;
    bool isPlaced = false;
};

class BattleshipApp final : public Application
{
private:
    static constexpr size_t TotalFleetShips = 10;
    static constexpr int16_t CellDisplayWidth = 2;
    static constexpr int16_t MinConsoleWidth = 90;
    static constexpr int16_t MaxConsoleWidth = 140;
    static constexpr int16_t MinConsoleHeight = 27;
    static constexpr int16_t MaxConsoleHeight = 45;
    static constexpr int32_t MinBotDifficulty = 1;
    static constexpr int32_t MaxBotDifficulty = 5;

    GameConfig m_Config;
    AppScreen m_Screen = AppScreen::MainMenu;
    AppScreen m_NextScreenAfterPass = AppScreen::Setup;
    GameMode m_GameMode = GameMode::VsBot;

    BattleField m_FieldFirst;
    BattleField m_FieldSecond;
    std::array<std::array<CellState, BattleField::GridSize>, BattleField::GridSize> m_RemoteLeftMarks{};

    std::unique_ptr<PlayerController> m_PlayerFirstController;
    std::unique_ptr<PlayerController> m_PlayerSecondController;
    std::unique_ptr<BotController> m_BotController;

    PlayerSlot m_SetupPlayer = PlayerSlot::First;
    PlayerSlot m_ActivePlayer = PlayerSlot::First;
    int32_t m_TurnCounter = 1;
    std::wstring m_PassMessage;

#ifndef NDEBUG
    bool m_DebugRevealEnemy = false;
    bool m_DebugShowBestTarget = false;
#endif

    MatchReplayData m_CurrentReplay;
    std::vector<std::filesystem::path> m_ReplayFiles;
    size_t m_SelectedReplayIndex = 0;
    size_t m_ReplayStepIndex = 0;

    ConsoleCursor m_Cursor;
    Widget* m_FocusedWidget = nullptr;

    std::vector<HarborShipSlot> m_HarborSlots;
    int32_t m_SelectedHarborIndex = -1;
    ShipOrientation m_PlacementOrientation = ShipOrientation::Horizontal;

    // Общие надписи
    std::unique_ptr<Label> m_HeaderLabel;
    std::unique_ptr<Label> m_StatusLabel;
    std::unique_ptr<Label> m_HintLabel;

    // Главное меню
    std::unique_ptr<Button> m_BtnNewGame;
    std::unique_ptr<Button> m_BtnReplays;
    std::unique_ptr<Button> m_BtnSettings;
    std::unique_ptr<Button> m_BtnExit;

    // Настройки
    std::unique_ptr<Slider> m_SliderWidth;
    std::unique_ptr<Slider> m_SliderHeight;
    std::unique_ptr<Slider> m_SliderBotLevel;
    std::unique_ptr<Button> m_BtnToggleRecording;
    std::unique_ptr<Button> m_BtnToggleMouse;
    std::unique_ptr<Button> m_BtnApplySettings;
    std::unique_ptr<Button> m_BtnBackFromSettings;

    // Выбор режима
    std::unique_ptr<Button> m_BtnModeBot;
    std::unique_ptr<Button> m_BtnModeHotSeat;
    std::unique_ptr<Button> m_BtnModeRemotePlayers;
    std::unique_ptr<Button> m_BtnBackFromMode;

    // Расстановка кораблей
    std::unique_ptr<Field> m_SetupGridWidget;
    std::unique_ptr<Field> m_HarborFieldWidget;
    std::unique_ptr<InputBox> m_PlayerNameInput;
    std::unique_ptr<Button> m_BtnAutoPlace;
    std::unique_ptr<Button> m_BtnClearFleet;
    std::unique_ptr<Button> m_BtnConfirmSetup;

    // Сражение
    std::unique_ptr<Field> m_LeftGridWidget;
    std::unique_ptr<Field> m_RightGridWidget;
    std::unique_ptr<Button> m_BtnFinishRemoteMatch;
    std::unique_ptr<Button> m_BtnRetreat;

    // Просмотр реплеев
    std::unique_ptr<Button> m_BtnPrevReplay;
    std::unique_ptr<Button> m_BtnNextReplay;
    std::unique_ptr<Button> m_BtnWatchReplay;
    std::unique_ptr<Button> m_BtnBackFromReplay;

public:
    explicit BattleshipApp(GameConfig config = LoadStartupConfig());

protected:
    virtual bool OnInit() override;
    virtual void OnEvent(const Event& event) override;
    virtual void OnUpdate(float deltaTime) override;
    virtual void OnRender(ConsoleRenderer& renderer) override;

private:
    static GameConfig LoadStartupConfig();

    void InitMenuWidgets();
    void InitSettingsWidgets();
    void InitModeSelectWidgets();
    void InitSetupWidgets();
    void InitBattleWidgets();
    void InitReplayWidgets();
    void UpdateLayout();

    void OpenMainMenu(std::wstring statusText = L"");
    void StartNewMatch(GameMode mode);
    void BeginSetupForPlayer(PlayerSlot slot);
    void ConfirmCurrentPlayerSetup();
    void BeginBattle();
    void ShowPassDeviceScreen(std::wstring message, AppScreen nextScreen);
    void EnterGameOverState(const std::wstring& winnerName);

    void HandleFocusedWidgetEvent(const Event& event);
    void HandleMouseMoved(Coord position) noexcept;
    void HandleMouseButtonPressed(MouseButton button, Coord position);
    void HandleCursorMovement(KeyCode pressedCode) noexcept;
    void HandleScreenClick();
    void ClickWidgetsList(std::span<Widget* const> widgets);

    void HandleSetupClick();
    void HandleBattleClick();
    void HandleRemotePlayersGridClick();
    void HandleRemotePlayersMarkKey(KeyCode code);
    void HandleReplayViewEvent(KeyCode code);
    void ToggleShipOrientation() noexcept;

    void InitHarborSlots();
    void ClearRemoteLeftMarks() noexcept;
    BattleField& GetCurrentSetupField() noexcept;
    void SyncSetupFields();
    void SyncBattleFields();
    void RebuildReplayStateAtStep(size_t step);

    void RenderGridHeadersWithHighlight(ConsoleRenderer& renderer, Coord gridOrigin, std::wstring_view title, bool isActiveField, std::optional<Coord> hoveredCell) const;
    void RenderBattleFieldToWidget(const BattleField& model, Field& widget, bool revealShips) const;
    void RenderRemoteLeftFieldToWidget() const;
    void RenderPlacementPreview();
    void RenderShotLog(ConsoleRenderer& renderer) const;

    [[nodiscard]]
    std::optional<Coord> ScreenToGridCoord(const Field& fieldWidget, Coord screenPos) const noexcept;

    [[nodiscard]]
    bool IsMoveKey(KeyCode code) const noexcept;

    [[nodiscard]]
    static bool IsKeyPressedAsync(KeyCode code) noexcept;
};