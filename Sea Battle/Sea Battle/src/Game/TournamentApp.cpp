#include "TournamentApp.h"

TournamentApp::TournamentApp(GameConfig config)
    : Application(true, L"Морской бой — Турнир")
    , m_Config(std::move(config))
{
}

void TournamentApp::SetCursorVisible(bool visible) noexcept
{
    m_Config.showCursor = visible;
    m_Cursor.SetVisible(visible);
}

void TournamentApp::SetSingleFieldMode(bool singleField) noexcept
{
    m_Config.tournamentSingleField = singleField;
    if (m_RightGridWidget)
        m_RightGridWidget->SetVisible(!singleField);
    UpdateLayout();
}

bool TournamentApp::OnInit()
{
    GetInput().SetMouseEnabled(m_Config.enableMouseInput);
    GetRenderer().SetFontSize(m_Config.fontWidth, m_Config.fontHeight);
    GetRenderer().SyncBufferToWindow();

    InitNameInputWidgets();
    InitBoardWidgets();
    InitDefaultFleets();
    UpdateLayout();

    m_Phase = TournamentPhase::EnterPlayer1Name;
    m_NameInputBox->SetValue(L"");
    m_NameInputBox->SetFocused(true);
    m_FocusedWidget = m_NameInputBox.get();

    m_Cursor = ConsoleCursor({ 10, 6 }, { 1, 1 });
    m_Cursor.SetVisible(m_Config.showCursor);
    return true;
}

void TournamentApp::InitNameInputWidgets()
{
    m_NameInputBox = std::make_unique<InputBox>(Coord{ 0, 0 }, 30, InputMode::Text, 18);
    m_BtnConfirmName = std::make_unique<Button>(Coord{ 0, 0 }, Coord{ 20, 3 }, L"ДАЛЕЕ", [this]()
        {
            ConfirmCurrentName();
        });
}

void TournamentApp::InitBoardWidgets()
{
    const Coord gridPixelSize{
        static_cast<int16_t>(BattleField::GridSize * CellDisplayWidth),
        BattleField::GridSize
    };

    m_LeftGridWidget = std::make_unique<Field>(Coord{ 0, 0 }, gridPixelSize, MakeAttributes(Color::Blue), true);
    m_LeftGridWidget->SetBorder(true, MakeAttributes(Color::Cyan));

    m_RightGridWidget = std::make_unique<Field>(Coord{ 0, 0 }, gridPixelSize, MakeAttributes(Color::Blue), true);
    m_RightGridWidget->SetBorder(true, MakeAttributes(Color::Cyan));
    m_RightGridWidget->SetVisible(!m_Config.tournamentSingleField);
}

void TournamentApp::UpdateLayout()
{
    const Coord screenSize = GetRenderer().GetSize();
    const int16_t centerX = static_cast<int16_t>(screenSize.x / 2);
    const int16_t centerY = static_cast<int16_t>(screenSize.y / 2);

    m_NameInputBox->SetPosition({ static_cast<int16_t>(centerX - 15), static_cast<int16_t>(centerY - 1) });
    m_BtnConfirmName->SetPosition({ static_cast<int16_t>(centerX - 10), static_cast<int16_t>(centerY + 3) });

    const int16_t gridWidth = static_cast<int16_t>(BattleField::GridSize * CellDisplayWidth);
    const int16_t totalHeight = 24;
    const int16_t startY = static_cast<int16_t>(std::max<int16_t>(4, (screenSize.y - totalHeight) / 2 + 2));

    if (m_Config.tournamentSingleField)
    {
        const int16_t singleStartX = static_cast<int16_t>(std::max<int16_t>(4, (screenSize.x - gridWidth) / 2));
        m_LeftGridWidget->SetPosition({ singleStartX, startY });
        return;
    }

    const int16_t gapBetweenGrids = std::min<int16_t>(
        m_Config.tournamentGridGap,
        static_cast<int16_t>(std::max<int16_t>(8, screenSize.x - gridWidth * 2 - 10)));

    const int16_t totalWidth = static_cast<int16_t>(gridWidth * 2 + gapBetweenGrids);
    const int16_t startX = static_cast<int16_t>(std::max<int16_t>(4, (screenSize.x - totalWidth) / 2));

    m_LeftGridWidget->SetPosition({ startX, startY });
    m_RightGridWidget->SetPosition({ static_cast<int16_t>(startX + gridWidth + gapBetweenGrids), startY });
}

void TournamentApp::InitDefaultFleets()
{
    static constexpr std::array<int16_t, TotalFleetShips> StandardFleet = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    m_LeftFleetStatus.clear();
    m_RightFleetStatus.clear();

    for (int16_t len : StandardFleet)
    {
        m_LeftFleetStatus.push_back({ len, false });
        m_RightFleetStatus.push_back({ len, false });
    }
}

void TournamentApp::ConfirmCurrentName()
{
    if (m_Phase == TournamentPhase::EnterPlayer1Name)
    {
        m_Player1Name = m_NameInputBox->GetValue().empty() ? L"Игрок 1" : m_NameInputBox->GetValue();

        if (m_Config.tournamentSingleField)
        {
            m_Phase = TournamentPhase::MatchBoard;
            m_NameInputBox->SetFocused(false);
            m_FocusedWidget = nullptr;

            m_LeftFieldModel.Reset();
            m_RightFieldModel.Reset();
            m_UndoHistory.clear();
            InitDefaultFleets();
            UpdateLayout();
            m_Cursor.SetPosition(m_LeftGridWidget->GetPosition());
            return;
        }

        m_Phase = TournamentPhase::EnterPlayer2Name;
        m_NameInputBox->SetValue(L"");
        m_NameInputBox->SetFocused(true);
        m_FocusedWidget = m_NameInputBox.get();
    }
    else if (m_Phase == TournamentPhase::EnterPlayer2Name)
    {
        m_Player2Name = m_NameInputBox->GetValue().empty() ? L"Игрок 2" : m_NameInputBox->GetValue();
        m_Phase = TournamentPhase::MatchBoard;
        m_NameInputBox->SetFocused(false);
        m_FocusedWidget = nullptr;

        m_LeftFieldModel.Reset();
        m_RightFieldModel.Reset();
        m_UndoHistory.clear();
        InitDefaultFleets();
        UpdateLayout();
        m_Cursor.SetPosition(m_LeftGridWidget->GetPosition());
    }
}

void TournamentApp::OnEvent(const Event& event)
{
    if (event.Is<Event::Resized>())
    {
        UpdateLayout();
        return;
    }

    if (const auto* mouseMove = event.GetIf<Event::MouseMoved>())
    {
        if (m_Config.enableMouseInput && GetRenderer().IsValidPosition(mouseMove->position))
            m_Cursor.SetPosition(mouseMove->position);
        return;
    }

    if (const auto* mouseClick = event.GetIf<Event::MouseButtonPressed>())
    {
        if (!m_Config.enableMouseInput || mouseClick->button != MouseButton::Left)
            return;

        if (GetRenderer().IsValidPosition(mouseClick->position))
            m_Cursor.SetPosition(mouseClick->position);

        if (m_Phase == TournamentPhase::EnterPlayer1Name || m_Phase == TournamentPhase::EnterPlayer2Name)
        {
            if (m_BtnConfirmName->Contains(mouseClick->position))
            {
                m_BtnConfirmName->OnClick();
            }
            else if (m_NameInputBox->Contains(mouseClick->position))
            {
                m_NameInputBox->SetFocused(true);
                m_FocusedWidget = m_NameInputBox.get();
            }
            return;
        }

        if (m_Phase == TournamentPhase::MatchBoard)
            HandleBoardClick();
        return;
    }

    const auto* key = event.GetIf<Event::KeyPressed>();
    if (key == nullptr)
        return;

    if (key->code == m_Config.keys.cancel)
    {
        Quit();
        return;
    }

    if (key->code == m_Config.keys.undoAction || key->code == m_Config.keys.altUndoAction)
    {
        UndoLastAction();
        return;
    }

    if (m_Phase == TournamentPhase::EnterPlayer1Name || m_Phase == TournamentPhase::EnterPlayer2Name)
    {
        if (key->code == m_Config.keys.actionPrimary)
        {
            ConfirmCurrentName();
            return;
        }

        if (m_FocusedWidget != nullptr)
            m_FocusedWidget->HandleEvent(event);
        return;
    }

    if (m_Phase == TournamentPhase::MatchBoard)
    {
        if (key->code == m_Config.keys.markClear ||
            key->code == m_Config.keys.markMiss ||
            key->code == m_Config.keys.markHit ||
            key->code == m_Config.keys.markSunk)
        {
            HandleBoardMarkKey(key->code);
            return;
        }

        if (key->code == m_Config.keys.actionPrimary || key->code == m_Config.keys.actionSecondary)
        {
            HandleBoardClick();
            return;
        }

        HandleCursorMovement(key->code);
    }
}

void TournamentApp::OnUpdate(float deltaTime)
{
    if (m_Phase == TournamentPhase::EnterPlayer1Name || m_Phase == TournamentPhase::EnterPlayer2Name)
    {
        m_NameInputBox->Update(deltaTime);
        m_BtnConfirmName->Update(deltaTime);
        return;
    }

    if (m_Config.enableShotAnimations)
        UpdateAnimations(deltaTime);

    SyncBoardWidgets();
}

void TournamentApp::OnRender(ConsoleRenderer& renderer)
{
    if (m_Phase == TournamentPhase::EnterPlayer1Name || m_Phase == TournamentPhase::EnterPlayer2Name)
    {
        const Coord inputPos = m_NameInputBox->GetPosition();
        const std::wstring prompt = (m_Phase == TournamentPhase::EnterPlayer1Name)
            ? L"Имя первого игрока:"
            : L"Имя второго игрока:";

        renderer.DrawString({ inputPos.x, static_cast<int16_t>(inputPos.y - 2) }, prompt, MakeAttributes(Color::Yellow));
        m_NameInputBox->Render(renderer);
        m_BtnConfirmName->Render(renderer);

        if (m_FocusedWidget == nullptr)
            m_Cursor.Render(renderer);
        return;
    }

    const Coord cursorPos = m_Cursor.GetPosition();
    const std::optional<Coord> leftHover = ScreenToGridCoord(*m_LeftGridWidget, cursorPos);
    const Coord leftOrigin = m_LeftGridWidget->GetPosition();

    renderer.DrawString({ leftOrigin.x, static_cast<int16_t>(leftOrigin.y - 3) }, m_Player1Name, MakeAttributes(Color::Yellow));
    RenderGridCoordinates(renderer, leftOrigin, leftHover);
    m_LeftGridWidget->Render(renderer);
    RenderVerticalFleetList(renderer, leftOrigin, m_LeftFleetStatus);

    if (!m_Config.tournamentSingleField)
    {
        const std::optional<Coord> rightHover = ScreenToGridCoord(*m_RightGridWidget, cursorPos);
        const Coord rightOrigin = m_RightGridWidget->GetPosition();

        renderer.DrawString({ rightOrigin.x, static_cast<int16_t>(rightOrigin.y - 3) }, m_Player2Name, MakeAttributes(Color::Yellow));
        RenderGridCoordinates(renderer, rightOrigin, rightHover);
        m_RightGridWidget->Render(renderer);
        RenderVerticalFleetList(renderer, rightOrigin, m_RightFleetStatus);
    }

    m_Cursor.Render(renderer);
}

void TournamentApp::HandleCursorMovement(KeyCode pressedCode) noexcept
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

void TournamentApp::HandleBoardClick()
{
    const Coord cursorPos = m_Cursor.GetPosition();

    auto cycleCell = [this](BattleField& model, std::vector<FleetStatusItem>& fleet, Coord gridPos, bool isLeft)
        {
            PushUndoState();

            const CellState current = model.GetCellState(gridPos);
            CellState next = CellState::Miss;

            if (current == CellState::Empty)
                next = CellState::Miss;
            else if (current == CellState::Miss)
                next = CellState::Hit;
            else if (current == CellState::Hit)
                next = CellState::Sunk;
            else
                next = CellState::Empty;

            if (next == CellState::Sunk)
                PromoteShipToSunk(model, gridPos);
            else
                model.SetCellStateManual(gridPos, next);

            RecalculateAndSortFleet(model, fleet);

            if (m_Config.enableShotAnimations && next != CellState::Empty)
            {
                const ShotAnimType animType = (next == CellState::Miss)
                    ? ShotAnimType::Miss
                    : (next == CellState::Hit ? ShotAnimType::Hit : ShotAnimType::Sunk);
                TriggerHitAnimation(isLeft, gridPos, animType);
            }
        };

    if (const std::optional<Coord> leftCoord = ScreenToGridCoord(*m_LeftGridWidget, cursorPos))
    {
        cycleCell(m_LeftFieldModel, m_LeftFleetStatus, *leftCoord, true);
        return;
    }

    if (!m_Config.tournamentSingleField)
    {
        if (const std::optional<Coord> rightCoord = ScreenToGridCoord(*m_RightGridWidget, cursorPos))
            cycleCell(m_RightFieldModel, m_RightFleetStatus, *rightCoord, false);
    }
}

void TournamentApp::HandleBoardMarkKey(KeyCode code)
{
    const Coord cursorPos = m_Cursor.GetPosition();

    CellState newState = CellState::Empty;
    if (code == m_Config.keys.markMiss)
        newState = CellState::Miss;
    else if (code == m_Config.keys.markHit)
        newState = CellState::Hit;
    else if (code == m_Config.keys.markSunk)
        newState = CellState::Sunk;

    auto applyMark = [this, newState](BattleField& model, std::vector<FleetStatusItem>& fleet, Coord gridPos, bool isLeft)
        {
            PushUndoState();

            if (newState == CellState::Sunk)
                PromoteShipToSunk(model, gridPos);
            else
                model.SetCellStateManual(gridPos, newState);

            RecalculateAndSortFleet(model, fleet);

            if (m_Config.enableShotAnimations && newState != CellState::Empty)
            {
                const ShotAnimType animType = (newState == CellState::Miss)
                    ? ShotAnimType::Miss
                    : (newState == CellState::Hit ? ShotAnimType::Hit : ShotAnimType::Sunk);
                TriggerHitAnimation(isLeft, gridPos, animType);
            }
        };

    if (const std::optional<Coord> leftCoord = ScreenToGridCoord(*m_LeftGridWidget, cursorPos))
    {
        applyMark(m_LeftFieldModel, m_LeftFleetStatus, *leftCoord, true);
        return;
    }

    if (!m_Config.tournamentSingleField)
    {
        if (const std::optional<Coord> rightCoord = ScreenToGridCoord(*m_RightGridWidget, cursorPos))
            applyMark(m_RightFieldModel, m_RightFleetStatus, *rightCoord, false);
    }
}

void TournamentApp::PromoteShipToSunk(BattleField& model, Coord origin) noexcept
{
    if (!BattleField::IsInsideGrid(origin))
        return;
    std::vector<Coord> sunkCells;
    model.SetCellStateManual(origin, CellState::Sunk);
    sunkCells.push_back(origin);
    static constexpr std::array<Coord, 4> Dirs = {
    Coord{ -1, 0 }, Coord{ 1, 0 }, Coord{ 0, -1 }, Coord{ 0, 1 }
    };
    for (Coord dir : Dirs)
    {
        int16_t cx = static_cast<int16_t>(origin.x + dir.x);
        int16_t cy = static_cast<int16_t>(origin.y + dir.y);
        while (BattleField::IsInsideGrid({ cx, cy }) && model.GetCellState({ cx, cy }) == CellState::Hit)
        {
            model.SetCellStateManual({ cx, cy }, CellState::Sunk);
            sunkCells.push_back({ cx, cy });
            cx = static_cast<int16_t>(cx + dir.x);
            cy = static_cast<int16_t>(cy + dir.y);
        }
    }
    if (!m_Config.autoMarkAroundSunk)
        return;
    for (Coord cell : sunkCells)
    {
        for (int16_t dy = -1; dy <= 1; ++dy)
        {
            for (int16_t dx = -1; dx <= 1; ++dx)
            {
                const Coord around{ static_cast<int16_t>(cell.x + dx), static_cast<int16_t>(cell.y + dy) };
                if (BattleField::IsInsideGrid(around) && model.GetCellState(around) == CellState::Empty)
                    model.SetCellStateManual(around, CellState::Miss);
            }
        }
    }
}
void TournamentApp::RecalculateAndSortFleet(const BattleField& model, std::vector<FleetStatusItem>& fleetStatus)
{
    for (FleetStatusItem& item : fleetStatus)
        item.isDestroyed = false;
    std::array<std::array<bool, BattleField::GridSize>, BattleField::GridSize> visited{};
    for (int16_t y = 0; y < BattleField::GridSize; ++y)
    {
        for (int16_t x = 0; x < BattleField::GridSize; ++x)
        {
            if (model.GetCellState({ x, y }) != CellState::Sunk || visited[y][x])
                continue;
            int16_t sunkLength = 0;
            int16_t cx = x;
            int16_t cy = y;
            if (x + 1 < BattleField::GridSize && model.GetCellState({ static_cast<int16_t>(x + 1), y }) == CellState::Sunk)
            {
                while (cx < BattleField::GridSize && model.GetCellState({ cx, cy }) == CellState::Sunk)
                {
                    visited[cy][cx] = true;
                    ++sunkLength;
                    ++cx;
                }
            }
            else
            {
                while (cy < BattleField::GridSize && model.GetCellState({ cx, cy }) == CellState::Sunk)
                {
                    visited[cy][cx] = true;
                    ++sunkLength;
                    ++cy;
                }
            }
            for (FleetStatusItem& item : fleetStatus)
            {
                if (!item.isDestroyed && item.length == sunkLength)
                {
                    item.isDestroyed = true;
                    break;
                }
            }
        }
    }
    std::sort(fleetStatus.begin(), fleetStatus.end(), [](const FleetStatusItem& a, const FleetStatusItem& b)
        {
            if (a.isDestroyed != b.isDestroyed)
                return !a.isDestroyed;
            return a.length > b.length;
        });
}
void TournamentApp::TriggerHitAnimation(bool isLeftField, Coord gridPos, ShotAnimType type)
{
    for (HitAnimation& existing : m_ActiveAnimations)
    {
        if (existing.isLeftField == isLeftField && existing.gridPos == gridPos)
        {
            existing.type = type;
            existing.elapsed = 0.0f;
            existing.duration = 0.28f;
            return;
        }
    }
    HitAnimation anim;
    anim.isLeftField = isLeftField;
    anim.gridPos = gridPos;
    anim.type = type;
    anim.elapsed = 0.0f;
    anim.duration = 0.28f;
    m_ActiveAnimations.push_back(anim);
}
void TournamentApp::UpdateAnimations(float deltaTime)
{
    for (size_t i = 0; i < m_ActiveAnimations.size();)
    {
        m_ActiveAnimations[i].elapsed += deltaTime;
        if (m_ActiveAnimations[i].elapsed >= m_ActiveAnimations[i].duration)
            m_ActiveAnimations.erase(m_ActiveAnimations.begin() + static_cast<ptrdiff_t>(i));
        else
            ++i;
    }
}
void TournamentApp::SyncBoardWidgets()
{
    RenderFieldModel(m_LeftFieldModel, *m_LeftGridWidget);
    RenderFieldModel(m_RightFieldModel, *m_RightGridWidget);
    if (m_Config.enableShotAnimations)
        RenderHitAnimations();
}
void TournamentApp::RenderFieldModel(const BattleField& model, Field& widget) const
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
            case CellState::Ship:
                widget.SetCell(localPos, m_Config.symbols.seaWater, MakeAttributes(Color::Blue));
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
void TournamentApp::RenderHitAnimations()
{
    for (const HitAnimation& anim : m_ActiveAnimations)
    {
        Field& widget = anim.isLeftField ? *m_LeftGridWidget : *m_RightGridWidget;
        const float progress = std::clamp(anim.elapsed / anim.duration, 0.0f, 1.0f);
        const Coord localPos{ static_cast<int16_t>(anim.gridPos.x * CellDisplayWidth), anim.gridPos.y };
        if (anim.type == ShotAnimType::Miss)
        {
            const Color c = (progress < 0.5f) ? Color::White : Color::Cyan;
            widget.SetCell(localPos, m_Config.symbols.shotMiss, MakeAttributes(c));
        }
        else if (anim.type == ShotAnimType::Hit)
        {
            const Color c = (progress < 0.5f) ? Color::White : Color::Yellow;
            widget.SetCell(localPos, m_Config.symbols.shotHit, MakeAttributes(c));
        }
        else
        {
            const Color c = (progress < 0.5f) ? Color::White : Color::Yellow;
            widget.SetCell(localPos, m_Config.symbols.shipSunk, MakeAttributes(c));
        }
    }
}
void TournamentApp::RenderGridCoordinates(ConsoleRenderer& renderer, Coord gridOrigin, std::optional<Coord> hoveredCell) const
{
    static constexpr std::wstring_view Letters = L"АБВГДЕЖЗИК";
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
void TournamentApp::RenderVerticalFleetList(ConsoleRenderer& renderer, Coord gridOrigin, const std::vector<FleetStatusItem>& fleetStatus) const
{
    const int16_t listStartY = static_cast<int16_t>(gridOrigin.y + BattleField::GridSize + 2);
    for (size_t i = 0; i < fleetStatus.size(); ++i)
    {
        const FleetStatusItem& item = fleetStatus[i];
        const int16_t drawY = static_cast<int16_t>(listStartY + static_cast<int16_t>(i));
        const uint16_t attr = item.isDestroyed ? MakeAttributes(Color::Red) : MakeAttributes(Color::Green);
        const wchar_t deckChar = item.isDestroyed ? L'×' : m_Config.symbols.shipDeck;
        for (int16_t d = 0; d < item.length; ++d)
            renderer.DrawChar({ static_cast<int16_t>(gridOrigin.x + d * CellDisplayWidth), drawY }, deckChar, attr);
    }
}
std::optional<Coord> TournamentApp::ScreenToGridCoord(const Field& fieldWidget, Coord screenPos) const noexcept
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
bool TournamentApp::IsMoveKey(KeyCode code) const noexcept
{
    return code == m_Config.keys.moveUp || code == m_Config.keys.altMoveUp ||
        code == m_Config.keys.moveDown || code == m_Config.keys.altMoveDown ||
        code == m_Config.keys.moveLeft || code == m_Config.keys.altMoveLeft ||
        code == m_Config.keys.moveRight || code == m_Config.keys.altMoveRight;
}
bool TournamentApp::IsKeyPressedAsync(KeyCode code) noexcept
{
    return (::GetAsyncKeyState(static_cast<int>(code)) & 0x8000) != 0;
}

void TournamentApp::PushUndoState()
{
    BoardSnapshot snapshot;
    for (int16_t y = 0; y < BattleField::GridSize; ++y)
    {
        for (int16_t x = 0; x < BattleField::GridSize; ++x)
        {
            snapshot.leftGrid[y][x] = m_LeftFieldModel.GetCellState({ x, y });
            snapshot.rightGrid[y][x] = m_RightFieldModel.GetCellState({ x, y });
        }
    }
    m_UndoHistory.push_back(snapshot);
}

void TournamentApp::UndoLastAction()
{
    if (m_UndoHistory.empty())
        return;

    const BoardSnapshot last = m_UndoHistory.back();
    m_UndoHistory.pop_back();

    RestoreFieldFromSnapshot(m_LeftFieldModel, last.leftGrid);
    RestoreFieldFromSnapshot(m_RightFieldModel, last.rightGrid);

    RecalculateAndSortFleet(m_LeftFieldModel, m_LeftFleetStatus);
    RecalculateAndSortFleet(m_RightFieldModel, m_RightFleetStatus);
    m_ActiveAnimations.clear();
}

void TournamentApp::RestoreFieldFromSnapshot(BattleField& model, const std::array<std::array<CellState, BattleField::GridSize>, BattleField::GridSize>& gridData)
{
    for (int16_t y = 0; y < BattleField::GridSize; ++y)
    {
        for (int16_t x = 0; x < BattleField::GridSize; ++x)
            model.SetCellStateManual({ x, y }, gridData[y][x]);
    }
}