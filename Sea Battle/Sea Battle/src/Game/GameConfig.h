#pragma once
#include "../Core/Event.h"

struct KeyBindings
{
    KeyCode moveUp = KeyCode::Up;
    KeyCode altMoveUp = KeyCode::W;
    KeyCode moveDown = KeyCode::Down;
    KeyCode altMoveDown = KeyCode::S;
    KeyCode moveLeft = KeyCode::Left;
    KeyCode altMoveLeft = KeyCode::A;
    KeyCode moveRight = KeyCode::Right;
    KeyCode altMoveRight = KeyCode::D;

    KeyCode actionPrimary = KeyCode::Enter;
    KeyCode actionSecondary = KeyCode::Space;
    KeyCode rotateShip = KeyCode::R;
    KeyCode cancel = KeyCode::Escape;

    KeyCode markClear = KeyCode::Num1;
    KeyCode markMiss = KeyCode::Num2;
    KeyCode markHit = KeyCode::Num3;
    KeyCode markSunk = KeyCode::Num4;

    KeyCode debugRevealShips = KeyCode::F3;
    KeyCode debugBestCell = KeyCode::F4;

    KeyCode undoAction = KeyCode::Z;
    KeyCode altUndoAction = KeyCode::Backspace;
};

struct RenderSymbols
{
    wchar_t seaWater = L'·';
    wchar_t shipDeck = L'■';
    wchar_t shotMiss = L'•';
    wchar_t shotHit = L'#';
    wchar_t shipSunk = L'■';
    wchar_t placementGhost = L'■';
    wchar_t harborEmptySlot = L'·';
};

struct AnimationSettings
{
    bool enableShotAnimations = false;
    bool enableLabelGradient = false;
    float gradientSpeed = 1.5f;

    std::array<wchar_t, 3> missFrames = { L'○', L'·', L'•' };
    std::array<wchar_t, 3> hitFrames = { L'✦', L'✸', L'✖' };
    std::array<wchar_t, 3> sunkFrames = { L'✦', L'✸', L'█' };

    std::vector<Color> titleGradient = {
        Color::Cyan,
        Color::Cyan,
        Color::DarkCyan,
        Color::Blue,
        Color::DarkCyan
    };
};

struct LocalizationStrings
{
    // Заголовки
    std::wstring appTitle = L"Морской бой";
    std::wstring menuHeader = L"МОРСКОЙ БОЙ // ГЛАВНОЕ МЕНЮ";
    std::wstring modeSelectHeader = L"МОРСКОЙ БОЙ // ВЫБОР РЕЖИМА ИГРЫ";
    std::wstring settingsHeader = L"МОРСКОЙ БОЙ // НАСТРОЙКИ";
    std::wstring replayListHeader = L"МОРСКОЙ БОЙ // АРХИВ ПАРТИЙ";
    std::wstring replayViewHeader = L"ПРОСМОТР ПАРТИИ // ПОБЕДИТЕЛЬ: ";
    std::wstring setupHeaderPrefix = L"РАССТАНОВКА ФЛОТА // ";
    std::wstring battleHeader = L"МОРСКОЙ БОЙ // СРАЖЕНИЕ";
    std::wstring passDeviceHeader = L"СМЕНА ИГРОКА // ЭКРАН СКРЫТ";

    // Кнопки главного меню
    std::wstring btnNewGame = L"НАЧАТЬ ИГРУ";
    std::wstring btnReplays = L"ПРОСМОТР ПАРТИЙ";
    std::wstring btnSettings = L"НАСТРОЙКИ";
    std::wstring btnExit = L"ВЫХОД";

    // Кнопки выбора режима
    std::wstring btnModeVsBot = L"ПРОТИВ БОТА";
    std::wstring btnModeHotSeat = L"ДВА ИГРОКА (ОДИН ПК)";
    std::wstring btnModeRemotePlayers = L"ДВА ИГРОКА (РАЗНЫЕ ПК)";
    std::wstring btnBack = L"НАЗАД";
    std::wstring btnToMenu = L"В МЕНЮ";

    // Настройки
    std::wstring lblConsoleWidth = L"Ширина консоли:";
    std::wstring lblConsoleHeight = L"Высота консоли:";
    std::wstring lblBotDifficulty = L"Сложность бота:";
    std::wstring lblMatchRecording = L"Запись партий:";
    std::wstring recordingEnabledText = L"ВКЛЮЧЕНА";
    std::wstring recordingDisabledText = L"ВЫКЛЮЧЕНА";
    std::wstring btnApply = L"ПРИМЕНИТЬ";

    // Расстановка
    std::wstring lblYourWaters = L"ВАША АКВАТОРИЯ";
    std::wstring lblShipHarbor = L"БУХТА КОРАБЛЕЙ";
    std::wstring lblPlayerName = L"Имя командира:";
    std::wstring placeholderName = L"Введите имя...";
    std::wstring btnAutoPlace = L"АВТО";
    std::wstring btnClearFleet = L"ОЧИСТИТЬ";
    std::wstring btnConfirmSetup = L"ГОТОВО";

    // Бой и реплеи
    std::wstring btnRetreat = L"СДАТЬСЯ";
    std::wstring btnFinishRemoteMatch = L"ЗАВЕРШИТЬ БОЙ";
    std::wstring btnPrevReplay = L"ПРЕД.";
    std::wstring btnNextReplay = L"СЛЕД.";
    std::wstring btnWatchReplay = L"СМОТРЕТЬ";
    std::wstring logBoxTitle = L" ЖУРНАЛ ВЫСТРЕЛОВ ";
    std::wstring logMiss = L"Мимо";
    std::wstring logHit = L"Ранен!";
    std::wstring logSunk = L"УБИТ!";

    // Имена по умолчанию
    std::wstring defaultPlayer1Name = L"Игрок 1";
    std::wstring defaultPlayer2Name = L"Игрок 2";
    std::wstring defaultBotName = L"Адмирал ИИ";
    std::wstring remoteOpponentName = L"Соперник (другой ПК)";

    // Статусы и подсказки
    std::wstring hintControls = L"Мышь или WASD/Стрелки | Выбор: ЛКМ/Enter | Поворот: ПКМ/R | Назад: Esc";
    std::wstring statusMenuDefault = L"Выберите пункт меню курсором или мышью.";
    std::wstring statusSelectMode = L"Выберите режим сражения.";
    std::wstring statusSettings = L"Настройте параметры окна, сложность бота и запись партий.";
    std::wstring statusNoReplays = L"Сохранённых партий пока нет.";
    std::wstring statusSelectReplay = L"Выберите партию из списка для просмотра.";
    std::wstring statusSetupGuide = L"Выберите корабль в бухте (справа), поверните [R/ПКМ] и поставьте на поле.";
    std::wstring statusRemoteBattle = L"Два ПК: клик или [1] Мимо, [2] Ранен, [3] Убит, [0] Сброс. Своё поле слева.";
    std::wstring statusPassPressAny = L"Нажмите любую клавишу или кнопку мыши, когда игрок будет готов...";
};

struct GameConfig
{
    int16_t consoleWidth = 94;
    int16_t consoleHeight = 27;
    int16_t fontWidth = 8 * 2;
    int16_t fontHeight = 16 * 2;
    int16_t tournamentGridGap = 32;
    int32_t botDifficulty = 3;
    bool enableMatchRecording = false;
    bool enableMouseInput = true;
    bool showCursor = false;
    bool autoMarkAroundSunk = true;
    bool enableShotAnimations = false;
    bool tournamentSingleField = true;


    KeyBindings keys;
    RenderSymbols symbols;
    LocalizationStrings text;
    AnimationSettings animations;

    bool SaveToFile(std::string_view filePath = "config.ini") const;
    bool LoadFromFile(std::string_view filePath = "config.ini");
};