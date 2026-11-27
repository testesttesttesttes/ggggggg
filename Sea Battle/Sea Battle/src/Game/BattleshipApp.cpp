#include "BattleshipApp.h"
GameConfig BattleshipApp::LoadStartupConfig()
{
    GameConfig cfg;
    cfg.LoadFromFile("config.ini");
    return cfg;
}

BattleshipApp::BattleshipApp(GameConfig config)
    : Application(config.consoleWidth, config.consoleHeight, config.text.appTitle)
    , m_Config(std::move(config))
{
}

bool BattleshipApp::OnInit()
{
    GetInput().SetMouseEnabled(m_Config.enableMouseInput);

    m_PlayerFirstController = std::make_unique<PlayerController>(m_Config.text.defaultPlayer1Name);
    m_PlayerSecondController = std::make_unique<PlayerController>(m_Config.text.defaultPlayer2Name);
    m_BotController = std::make_unique<BotController>(m_Config.botDifficulty, m_Config.text.defaultBotName);

    m_HeaderLabel = std::make_unique<Label>(Coord{ 2, 1 }, m_Config.text.menuHeader, MakeAttributes(Color::Yellow));
    m_StatusLabel = std::make_unique<Label>(Coord{ 2, 23 }, L"", MakeAttributes(Color::White));
    m_HintLabel = std::make_unique<Label>(Coord{ 2, 25 }, m_Config.text.hintControls, MakeAttributes(Color::DarkGray));

    InitMenuWidgets();
    InitSettingsWidgets();
    InitModeSelectWidgets();
    InitSetupWidgets();
    InitBattleWidgets();
    InitReplayWidgets();

    UpdateLayout();
    OpenMainMenu();
    m_Cursor = ConsoleCursor({ 12, 6 }, { 1, 1 });
    return true;
}

void BattleshipApp::InitMenuWidgets()
{
    m_BtnNewGame = std::make_unique<Button>(Coord{ 32, 5 }, Coord{ 30, 3 }, m_Config.text.btnNewGame, [this]()
        {
            m_Screen = AppScreen::ModeSelect;
            m_HeaderLabel->SetText(m_Config.text.modeSelectHeader);
            m_StatusLabel->SetText(m_Config.text.statusSelectMode);
        });

    m_BtnReplays = std::make_unique<Button>(Coord{ 32, 9 }, Coord{ 30, 3 }, m_Config.text.btnReplays, [this]()
        {
            m_ReplayFiles = MatchRecorder::GetSavedReplays();
            m_SelectedReplayIndex = 0;
            m_Screen = AppScreen::ReplaySelect;
            m_HeaderLabel->SetText(m_Config.text.replayListHeader);
            m_StatusLabel->SetText(m_ReplayFiles.empty() ? m_Config.text.statusNoReplays : m_Config.text.statusSelectReplay);
        });

    m_BtnSettings = std::make_unique<Button>(Coord{ 32, 13 }, Coord{ 30, 3 }, m_Config.text.btnSettings, [this]()
        {
            m_Screen = AppScreen::Settings;
            m_HeaderLabel->SetText(m_Config.text.settingsHeader);
            m_StatusLabel->SetText(m_Config.text.statusSettings);
        });

    m_BtnExit = std::make_unique<Button>(Coord{ 32, 17 }, Coord{ 30, 3 }, m_Config.text.btnExit, [this]()
        {
            Quit();
        });
}

void BattleshipApp::InitSettingsWidgets()
{
    m_SliderWidth = std::make_unique<Slider>(Coord{ 36, 5 }, 24, MinConsoleWidth, MaxConsoleWidth, m_Config.consoleWidth, 2);
    m_SliderHeight = std::make_unique<Slider>(Coord{ 36, 8 }, 24, MinConsoleHeight, MaxConsoleHeight, m_Config.consoleHeight, 1);
    m_SliderBotLevel = std::make_unique<Slider>(Coord{ 36, 11 }, 24, MinBotDifficulty, MaxBotDifficulty, m_Config.botDifficulty, 1);

    m_BtnToggleRecording = std::make_unique<Button>(Coord{ 36, 13 }, Coord{ 18, 3 },
        m_Config.enableMatchRecording ? m_Config.text.recordingEnabledText : m_Config.text.recordingDisabledText,
        [this]()
        {
            m_Config.enableMatchRecording = !m_Config.enableMatchRecording;
            m_BtnToggleRecording->SetCaption(m_Config.enableMatchRecording
                ? m_Config.text.recordingEnabledText
                : m_Config.text.recordingDisabledText);
        });

    m_BtnToggleMouse = std::make_unique<Button>(Coord{ 56, 13 }, Coord{ 18, 3 },
        m_Config.enableMouseInput ? L"МЫШЬ: ВКЛ" : L"МЫШЬ: ВЫКЛ",
        [this]()
        {
            m_Config.enableMouseInput = !m_Config.enableMouseInput;
            GetInput().SetMouseEnabled(m_Config.enableMouseInput);
            m_BtnToggleMouse->SetCaption(m_Config.enableMouseInput ? L"МЫШЬ: ВКЛ" : L"МЫШЬ: ВЫКЛ");
        });

    m_BtnApplySettings = std::make_unique<Button>(Coord{ 24, 18 }, Coord{ 20, 3 }, m_Config.text.btnApply, [this]()
        {
            m_Config.consoleWidth = static_cast<int16_t>(m_SliderWidth->GetValue());
            m_Config.consoleHeight = static_cast<int16_t>(m_SliderHeight->GetValue());
            m_Config.botDifficulty = m_SliderBotLevel->GetValue();
            m_BotController->SetDifficulty(m_Config.botDifficulty);

            GetRenderer().Resize(m_Config.consoleWidth, m_Config.consoleHeight);
            UpdateLayout();
            m_Config.SaveToFile("config.ini");

            m_StatusLabel->SetText(L"Настройки сохранены в config.ini (" + std::to_wstring(m_Config.consoleWidth) + L"x" + std::to_wstring(m_Config.consoleHeight) + L").");
        });

    m_BtnBackFromSettings = std::make_unique<Button>(Coord{ 48, 18 }, Coord{ 20, 3 }, m_Config.text.btnToMenu, [this]()
        {
            OpenMainMenu();
        });
}

void BattleshipApp::InitModeSelectWidgets()
{
    m_BtnModeBot = std::make_unique<Button>(Coord{ 28, 5 }, Coord{ 36, 3 }, m_Config.text.btnModeVsBot, [this]()
        {
            StartNewMatch(GameMode::VsBot);
        });

    m_BtnModeHotSeat = std::make_unique<Button>(Coord{ 28, 9 }, Coord{ 36, 3 }, m_Config.text.btnModeHotSeat, [this]()
        {
            StartNewMatch(GameMode::HotSeat);
        });

    m_BtnModeRemotePlayers = std::make_unique<Button>(Coord{ 28, 13 }, Coord{ 36, 3 }, m_Config.text.btnModeRemotePlayers, [this]()
        {
            StartNewMatch(GameMode::RemotePlayers);
        });

    m_BtnBackFromMode = std::make_unique<Button>(Coord{ 28, 17 }, Coord{ 36, 3 }, m_Config.text.btnBack, [this]()
        {
            OpenMainMenu();
        });
}

void BattleshipApp::InitSetupWidgets()
{
    const Coord gridPixelSize{
        static_cast<int16_t>(BattleField::GridSize * CellDisplayWidth),
        BattleField::GridSize
    };

    m_SetupGridWidget = std::make_unique<Field>(Coord{ 5, 5 }, gridPixelSize, MakeAttributes(Color::Blue), true);
    m_HarborFieldWidget = std::make_unique<Field>(Coord{ 29, 5 }, Coord{ 14, BattleField::GridSize }, MakeAttributes(Color::DarkGray), true);
    m_HarborFieldWidget->SetBorder(true, MakeAttributes(Color::Yellow));

    m_PlayerNameInput = std::make_unique<InputBox>(Coord{ 47, 5 }, 24, InputMode::Text, 14);
    m_PlayerNameInput->SetPlaceholder(m_Config.text.placeholderName);

    m_BtnAutoPlace = std::make_unique<Button>(Coord{ 5, 17 }, Coord{ 16, 3 }, m_Config.text.btnAutoPlace, [this]()
        {
            if (GetCurrentSetupField().AutoPlaceFleet(0))
            {
                for (HarborShipSlot& slot : m_HarborSlots)
                    slot.isPlaced = true;
                m_SelectedHarborIndex = -1;
                m_StatusLabel->SetText(L"Флот расставлен автоматически.");
            }
        });

    m_BtnClearFleet = std::make_unique<Button>(Coord{ 23, 17 }, Coord{ 16, 3 }, m_Config.text.btnClearFleet, [this]()
        {
            GetCurrentSetupField().Reset();
            InitHarborSlots();
            m_SelectedHarborIndex = -1;
            m_StatusLabel->SetText(L"Поле очищено, корабли возвращены в бухту.");
        });

    m_BtnConfirmSetup = std::make_unique<Button>(Coord{ 47, 17 }, Coord{ 24, 3 }, m_Config.text.btnConfirmSetup, [this]()
        {
            ConfirmCurrentPlayerSetup();
        });
}

void BattleshipApp::InitBattleWidgets()
{
    const Coord gridPixelSize{
        static_cast<int16_t>(BattleField::GridSize * CellDisplayWidth),
        BattleField::GridSize
    };

    m_LeftGridWidget = std::make_unique<Field>(Coord{ 5, 5 }, gridPixelSize, MakeAttributes(Color::Blue), true);
    m_RightGridWidget = std::make_unique<Field>(Coord{ 32, 5 }, gridPixelSize, MakeAttributes(Color::Blue), true);

    m_BtnFinishRemoteMatch = std::make_unique<Button>(Coord{ 32, 17 }, Coord{ 22, 3 }, m_Config.text.btnFinishRemoteMatch, [this]()
        {
            EnterGameOverState(L"Партия завершена игроком");
        });

    m_BtnRetreat = std::make_unique<Button>(Coord{ 5, 17 }, Coord{ 18, 3 }, m_Config.text.btnRetreat, [this]()
        {
            if (m_GameMode == GameMode::RemotePlayers)
            {
                EnterGameOverState(m_PlayerSecondController->GetName());
                return;
            }

            const std::wstring& winner = (m_ActivePlayer == PlayerSlot::First)
                ? m_PlayerSecondController->GetName()
                : m_PlayerFirstController->GetName();
            EnterGameOverState(winner);
        });
}

void BattleshipApp::InitReplayWidgets()
{
    m_BtnPrevReplay = std::make_unique<Button>(Coord{ 10, 17 }, Coord{ 16, 3 }, m_Config.text.btnPrevReplay, [this]()
        {
            if (!m_ReplayFiles.empty() && m_SelectedReplayIndex > 0)
                --m_SelectedReplayIndex;
        });

    m_BtnNextReplay = std::make_unique<Button>(Coord{ 28, 17 }, Coord{ 16, 3 }, m_Config.text.btnNextReplay, [this]()
        {
            if (!m_ReplayFiles.empty() && m_SelectedReplayIndex + 1 < m_ReplayFiles.size())
                ++m_SelectedReplayIndex;
        });

    m_BtnWatchReplay = std::make_unique<Button>(Coord{ 46, 17 }, Coord{ 20, 3 }, m_Config.text.btnWatchReplay, [this]()
        {
            if (m_ReplayFiles.empty())
                return;

            if (std::optional<MatchReplayData> loaded = MatchRecorder::LoadReplay(m_ReplayFiles[m_SelectedReplayIndex]))
            {
                m_CurrentReplay = std::move(*loaded);
                m_ReplayStepIndex = 0;
                RebuildReplayStateAtStep(0);
                m_Screen = AppScreen::ReplayView;
                m_HeaderLabel->SetText(m_Config.text.replayViewHeader + m_CurrentReplay.winnerName);
                m_StatusLabel->SetText(L"Стрелки Влево/Вправо — перемотка ходов. Esc — возврат в архив.");
            }
        });

    m_BtnBackFromReplay = std::make_unique<Button>(Coord{ 68, 17 }, Coord{ 16, 3 }, m_Config.text.btnToMenu, [this]()
        {
            OpenMainMenu();
        });
}

void BattleshipApp::UpdateLayout()
{
    const int16_t w = m_Config.consoleWidth;
    const int16_t h = m_Config.consoleHeight;

    const int16_t centerX = static_cast<int16_t>(w / 2);
    const int16_t topY = static_cast<int16_t>(std::max<int16_t>(5, h / 5));

    m_StatusLabel->SetPosition({ 2, static_cast<int16_t>(h - 4) });
    m_HintLabel->SetPosition({ 2, static_cast<int16_t>(h - 2) });
    // Главное меню (пропорционально центру)
    m_BtnNewGame->SetPosition({ static_cast<int16_t>(centerX - 15), topY });
    m_BtnReplays->SetPosition({ static_cast<int16_t>(centerX - 15), static_cast<int16_t>(topY + 4) });
    m_BtnSettings->SetPosition({ static_cast<int16_t>(centerX - 15), static_cast<int16_t>(topY + 8) });
    m_BtnExit->SetPosition({ static_cast<int16_t>(centerX - 15), static_cast<int16_t>(topY + 12) });
    // Выбор режима
    m_BtnModeBot->SetPosition({ static_cast<int16_t>(centerX - 18), topY });
    m_BtnModeHotSeat->SetPosition({ static_cast<int16_t>(centerX - 18), static_cast<int16_t>(topY + 4) });
    m_BtnModeRemotePlayers->SetPosition({ static_cast<int16_t>(centerX - 18), static_cast<int16_t>(topY + 8) });
    m_BtnBackFromMode->SetPosition({ static_cast<int16_t>(centerX - 18), static_cast<int16_t>(topY + 12) });
    // Настройки
    const int16_t settingsLeft = static_cast<int16_t>(centerX - 10);
    m_SliderWidth->SetPosition({ settingsLeft, topY });
    m_SliderHeight->SetPosition({ settingsLeft, static_cast<int16_t>(topY + 3) });
    m_SliderBotLevel->SetPosition({ settingsLeft, static_cast<int16_t>(topY + 6) });
    m_BtnToggleRecording->SetPosition({ settingsLeft, static_cast<int16_t>(topY + 8) });
    m_BtnToggleMouse->SetPosition({ static_cast<int16_t>(settingsLeft + 20), static_cast<int16_t>(topY + 8) });
    m_BtnApplySettings->SetPosition({ static_cast<int16_t>(centerX - 22), static_cast<int16_t>(topY + 13) });
    m_BtnBackFromSettings->SetPosition({ static_cast<int16_t>(centerX + 2), static_cast<int16_t>(topY + 13) });
    // Расстановка кораблей
    const int16_t setupStartX = static_cast<int16_t>(std::max<int16_t>(5, (w - 68) / 2));
    m_SetupGridWidget->SetPosition({ setupStartX, topY });
    m_HarborFieldWidget->SetPosition({ static_cast<int16_t>(setupStartX + 24), topY });
    m_PlayerNameInput->SetPosition({ static_cast<int16_t>(setupStartX + 42), topY });
    m_BtnAutoPlace->SetPosition({ setupStartX, static_cast<int16_t>(topY + 12) });
    m_BtnClearFleet->SetPosition({ static_cast<int16_t>(setupStartX + 18), static_cast<int16_t>(topY + 12) });
    m_BtnConfirmSetup->SetPosition({ static_cast<int16_t>(setupStartX + 42), static_cast<int16_t>(topY + 12) });
    // Сражение
    const int16_t battleStartX = static_cast<int16_t>(std::max<int16_t>(5, (w - 84) / 2));
    m_LeftGridWidget->SetPosition({ battleStartX, topY });
    m_RightGridWidget->SetPosition({ static_cast<int16_t>(battleStartX + 27), topY });
    m_BtnRetreat->SetPosition({ battleStartX, static_cast<int16_t>(topY + 12) });
    m_BtnFinishRemoteMatch->SetPosition({ static_cast<int16_t>(battleStartX + 27), static_cast<int16_t>(topY + 12) });
    // Архив реплеев
    const int16_t replayBtnY = static_cast<int16_t>(topY + 12);
    m_BtnPrevReplay->SetPosition({ static_cast<int16_t>(centerX - 37), replayBtnY });
    m_BtnNextReplay->SetPosition({ static_cast<int16_t>(centerX - 19), replayBtnY });
    m_BtnWatchReplay->SetPosition({ static_cast<int16_t>(centerX - 1), replayBtnY });
    m_BtnBackFromReplay->SetPosition({ static_cast<int16_t>(centerX + 21), replayBtnY });
}
void BattleshipApp::OpenMainMenu(std::wstring statusText)
{
    m_Screen = AppScreen::MainMenu;
    m_FocusedWidget = nullptr;
    m_HeaderLabel->SetText(m_Config.text.menuHeader);
    m_StatusLabel->SetText(statusText.empty() ? m_Config.text.statusMenuDefault : std::move(statusText));
}
void BattleshipApp::StartNewMatch(GameMode mode)
{
    m_GameMode = mode;
    m_FieldFirst.Reset();
    m_FieldSecond.Reset();
    ClearRemoteLeftMarks();
    m_CurrentReplay = MatchReplayData{};
    m_TurnCounter = 1;
    if (mode == GameMode::VsBot)
    {
        m_CurrentReplay.title = m_Config.text.btnModeVsBot;
        m_PlayerSecondController->SetName(m_Config.text.defaultBotName);
    }
    else if (mode == GameMode::HotSeat)
    {
        m_CurrentReplay.title = m_Config.text.btnModeHotSeat;
        m_PlayerSecondController->SetName(m_Config.text.defaultPlayer2Name);
    }
    else
    {
        m_CurrentReplay.title = m_Config.text.btnModeRemotePlayers;
        m_PlayerSecondController->SetName(m_Config.text.remoteOpponentName);
    }
    BeginSetupForPlayer(PlayerSlot::First);
}
void BattleshipApp::BeginSetupForPlayer(PlayerSlot slot)
{
    m_SetupPlayer = slot;
    m_Screen = AppScreen::Setup;
    m_SelectedHarborIndex = -1;
    m_PlacementOrientation = ShipOrientation::Horizontal;
    InitHarborSlots();
    const std::wstring& defaultName = (slot == PlayerSlot::First)
        ? m_Config.text.defaultPlayer1Name
        : m_Config.text.defaultPlayer2Name;
    m_PlayerNameInput->SetValue(defaultName);
    m_HeaderLabel->SetText(m_Config.text.setupHeaderPrefix + defaultName);
    m_StatusLabel->SetText(m_Config.text.statusSetupGuide);
}
void BattleshipApp::ConfirmCurrentPlayerSetup()
{
    BattleField& currentField = GetCurrentSetupField();
    if (currentField.GetPlacedShipsCount() != TotalFleetShips)
    {
        m_StatusLabel->SetText(L"Необходимо расставить все " + std::to_wstring(TotalFleetShips) + L" кораблей!");
        return;
    }
    const std::wstring& fallbackName = (m_SetupPlayer == PlayerSlot::First)
        ? m_Config.text.defaultPlayer1Name
        : m_Config.text.defaultPlayer2Name;
    const std::wstring enteredName = m_PlayerNameInput->GetValue().empty()
        ? fallbackName
        : m_PlayerNameInput->GetValue();
    if (m_SetupPlayer == PlayerSlot::First)
    {
        m_PlayerFirstController->SetName(enteredName);
        m_CurrentReplay.player1Name = enteredName;
        m_CurrentReplay.player1Ships = m_FieldFirst.GetShips();
        if (m_GameMode == GameMode::VsBot)
        {
            m_FieldSecond.AutoPlaceFleet(0);
            m_CurrentReplay.player2Name = m_BotController->GetName();
            m_CurrentReplay.player2Ships = m_FieldSecond.GetShips();
            BeginBattle();
        }
        else if (m_GameMode == GameMode::HotSeat)
        {
            ShowPassDeviceScreen(L"Передайте управление второму игроку для расстановки кораблей.", AppScreen::Setup);
        }
        else
        {
            m_CurrentReplay.player2Name = m_PlayerSecondController->GetName();
            BeginBattle();
        }
    }
    else
    {
        m_PlayerSecondController->SetName(enteredName);
        m_CurrentReplay.player2Name = enteredName;
        m_CurrentReplay.player2Ships = m_FieldSecond.GetShips();
        ShowPassDeviceScreen(L"Расстановка завершена! Передайте управление игроку: " + m_PlayerFirstController->GetName(), AppScreen::Battle);
    }
}
void BattleshipApp::BeginBattle()
{
    m_Screen = AppScreen::Battle;
    m_ActivePlayer = PlayerSlot::First;
    m_TurnCounter = 1;
    m_PlayerFirstController->Reset();
    m_PlayerSecondController->Reset();
    m_BotController->SetDifficulty(m_Config.botDifficulty);
    m_BotController->Reset();
    m_HeaderLabel->SetText(m_Config.text.battleHeader);
    if (m_GameMode == GameMode::RemotePlayers)
        m_StatusLabel->SetText(m_Config.text.statusRemoteBattle);
    else
        m_StatusLabel->SetText(L"Ход игрока: " + m_PlayerFirstController->GetName() + L". Выберите цель.");
}
void BattleshipApp::ShowPassDeviceScreen(std::wstring message, AppScreen nextScreen)
{
    m_PassMessage = std::move(message);
    m_NextScreenAfterPass = nextScreen;
    m_Screen = AppScreen::PassDevice;
    m_HeaderLabel->SetText(m_Config.text.passDeviceHeader);
    m_StatusLabel->SetText(m_Config.text.statusPassPressAny);
}
void BattleshipApp::EnterGameOverState(const std::wstring& winnerName)
{
    m_Screen = AppScreen::GameOver;
    m_FocusedWidget = nullptr;
    const bool canRecord = m_Config.enableMatchRecording && (m_GameMode != GameMode::RemotePlayers);
    if (canRecord)
    {
        m_CurrentReplay.winnerName = winnerName;
        std::wstring savedPath;
        MatchRecorder::SaveReplay(m_CurrentReplay, savedPath);
        m_HeaderLabel->SetText(L"ИГРА ОКОНЧЕНА // ПОБЕДИТЕЛЬ: " + winnerName);
        m_StatusLabel->SetText(L"Партия сохранена! Нажмите любую клавишу или ЛКМ для выхода в меню.");
    }
    else
    {
        m_HeaderLabel->SetText(L"ИГРА ОКОНЧЕНА // ПОБЕДИТЕЛЬ: " + winnerName);
        m_StatusLabel->SetText(L"Нажмите любую клавишу или ЛКМ для выхода в главное меню.");
    }
}
void BattleshipApp::OnEvent(const Event& event)
{
    if (const auto* mouseMove = event.GetIf<Event::MouseMoved>())
    {
        HandleMouseMoved(mouseMove->position);
        return;
    }
    if (const auto* mouseClick = event.GetIf<Event::MouseButtonPressed>())
    {
        HandleMouseButtonPressed(mouseClick->button, mouseClick->position);
        return;
    }
    if (m_FocusedWidget != nullptr)
    {
        HandleFocusedWidgetEvent(event);
        return;
    }
    const auto* key = event.GetIf<Event::KeyPressed>();
    if (key == nullptr)
        return;
    if (m_Screen == AppScreen::GameOver)
    {
        OpenMainMenu();
        return;
    }
    if (m_Screen == AppScreen::PassDevice)
    {
        if (m_NextScreenAfterPass == AppScreen::Setup)
            BeginSetupForPlayer(PlayerSlot::Second);
        else if (m_NextScreenAfterPass == AppScreen::Battle)
            m_Screen = AppScreen::Battle;
        return;
    }
#if defined(_DEBUG) || !defined(NDEBUG)
    if (key->code == m_Config.keys.debugRevealShips)
    {
        m_DebugRevealEnemy = !m_DebugRevealEnemy;
        m_StatusLabel->SetText(m_DebugRevealEnemy ? L"[DEBUG] Корабли противника раскрыты." : L"[DEBUG] Корабли противника скрыты.");
        return;
    }
    if (key->code == m_Config.keys.debugBestCell)
    {
        m_DebugShowBestTarget = !m_DebugShowBestTarget;
        m_StatusLabel->SetText(m_DebugShowBestTarget ? L"[DEBUG] Подсветка наиболее вероятной цели ВКЛ." : L"[DEBUG] Подсветка цели ВЫКЛ.");
        return;
    }
#endif
    if (key->code == m_Config.keys.cancel)
    {
        if (m_Screen == AppScreen::Setup && m_SelectedHarborIndex != -1)
        {
            m_SelectedHarborIndex = -1;
            m_StatusLabel->SetText(L"Корабль возвращён в бухту.");
            return;
        }
        if (m_Screen == AppScreen::ReplayView)
        {
            m_Screen = AppScreen::ReplaySelect;
            return;
        }
        if (m_Screen != AppScreen::MainMenu)
        {
            OpenMainMenu();
            return;
        }
        Quit();
        return;
    }
    if (m_Screen == AppScreen::ReplayView)
    {
        HandleReplayViewEvent(key->code);
        return;
    }
    if (m_Screen == AppScreen::Setup && key->code == m_Config.keys.rotateShip)
    {
        ToggleShipOrientation();
        return;
    }
    if (m_Screen == AppScreen::Battle && m_GameMode == GameMode::RemotePlayers)
    {
        if (key->code == m_Config.keys.markClear ||
            key->code == m_Config.keys.markMiss ||
            key->code == m_Config.keys.markHit ||
            key->code == m_Config.keys.markSunk)
        {
            HandleRemotePlayersMarkKey(key->code);
            return;
        }
    }
    if (key->code == m_Config.keys.actionPrimary || key->code == m_Config.keys.actionSecondary)
    {
        HandleScreenClick();
        return;
    }
    HandleCursorMovement(key->code);
}
void BattleshipApp::HandleMouseMoved(Coord position) noexcept
{
    if (!m_Config.enableMouseInput)
        return;

    if (GetRenderer().IsValidPosition(position))
        m_Cursor.SetPosition(position);

    if (m_Screen == AppScreen::Settings && (::GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0)
    {
        if (m_SliderWidth->Contains(position))
            m_SliderWidth->SetValueFromScreenX(position.x);
        else if (m_SliderHeight->Contains(position))
            m_SliderHeight->SetValueFromScreenX(position.x);
        else if (m_SliderBotLevel->Contains(position))
            m_SliderBotLevel->SetValueFromScreenX(position.x);
    }
}
void BattleshipApp::HandleMouseButtonPressed(MouseButton button, Coord position)
{
    if (!m_Config.enableMouseInput)
        return;
    if (GetRenderer().IsValidPosition(position))
        m_Cursor.SetPosition(position);
    if (m_Screen == AppScreen::GameOver)
    {
        OpenMainMenu();
        return;
    }
    if (m_Screen == AppScreen::PassDevice)
    {
        if (m_NextScreenAfterPass == AppScreen::Setup)
            BeginSetupForPlayer(PlayerSlot::Second);
        else if (m_NextScreenAfterPass == AppScreen::Battle)
            m_Screen = AppScreen::Battle;
        return;
    }
    if (m_FocusedWidget != nullptr)
    {
        if (!m_FocusedWidget->Contains(position))
        {
            m_FocusedWidget->SetFocused(false);
            m_FocusedWidget = nullptr;
        }
        else
        {
            return;
        }
    }
    if (button == MouseButton::Right)
    {
        if (m_Screen == AppScreen::Setup)
            ToggleShipOrientation();
        return;
    }
    if (button == MouseButton::Left)
        HandleScreenClick();
}
void BattleshipApp::ToggleShipOrientation() noexcept
{
    m_PlacementOrientation = (m_PlacementOrientation == ShipOrientation::Horizontal)
        ? ShipOrientation::Vertical
        : ShipOrientation::Horizontal;
}
void BattleshipApp::OnUpdate(float deltaTime)
{
    switch (m_Screen)
    {
    case AppScreen::MainMenu:
        m_BtnNewGame->Update(deltaTime);
        m_BtnReplays->Update(deltaTime);
        m_BtnSettings->Update(deltaTime);
        m_BtnExit->Update(deltaTime);
        break;
    case AppScreen::Settings:
        m_SliderWidth->Update(deltaTime);
        m_SliderHeight->Update(deltaTime);
        m_SliderBotLevel->Update(deltaTime);
        m_BtnToggleRecording->Update(deltaTime);
        m_BtnToggleMouse->Update(deltaTime);
        m_BtnApplySettings->Update(deltaTime);
        m_BtnBackFromSettings->Update(deltaTime);
        break;
    case AppScreen::ModeSelect:
        m_BtnModeBot->Update(deltaTime);
        m_BtnModeHotSeat->Update(deltaTime);
        m_BtnModeRemotePlayers->Update(deltaTime);
        m_BtnBackFromMode->Update(deltaTime);
        break;
    case AppScreen::Setup:
        m_PlayerNameInput->Update(deltaTime);
        m_BtnAutoPlace->Update(deltaTime);
        m_BtnClearFleet->Update(deltaTime);
        m_BtnConfirmSetup->Update(deltaTime);
        SyncSetupFields();
        break;
    case AppScreen::Battle:
        m_BtnRetreat->Update(deltaTime);
        m_BtnFinishRemoteMatch->Update(deltaTime);
        if (m_GameMode == GameMode::VsBot && m_ActivePlayer == PlayerSlot::Second)
        {
            m_BotController->Update(deltaTime);
            if (const std::optional botShot = m_BotController->RequestShot(m_FieldFirst))
            {
                const ShotResult res = m_FieldFirst.ReceiveShot(*botShot, m_BotController->GetName(), m_TurnCounter);
                if (res != ShotResult::Invalid && res != ShotResult::AlreadyShot)
                {
                    m_BotController->NotifyShotResult(*botShot, res);
                    m_CurrentReplay.actions.push_back({ static_cast<uint8_t>(PlayerSlot::Second), *botShot, res });
                    ++m_TurnCounter;
                    if (m_FieldFirst.IsAllShipsSunk())
                    {
                        EnterGameOverState(m_BotController->GetName());
                        return;
                    }
                    if (res == ShotResult::Miss)
                    {
                        m_ActivePlayer = PlayerSlot::First;
                        m_StatusLabel->SetText(L"Бот промахнулся! Ваш ход.");
                    }
                    else
                    {
                        m_StatusLabel->SetText(L"Бот попал по вашему кораблю и стреляет снова!");
                    }
                }
            }
        }
        SyncBattleFields();
        break;
    case AppScreen::GameOver:
        SyncBattleFields();
        break;
    case AppScreen::ReplaySelect:
        m_BtnPrevReplay->Update(deltaTime);
        m_BtnNextReplay->Update(deltaTime);
        m_BtnWatchReplay->Update(deltaTime);
        m_BtnBackFromReplay->Update(deltaTime);
        break;
    default:
        break;
    }
}
void BattleshipApp::OnRender(ConsoleRenderer& renderer)
{
    m_HeaderLabel->Render(renderer);
    m_StatusLabel->Render(renderer);
    m_HintLabel->Render(renderer);
    if (m_Screen == AppScreen::PassDevice)
    {
        const int16_t boxX = static_cast<int16_t>(std::max<int16_t>(4, (m_Config.consoleWidth - 72) / 2));
        renderer.DrawRect({ boxX, 7 }, { 72, 9 }, MakeAttributes(Color::Yellow), BorderStyle::Double());
        renderer.DrawString({ static_cast<int16_t>(boxX + 4), 10 }, m_PassMessage, MakeAttributes(Color::White));
        renderer.DrawString({ static_cast<int16_t>(boxX + 4), 12 }, m_Config.text.statusPassPressAny, MakeAttributes(Color::Cyan));
        return;
    }
    if (m_Screen == AppScreen::MainMenu)
    {
        m_BtnNewGame->Render(renderer);
        m_BtnReplays->Render(renderer);
        m_BtnSettings->Render(renderer);
        m_BtnExit->Render(renderer);
    }
    else if (m_Screen == AppScreen::Settings)
    {
        const Coord wPos = m_SliderWidth->GetPosition();
        const Coord hPos = m_SliderHeight->GetPosition();
        const Coord bPos = m_SliderBotLevel->GetPosition();
        const Coord rPos = m_BtnToggleRecording->GetPosition();
        renderer.DrawString({ static_cast<int16_t>(wPos.x - 22), wPos.y }, m_Config.text.lblConsoleWidth, MakeAttributes(Color::Gray));
        m_SliderWidth->Render(renderer);
        renderer.DrawString({ static_cast<int16_t>(hPos.x - 22), hPos.y }, m_Config.text.lblConsoleHeight, MakeAttributes(Color::Gray));
        m_SliderHeight->Render(renderer);
        renderer.DrawString({ static_cast<int16_t>(bPos.x - 22), bPos.y }, m_Config.text.lblBotDifficulty, MakeAttributes(Color::Gray));
        m_SliderBotLevel->Render(renderer);
        renderer.DrawString({ static_cast<int16_t>(rPos.x - 22), static_cast<int16_t>(rPos.y + 1) }, m_Config.text.lblMatchRecording, MakeAttributes(Color::Gray));
        m_BtnToggleRecording->Render(renderer);
        m_BtnToggleMouse->Render(renderer);
        m_BtnApplySettings->Render(renderer);
        m_BtnBackFromSettings->Render(renderer);
    }
    else if (m_Screen == AppScreen::ModeSelect)
    {
        m_BtnModeBot->Render(renderer);
        m_BtnModeHotSeat->Render(renderer);
        m_BtnModeRemotePlayers->Render(renderer);
        m_BtnBackFromMode->Render(renderer);
    }
    else if (m_Screen == AppScreen::Setup)
    {
        const Coord gridOrigin = m_SetupGridWidget->GetPosition();
        const std::optional hovered = ScreenToGridCoord(*m_SetupGridWidget, m_Cursor.GetPosition());
        RenderGridHeadersWithHighlight(renderer, gridOrigin, m_Config.text.lblYourWaters, true, hovered);
        m_SetupGridWidget->Render(renderer);
        const Coord harborOrigin = m_HarborFieldWidget->GetPosition();
        renderer.DrawString({ harborOrigin.x, static_cast<int16_t>(harborOrigin.y - 2) }, m_Config.text.lblShipHarbor, MakeAttributes(Color::Yellow));
        m_HarborFieldWidget->Render(renderer);
        const Coord nameOrigin = m_PlayerNameInput->GetPosition();
        renderer.DrawString({ nameOrigin.x, static_cast<int16_t>(nameOrigin.y - 1) }, m_Config.text.lblPlayerName, MakeAttributes(Color::Gray));
        m_PlayerNameInput->Render(renderer);
        m_BtnAutoPlace->Render(renderer);
        m_BtnClearFleet->Render(renderer);
        m_BtnConfirmSetup->Render(renderer);
    }
    else if (m_Screen == AppScreen::Battle || m_Screen == AppScreen::GameOver)
    {
        const Coord cursorPos = m_Cursor.GetPosition();
        const std::optional leftHover = ScreenToGridCoord(*m_LeftGridWidget, cursorPos);
        const std::optional rightHover = ScreenToGridCoord(*m_RightGridWidget, cursorPos);
        const bool leftActive = (m_Screen == AppScreen::Battle) && ((m_GameMode == GameMode::RemotePlayers) || (m_ActivePlayer == PlayerSlot::Second));
        const bool rightActive = (m_Screen == AppScreen::Battle) && ((m_GameMode == GameMode::RemotePlayers) || (m_ActivePlayer == PlayerSlot::First));
        RenderGridHeadersWithHighlight(renderer, m_LeftGridWidget->GetPosition(), m_PlayerFirstController->GetName(), leftActive, leftHover);
        m_LeftGridWidget->Render(renderer);
        RenderGridHeadersWithHighlight(renderer, m_RightGridWidget->GetPosition(), m_PlayerSecondController->GetName(), rightActive, rightHover);
        m_RightGridWidget->Render(renderer);
        if (m_Screen == AppScreen::Battle)
        {
            m_BtnRetreat->Render(renderer);
            if (m_GameMode == GameMode::RemotePlayers)
            {
                const int16_t panelX = static_cast<int16_t>(m_RightGridWidget->GetPosition().x + 24);
                const int16_t panelY = m_RightGridWidget->GetPosition().y;
                renderer.DrawString({ panelX, panelY }, L"Тактическая разметка:", MakeAttributes(Color::Yellow));
                renderer.DrawString({ panelX, static_cast<int16_t>(panelY + 2) }, L" - Мимо (" + std::wstring(1, m_Config.symbols.shotMiss) + L")", MakeAttributes(Color::Gray));
                renderer.DrawString({ panelX, static_cast<int16_t>(panelY + 3) }, L" - Ранен (" + std::wstring(1, m_Config.symbols.shotHit) + L")", MakeAttributes(Color::Yellow));
                renderer.DrawString({ panelX, static_cast<int16_t>(panelY + 4) }, L" - Убит (" + std::wstring(1, m_Config.symbols.shipSunk) + L")", MakeAttributes(Color::Red));
                renderer.DrawString({ panelX, static_cast<int16_t>(panelY + 5) }, L" - Очистить клетку", MakeAttributes(Color::DarkGray));
                renderer.DrawString({ panelX, static_cast<int16_t>(panelY + 7) }, L"ЛКМ/Enter - сменить метку", MakeAttributes(Color::Cyan));
                m_BtnFinishRemoteMatch->Render(renderer);
            }
            else if (m_Config.enableMatchRecording)
            {
                RenderShotLog(renderer);
            }
        }
    }
    else if (m_Screen == AppScreen::ReplaySelect)
    {
        const int16_t listX = static_cast<int16_t>(std::max<int16_t>(6, (m_Config.consoleWidth - 74) / 2));
        renderer.DrawRect({ listX, 4 }, { 74, 12 }, MakeAttributes(Color::Cyan));
        if (m_ReplayFiles.empty())
        {
            renderer.DrawString({ static_cast<int16_t>(listX + 4), 9 }, L"Архив пуст. Включите запись партий в настройках и сыграйте матч!", MakeAttributes(Color::DarkGray));
        }
        else
        {
            const size_t start = m_SelectedReplayIndex > 4 ? m_SelectedReplayIndex - 4 : 0;
            for (size_t i = start; i < m_ReplayFiles.size() && i < start + 9; ++i)
            {
                const bool selected = (i == m_SelectedReplayIndex);
                const uint16_t attr = selected ? MakeAttributes(Color::Black, Color::Yellow) : MakeAttributes(Color::White);
                const std::wstring line = (selected ? L"> " : L"  ") + m_ReplayFiles[i].filename().wstring();
                renderer.DrawString({ static_cast<int16_t>(listX + 2), static_cast<int16_t>(5 + (i - start)) }, line, attr);
            }
        }
        m_BtnPrevReplay->Render(renderer);
        m_BtnNextReplay->Render(renderer);
        m_BtnWatchReplay->Render(renderer);
        m_BtnBackFromReplay->Render(renderer);
    }
    else if (m_Screen == AppScreen::ReplayView)
    {
        RenderGridHeadersWithHighlight(renderer, m_LeftGridWidget->GetPosition(), m_CurrentReplay.player1Name, false, std::nullopt);
        m_LeftGridWidget->Render(renderer);
        RenderGridHeadersWithHighlight(renderer, m_RightGridWidget->GetPosition(), m_CurrentReplay.player2Name, false, std::nullopt);
        m_RightGridWidget->Render(renderer);
        const int16_t logX = static_cast<int16_t>(m_RightGridWidget->GetPosition().x + 24);
        renderer.DrawString({ logX, 4 }, L"Ход: " + std::to_wstring(m_ReplayStepIndex) + L" / " + std::to_wstring(m_CurrentReplay.actions.size()), MakeAttributes(Color::Yellow));
        RenderShotLog(renderer);
    }
    if (m_FocusedWidget == nullptr && m_Screen != AppScreen::PassDevice && m_Screen != AppScreen::ReplayView && m_Screen != AppScreen::GameOver)
        m_Cursor.Render(renderer);
}
void BattleshipApp::HandleFocusedWidgetEvent(const Event& event)
{
    if (const auto* key = event.GetIf<Event::KeyPressed>())
    {
        if (key->code == m_Config.keys.cancel || key->code == m_Config.keys.actionPrimary)
        {
            m_FocusedWidget->SetFocused(false);
            m_FocusedWidget = nullptr;
            return;
        }
    }
    m_FocusedWidget->HandleEvent(event);
}
void BattleshipApp::HandleCursorMovement(KeyCode pressedCode)
noexcept
{
    if (!IsMoveKey(pressedCode))
        return;
    int16_t stepX = 0;
    int16_t stepY = 0;
    if (IsKeyPressedAsync(m_Config.keys.moveUp) || IsKeyPressedAsync(m_Config.keys.altMoveUp))
        --stepY;
    if (IsKeyPressedAsync(m_Config.keys.moveDown) || IsKeyPressedAsync(m_Config.keys.altMoveDown))
        ++stepY;
    if (IsKeyPressedAsync(m_Config.keys.moveLeft) || IsKeyPressedAsync(m_Config.keys.altMoveLeft))
        --stepX;
    if (IsKeyPressedAsync(m_Config.keys.moveRight) || IsKeyPressedAsync(m_Config.keys.altMoveRight))
        ++stepX;
    if (stepX != 0 || stepY != 0)
        m_Cursor.MoveByStep(stepX, stepY);
}

void BattleshipApp::ClickWidgetsList(std::span<Widget* const> widgets)
{
    const Coord cursorPos = m_Cursor.GetPosition();
    for (Widget* widget : widgets)
    {
        if (widget->IsVisible() && widget->Contains(cursorPos))
        {
            widget->OnClickAt(cursorPos);
            if (widget->IsFocused())
                m_FocusedWidget = widget;
            return;
        }
    }
}

void BattleshipApp::HandleScreenClick()
{
    if (m_Screen == AppScreen::MainMenu)
    {
        const std::array<Widget*, 4> widgets = { m_BtnNewGame.get(), m_BtnReplays.get(), m_BtnSettings.get(), m_BtnExit.get() };
        ClickWidgetsList(widgets);
    }
    else if (m_Screen == AppScreen::Settings)
    {
        const std::array<Widget*, 7> widgets = { m_SliderWidth.get(), m_SliderHeight.get(), m_SliderBotLevel.get(), m_BtnToggleRecording.get(), m_BtnToggleMouse.get(), m_BtnApplySettings.get(), m_BtnBackFromSettings.get() };
        ClickWidgetsList(widgets);
    }
    else if (m_Screen == AppScreen::ModeSelect)
    {
        const std::array<Widget*, 4> widgets = { m_BtnModeBot.get(), m_BtnModeHotSeat.get(), m_BtnModeRemotePlayers.get(), m_BtnBackFromMode.get() };
        ClickWidgetsList(widgets);
    }
    else if (m_Screen == AppScreen::ReplaySelect)
    {
        const std::array<Widget*, 4> widgets = { m_BtnPrevReplay.get(), m_BtnNextReplay.get(), m_BtnWatchReplay.get(), m_BtnBackFromReplay.get() };
        ClickWidgetsList(widgets);
    }
    else if (m_Screen == AppScreen::Setup)
    {
        HandleSetupClick();
    }
    else if (m_Screen == AppScreen::Battle)
    {
        HandleBattleClick();
    }
}
void BattleshipApp::HandleSetupClick()
{
    const std::array<Widget*, 4> widgets = { m_PlayerNameInput.get(), m_BtnAutoPlace.get(), m_BtnClearFleet.get(), m_BtnConfirmSetup.get() };
    ClickWidgetsList(widgets);
    if (m_FocusedWidget != nullptr)
        return;
    const Coord cursorPos = m_Cursor.GetPosition();
    if (m_HarborFieldWidget->Contains(cursorPos))
    {
        const int16_t localY = static_cast<int16_t>(cursorPos.y - m_HarborFieldWidget->GetPosition().y);
        if (localY >= 0 && localY < static_cast<int16_t>(m_HarborSlots.size()) && !m_HarborSlots[localY].isPlaced)
        {
            m_SelectedHarborIndex = localY;
            m_StatusLabel->SetText(L"Выбран корабль (" + std::to_wstring(m_HarborSlots[localY].length) + L" пал.). Поверните [R/ПКМ] и поставьте на поле.");
        }
        return;
    }
    if (const std::optional gridPos = ScreenToGridCoord(*m_SetupGridWidget, cursorPos))
    {
        BattleField& field = GetCurrentSetupField();
        if (m_SelectedHarborIndex != -1)
        {
            HarborShipSlot& slot = m_HarborSlots[m_SelectedHarborIndex];
            if (field.PlaceShip(*gridPos, slot.length, m_PlacementOrientation))
            {
                slot.isPlaced = true;
                m_SelectedHarborIndex = -1;
                m_StatusLabel->SetText(L"Корабль установлен! Осталось в бухте: " + std::to_wstring(TotalFleetShips - field.GetPlacedShipsCount()));
            }
            else
            {
                m_SelectedHarborIndex = -1;
                m_StatusLabel->SetText(L"Невозможное расположение! Корабль возвращён в бухту.");
            }
            return;
        }
        Ship removed;
        if (field.RemoveShipAt(*gridPos, removed))
        {
            for (HarborShipSlot& slot : m_HarborSlots)
            {
                if (slot.isPlaced && slot.length == removed.length)
                {
                    slot.isPlaced = false;
                    break;
                }
            }
            m_StatusLabel->SetText(L"Корабль возвращён в бухту.");
        }
    }
}
void BattleshipApp::HandleBattleClick()
{
    const std::array<Widget*, 2> widgets = { m_BtnRetreat.get(), m_BtnFinishRemoteMatch.get() };
    ClickWidgetsList(widgets);
    if (m_Screen == AppScreen::GameOver)
        return;
    if (m_GameMode == GameMode::RemotePlayers)
    {
        HandleRemotePlayersGridClick();
        return;
    }
    if (m_GameMode == GameMode::VsBot && m_ActivePlayer != PlayerSlot::First)
        return;
    const Coord cursorPos = m_Cursor.GetPosition();
    Field& targetWidget = (m_ActivePlayer == PlayerSlot::First) ? *m_RightGridWidget : *m_LeftGridWidget;
    BattleField& targetField = (m_ActivePlayer == PlayerSlot::First) ? m_FieldSecond : m_FieldFirst;
    const std::wstring& shooterName = (m_ActivePlayer == PlayerSlot::First)
        ? m_PlayerFirstController->GetName()
        : m_PlayerSecondController->GetName();
    const std::optional targetCoord = ScreenToGridCoord(targetWidget, cursorPos);
    if (!targetCoord.has_value())
        return;
    const ShotResult result = targetField.ReceiveShot(*targetCoord, shooterName, m_TurnCounter);
    if (result == ShotResult::Invalid || result == ShotResult::AlreadyShot)
    {
        m_StatusLabel->SetText(L"Вы уже стреляли в клетку " + BattleField::FormatCoord(*targetCoord) + L"!");
        return;
    }
    m_CurrentReplay.actions.push_back({ static_cast<uint8_t>(m_ActivePlayer), *targetCoord, result });
    ++m_TurnCounter;
    if (targetField.IsAllShipsSunk())
    {
        EnterGameOverState(shooterName);
        return;
    }
    if (result == ShotResult::Miss)
    {
        m_ActivePlayer = (m_ActivePlayer == PlayerSlot::First) ? PlayerSlot::Second : PlayerSlot::First;
        if (m_GameMode == GameMode::HotSeat)
        {
            const std::wstring& nextPlayer = (m_ActivePlayer == PlayerSlot::First)
                ? m_PlayerFirstController->GetName()
                : m_PlayerSecondController->GetName();
            ShowPassDeviceScreen(L"Промах! Передайте управление игроку: " + nextPlayer, AppScreen::Battle);
        }
        else
        {
            m_StatusLabel->SetText(L"Промах! Ход переходит к боту...");
        }
    }
    else
    {
        m_StatusLabel->SetText(result == ShotResult::Sunk ? L"Корабль потоплен! Дополнительный выстрел." : L"Попадание! Дополнительный выстрел.");
    }
}
void BattleshipApp::HandleRemotePlayersGridClick()
{
    const Coord cursorPos = m_Cursor.GetPosition();
    if (const std::optional rightCoord = ScreenToGridCoord(*m_RightGridWidget, cursorPos))
    {
        const CellState current = m_FieldSecond.GetCellState(*rightCoord);
        CellState next = CellState::Miss;
        if (current == CellState::Empty)
            next = CellState::Miss;
        else if (current == CellState::Miss)
            next = CellState::Hit;
        else if (current == CellState::Hit)
            next = CellState::Sunk;
        else
            next = CellState::Empty;
        m_FieldSecond.SetCellStateManual(*rightCoord, next);
        return;
    }
    if (const std::optional leftCoord = ScreenToGridCoord(*m_LeftGridWidget, cursorPos))
    {
        const CellState currentMark = m_RemoteLeftMarks[leftCoord->y][leftCoord->x];
        CellState nextMark = CellState::Miss;
        if (currentMark == CellState::Empty)
            nextMark = CellState::Miss;
        else if (currentMark == CellState::Miss)
            nextMark = CellState::Hit;
        else if (currentMark == CellState::Hit)
            nextMark = CellState::Sunk;
        else
            nextMark = CellState::Empty;
        m_RemoteLeftMarks[leftCoord->y][leftCoord->x] = nextMark;
    }
}
void BattleshipApp::HandleRemotePlayersMarkKey(KeyCode code)
{
    const Coord cursorPos = m_Cursor.GetPosition();
    CellState newState = CellState::Empty;
    if (code == m_Config.keys.markMiss)
        newState = CellState::Miss;
    else if (code == m_Config.keys.markHit)
        newState = CellState::Hit;
    else if (code == m_Config.keys.markSunk)
        newState = CellState::Sunk;
    if (const std::optional rightCoord = ScreenToGridCoord(*m_RightGridWidget, cursorPos))
    {
        m_FieldSecond.SetCellStateManual(*rightCoord, newState);
        return;
    }
    if (const std::optional leftCoord = ScreenToGridCoord(*m_LeftGridWidget, cursorPos))
        m_RemoteLeftMarks[leftCoord->y][leftCoord->x] = newState;
}
void BattleshipApp::HandleReplayViewEvent(KeyCode code)
{
    if (code == m_Config.keys.moveRight || code == m_Config.keys.altMoveRight)
    {
        if (m_ReplayStepIndex < m_CurrentReplay.actions.size())
        {
            ++m_ReplayStepIndex;
            RebuildReplayStateAtStep(m_ReplayStepIndex);
        }
    }
    else if (code == m_Config.keys.moveLeft || code == m_Config.keys.altMoveLeft)
    {
        if (m_ReplayStepIndex > 0)
        {
            --m_ReplayStepIndex;
            RebuildReplayStateAtStep(m_ReplayStepIndex);
        }
    }
}
void BattleshipApp::InitHarborSlots()
{
    static constexpr std::array<int16_t, TotalFleetShips> FleetSizes = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    m_HarborSlots.clear();
    for (int16_t len : FleetSizes)
        m_HarborSlots.push_back({ len, false });
}
void BattleshipApp::ClearRemoteLeftMarks() noexcept
{
    for (auto& row : m_RemoteLeftMarks)
        row.fill(CellState::Empty);
}
BattleField& BattleshipApp::GetCurrentSetupField() noexcept
{
    return (m_SetupPlayer == PlayerSlot::First) ? m_FieldFirst : m_FieldSecond;
}
void BattleshipApp::SyncSetupFields()
{
    RenderBattleFieldToWidget(GetCurrentSetupField(), *m_SetupGridWidget, true);
    RenderPlacementPreview();
    m_HarborFieldWidget->Clear(L' ', MakeAttributes(Color::DarkGray));
    for (size_t i = 0; i < m_HarborSlots.size(); ++i)
    {
        const HarborShipSlot& slot = m_HarborSlots[i];
        const bool isSelected = static_cast<int32_t>(i) == m_SelectedHarborIndex;
        for (int16_t d = 0; d < slot.length; ++d)
        {
            const Coord cellPos{ static_cast<int16_t>(1 + d * CellDisplayWidth), static_cast<int16_t>(i) };
            if (slot.isPlaced)
                m_HarborFieldWidget->SetCell(cellPos, m_Config.symbols.harborEmptySlot, MakeAttributes(Color::DarkGray));
            else if (isSelected)
                m_HarborFieldWidget->SetCell(cellPos, m_Config.symbols.shipDeck, MakeAttributes(Color::Yellow));
            else
                m_HarborFieldWidget->SetCell(cellPos, m_Config.symbols.shipDeck, MakeAttributes(Color::Green));
        }
    }
}
void BattleshipApp::SyncBattleFields()
{
    const bool isBattleRunning = (m_Screen == AppScreen::Battle);
    const bool leftActive = isBattleRunning && ((m_GameMode == GameMode::RemotePlayers) || (m_ActivePlayer == PlayerSlot::Second));
    const bool rightActive = isBattleRunning && ((m_GameMode == GameMode::RemotePlayers) || (m_ActivePlayer == PlayerSlot::First));

    m_LeftGridWidget->SetBorder(true, leftActive ? MakeAttributes(Color::Yellow) : MakeAttributes(Color::DarkGray));
    m_RightGridWidget->SetBorder(true, rightActive ? MakeAttributes(Color::Yellow) : MakeAttributes(Color::DarkGray));

    if (m_GameMode == GameMode::RemotePlayers)
    {
        RenderRemoteLeftFieldToWidget();
        RenderBattleFieldToWidget(m_FieldSecond, *m_RightGridWidget, false);
    }
    else
    {
        bool revealLeft = true;
        bool revealRight = (m_Screen == AppScreen::GameOver);

        if (m_GameMode == GameMode::HotSeat && isBattleRunning)
        {
            revealLeft = (m_ActivePlayer == PlayerSlot::First);
            revealRight = (m_ActivePlayer == PlayerSlot::Second);
        }

#if defined(_DEBUG) || !defined(NDEBUG)
        if (m_DebugRevealEnemy)
            revealRight = true;
#endif

        RenderBattleFieldToWidget(m_FieldFirst, *m_LeftGridWidget, revealLeft);
        RenderBattleFieldToWidget(m_FieldSecond, *m_RightGridWidget, revealRight);
    }

#if defined(_DEBUG) || !defined(NDEBUG)
    if (m_DebugShowBestTarget && isBattleRunning)
    {
        const bool targetIsRight = (m_GameMode == GameMode::RemotePlayers) || (m_ActivePlayer == PlayerSlot::First);
        const BattleField& targetModel = targetIsRight ? m_FieldSecond : m_FieldFirst;
        Field& targetWidget = targetIsRight ? *m_RightGridWidget : *m_LeftGridWidget;

        if (const std::optional<Coord> bestCell = targetModel.CalculateBestTarget())
        {
            const Coord localPos{ static_cast<int16_t>(bestCell->x * CellDisplayWidth), bestCell->y };
            const CHAR_INFO existing = targetWidget.GetCell(localPos);
            targetWidget.SetCell(localPos, existing.Char.UnicodeChar, MakeAttributes(Color::Black, Color::Cyan));
        }
    }
#endif
}
void BattleshipApp::RenderRemoteLeftFieldToWidget() const
{
    for (int16_t y = 0; y < BattleField::GridSize; ++y)
    {
        for (int16_t x = 0; x < BattleField::GridSize; ++x)
        {
            const Coord localPos{ static_cast<int16_t>(x * CellDisplayWidth), y };
            const CellState baseState = m_FieldFirst.GetCellState({ x, y });
            const CellState markState = m_RemoteLeftMarks[y][x];
            if (markState == CellState::Miss)
                m_LeftGridWidget->SetCell(localPos, m_Config.symbols.shotMiss, MakeAttributes(Color::DarkGray));
            else if (markState == CellState::Hit)
                m_LeftGridWidget->SetCell(localPos, m_Config.symbols.shotHit, MakeAttributes(Color::Yellow));
            else if (markState == CellState::Sunk)
                m_LeftGridWidget->SetCell(localPos, m_Config.symbols.shipSunk, MakeAttributes(Color::Red));
            else if (baseState == CellState::Ship)
                m_LeftGridWidget->SetCell(localPos, m_Config.symbols.shipDeck, MakeAttributes(Color::Green));
            else
                m_LeftGridWidget->SetCell(localPos, m_Config.symbols.seaWater, MakeAttributes(Color::Blue));
        }
    }
}
void BattleshipApp::RebuildReplayStateAtStep(size_t step)
{
    m_FieldFirst.Reset();
    m_FieldSecond.Reset();
    for (const Ship& s : m_CurrentReplay.player1Ships)
        m_FieldFirst.PlaceShip(s.bow, s.length, s.orientation);
    for (const Ship& s : m_CurrentReplay.player2Ships)
        m_FieldSecond.PlaceShip(s.bow, s.length, s.orientation);
    const size_t limit = std::min(step, m_CurrentReplay.actions.size());
    for (size_t i = 0; i < limit; ++i)
    {
        const ReplayAction& act = m_CurrentReplay.actions[i];
        if (act.shooterIndex == static_cast<uint8_t>(PlayerSlot::First))
            m_FieldSecond.ReceiveShot(act.target, m_CurrentReplay.player1Name, static_cast<int32_t>(i + 1));
        else
            m_FieldFirst.ReceiveShot(act.target, m_CurrentReplay.player2Name, static_cast<int32_t>(i + 1));
    }
    m_LeftGridWidget->SetBorder(true, MakeAttributes(Color::Cyan));
    m_RightGridWidget->SetBorder(true, MakeAttributes(Color::Cyan));
    RenderBattleFieldToWidget(m_FieldFirst, *m_LeftGridWidget, true);
    RenderBattleFieldToWidget(m_FieldSecond, *m_RightGridWidget, true);
}
void BattleshipApp::RenderGridHeadersWithHighlight(ConsoleRenderer& renderer, Coord gridOrigin, std::wstring_view title, bool isActiveField, std::optional<Coord> hoveredCell) const
{
    static constexpr std::wstring_view Letters = L"АБВГДЕЖЗИК";
    const uint16_t titleAttr = isActiveField ? MakeAttributes(Color::Yellow) : MakeAttributes(Color::Gray);
    renderer.DrawString({ gridOrigin.x, static_cast<int16_t>(gridOrigin.y - 3) }, title, titleAttr);
    for (int16_t x = 0; x < BattleField::GridSize; ++x)
    {
        const bool isColHighlighted = hoveredCell.has_value() && hoveredCell->x == x;
        const uint16_t colAttr = isColHighlighted ? MakeAttributes(Color::Black, Color::Yellow) : MakeAttributes(Color::Cyan);
        renderer.DrawChar({ static_cast<int16_t>(gridOrigin.x + x * CellDisplayWidth), static_cast<int16_t>(gridOrigin.y - 2) }, Letters[x], colAttr);
    }
    for (int16_t y = 0; y < BattleField::GridSize; ++y)
    {
        const bool isRowHighlighted = hoveredCell.has_value() && hoveredCell->y == y;
        const uint16_t rowAttr = isRowHighlighted ? MakeAttributes(Color::Black, Color::Yellow) : MakeAttributes(Color::Cyan);
        const std::wstring rowNum = std::to_wstring(y + 1);
        const int16_t offsetX = (y == BattleField::GridSize - 1) ? -3 : -2;
        renderer.DrawString({ static_cast<int16_t>(gridOrigin.x + offsetX), static_cast<int16_t>(gridOrigin.y + y) }, rowNum, rowAttr);
    }
}
void BattleshipApp::RenderBattleFieldToWidget(const BattleField& model, Field& widget, bool revealShips) const
{
    for (int16_t y = 0; y < BattleField::GridSize; ++y)
    {
        for (int16_t x = 0; x < BattleField::GridSize; ++x)
        {
            const Coord localPos{ static_cast<int16_t>(x * CellDisplayWidth), y };
            const CellState state = model.GetCellState({ x, y });
            switch (state)
            {
            case CellState::Empty:
                widget.SetCell(localPos, m_Config.symbols.seaWater, MakeAttributes(Color::Blue));
                break;
            case CellState::Ship:
                widget.SetCell(localPos, revealShips ? m_Config.symbols.shipDeck : m_Config.symbols.seaWater,
                    revealShips ? MakeAttributes(Color::Green) : MakeAttributes(Color::Blue));
                break;
            case CellState::Miss:
                widget.SetCell(localPos, m_Config.symbols.shotMiss, MakeAttributes(Color::DarkGray));
                break;
            case CellState::Hit:
                widget.SetCell(localPos, m_Config.symbols.shotHit, MakeAttributes(Color::Yellow));
                break;
            case CellState::Sunk:
                widget.SetCell(localPos, m_Config.symbols.shipSunk, MakeAttributes(Color::Red));
                break;
            }
        }
    }
}
void BattleshipApp::RenderPlacementPreview()
{
    if (m_SelectedHarborIndex == -1)
        return;
    const std::optional gridPos = ScreenToGridCoord(*m_SetupGridWidget, m_Cursor.GetPosition());
    if (!gridPos.has_value())
        return;
    const int16_t length = m_HarborSlots[m_SelectedHarborIndex].length;
    const bool valid = GetCurrentSetupField().CanPlaceShip(*gridPos, length, m_PlacementOrientation);
    const uint16_t previewAttr = valid ? MakeAttributes(Color::Cyan) : MakeAttributes(Color::Red);
    for (int16_t i = 0; i < length; ++i)
    {
        const int16_t gx = static_cast<int16_t>(gridPos->x + (m_PlacementOrientation == ShipOrientation::Horizontal ? i : 0));
        const int16_t gy = static_cast<int16_t>(gridPos->y + (m_PlacementOrientation == ShipOrientation::Vertical ? i : 0));
        if (BattleField::IsInsideGrid({ gx, gy }))
            m_SetupGridWidget->SetCell({ static_cast<int16_t>(gx * CellDisplayWidth), gy }, m_Config.symbols.placementGhost, previewAttr);
    }
}
void BattleshipApp::RenderShotLog(ConsoleRenderer& renderer) const
{
    const int16_t logX = static_cast<int16_t>(m_RightGridWidget->GetPosition().x + 24);
    const Coord logOrigin{ logX, 5 };
    renderer.DrawRect(logOrigin, { 33, 12 }, MakeAttributes(Color::DarkGray));
    renderer.DrawString({ static_cast<int16_t>(logX + 2), 5 }, m_Config.text.logBoxTitle, MakeAttributes(Color::Yellow));
    const size_t total = m_CurrentReplay.actions.size();
    const size_t visibleLimit = (m_Screen == AppScreen::ReplayView) ? m_ReplayStepIndex : total;
    const size_t startIdx = visibleLimit > 9 ? visibleLimit - 9 : 0;
    int16_t row = 0;
    for (size_t i = startIdx; i < visibleLimit; ++i)
    {
        const ReplayAction& act = m_CurrentReplay.actions[i];
        const std::wstring& shooter = (act.shooterIndex == static_cast<uint8_t>(PlayerSlot::First))
            ? m_CurrentReplay.player1Name
            : m_CurrentReplay.player2Name;
        std::wstring resText;
        uint16_t color = MakeAttributes(Color::Gray);
        if (act.result == ShotResult::Miss)
        {
            resText = m_Config.text.logMiss;
            color = MakeAttributes(Color::DarkGray);
        }
        else if (act.result == ShotResult::Hit)
        {
            resText = m_Config.text.logHit;
            color = MakeAttributes(Color::Yellow);
        }
        else if (act.result == ShotResult::Sunk)
        {
            resText = m_Config.text.logSunk;
            color = MakeAttributes(Color::Red);
        }
        std::wstring line = std::to_wstring(i + 1) + L". " + shooter.substr(0, 8) + L" " + BattleField::FormatCoord(act.target) + L" - " + resText;
        if (line.size() > 29)
            line.resize(29);
        renderer.DrawString({ static_cast<int16_t>(logX + 2), static_cast<int16_t>(7 + row) }, line, color);
        ++row;
    }
}

std::optional<Coord> BattleshipApp::ScreenToGridCoord(const Field& fieldWidget, Coord screenPos) const noexcept
{
    if (!fieldWidget.Contains(screenPos))
        return std::nullopt;
    const Coord origin = fieldWidget.GetPosition();
    const int16_t gx = static_cast<int16_t>((screenPos.x - origin.x) / CellDisplayWidth);
    const int16_t gy = static_cast<int16_t>(screenPos.y - origin.y);
    if (!BattleField::IsInsideGrid({ gx, gy }))
        return std::nullopt;
    return Coord{ gx, gy };
}

bool BattleshipApp::IsMoveKey(KeyCode code) const noexcept
{
    return code == m_Config.keys.moveUp || code == m_Config.keys.altMoveUp ||
        code == m_Config.keys.moveDown || code == m_Config.keys.altMoveDown ||
        code == m_Config.keys.moveLeft || code == m_Config.keys.altMoveLeft ||
        code == m_Config.keys.moveRight || code == m_Config.keys.altMoveRight;
}

bool BattleshipApp::IsKeyPressedAsync(KeyCode code) noexcept
{
    return (::GetAsyncKeyState(static_cast<int>(code)) & 0x8000) != 0;
}