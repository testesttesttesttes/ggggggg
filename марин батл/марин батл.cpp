#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <time.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

const int FIELD_SIZE = 10;
const int CELL_WIDTH = 5;
const int CELL_HEIGHT = 3;
const int BOARD_TOP_OFFSET = 4;
const int PLAYER_BOARD_LEFT = 4;
const int ENEMY_BOARD_LEFT = 60;
const int WINDOW_WIDTH = 120;
const int WINDOW_HEIGHT = 50;

const int CELL_EMPTY = 0;
const int CELL_SHIP = 1;
const int CELL_MISS = 2;
const int CELL_HIT = 3;

int playerBoard[FIELD_SIZE][FIELD_SIZE];
int enemyBoard[FIELD_SIZE][FIELD_SIZE];

int shipsLeft[5] = { 0, 4, 3, 2, 1 };
int selectedLength = 4;
char selectedDirection = 'd';

bool battleStarted = false;
bool gameFinished = false;
bool playingAgainstBot = true;
bool manualMode = false;
char statusMessage[256] = "Place your ships. Choose length, direction, click left board.";

int lastSelectedRow = -1;
int lastSelectedCol = -1;
bool lastSelectedOnPlayerBoard = false;

/* ---------- ОТЛАДКА ---------- */
void debugLog(const char* fmt, ...) {
    FILE* dbg = fopen("debug.log", "a");
    if (!dbg) return;
    va_list args;
    va_start(args, fmt);
    vfprintf(dbg, fmt, args);
    va_end(args);
    fclose(dbg);
}
/* ----------------------------- */

/* ---------- ВЫВОД ШИРОКИХ СТРОК ---------- */
void writeWideAt(int x, int y, const wchar_t* text) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD pos = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(h, pos);
    DWORD written = 0;
    WriteConsoleW(h, text, (DWORD)wcslen(text), &written, NULL);
}
/* ----------------------------------------- */

bool isInsideField(int row, int col) {
    return row >= 0 && row < FIELD_SIZE && col >= 0 && col < FIELD_SIZE;
}

void clearBoard(int board[FIELD_SIZE][FIELD_SIZE]) {
    for (int row = 0; row < FIELD_SIZE; row++) {
        for (int col = 0; col < FIELD_SIZE; col++) {
            board[row][col] = CELL_EMPTY;
        }
    }
}

void directionToDelta(char direction, int& deltaRow, int& deltaCol) {
    deltaRow = 0;
    deltaCol = 0;

    if (direction == 'w') deltaRow = -1;
    if (direction == 's') deltaRow = 1;
    if (direction == 'a') deltaCol = -1;
    if (direction == 'd') deltaCol = 1;
}

bool canPlaceShip(int board[FIELD_SIZE][FIELD_SIZE], int startRow, int startCol,
    int length, int deltaRow, int deltaCol) {
    for (int i = 0; i < length; i++) {
        int currentRow = startRow + i * deltaRow;
        int currentCol = startCol + i * deltaCol;

        if (!isInsideField(currentRow, currentCol)) {
            return false;
        }

        for (int checkRow = currentRow - 1; checkRow <= currentRow + 1; checkRow++) {
            for (int checkCol = currentCol - 1; checkCol <= currentCol + 1; checkCol++) {
                if (isInsideField(checkRow, checkCol)) {
                    if (board[checkRow][checkCol] != CELL_EMPTY) {
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

void placeShip(int board[FIELD_SIZE][FIELD_SIZE], int startRow, int startCol,
    int length, int deltaRow, int deltaCol) {
    for (int i = 0; i < length; i++) {
        int currentRow = startRow + i * deltaRow;
        int currentCol = startCol + i * deltaCol;
        board[currentRow][currentCol] = CELL_SHIP;
    }
}

void placeAllEnemyShips() {
    clearBoard(enemyBoard);

    int shipLengths[10] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    int directions[4][2] = { {1,0}, {0,1}, {-1,0}, {0,-1} };

    for (int shipIndex = 0; shipIndex < 10; shipIndex++) {
        int length = shipLengths[shipIndex];

        while (true) {
            int randomRow = rand() % FIELD_SIZE;
            int randomCol = rand() % FIELD_SIZE;
            int randomDirection = rand() % 4;

            int deltaRow = directions[randomDirection][0];
            int deltaCol = directions[randomDirection][1];

            if (canPlaceShip(enemyBoard, randomRow, randomCol, length, deltaRow, deltaCol)) {
                placeShip(enemyBoard, randomRow, randomCol, length, deltaRow, deltaCol);
                break;
            }
        }
    }
}

void moveCursorTo(int x, int y) {
    COORD position = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), position);
}

void setupConsoleWindow(HANDLE outputHandle) {
    SMALL_RECT windowSize = { 0, 0, WINDOW_WIDTH - 1, WINDOW_HEIGHT - 1 };
    SetConsoleWindowInfo(outputHandle, TRUE, &windowSize);

    COORD bufferSize = { WINDOW_WIDTH, WINDOW_HEIGHT };
    SetConsoleScreenBufferSize(outputHandle, bufferSize);
}

void clearScreen(HANDLE outputHandle) {
    CONSOLE_SCREEN_BUFFER_INFO screenInfo;
    if (!GetConsoleScreenBufferInfo(outputHandle, &screenInfo)) {
        return;
    }

    int visibleWidth = screenInfo.srWindow.Right - screenInfo.srWindow.Left + 1;
    int visibleHeight = screenInfo.srWindow.Bottom - screenInfo.srWindow.Top + 1;
    DWORD cellsWritten;

    COORD topLeft = { 0, 0 };

    FillConsoleOutputCharacter(outputHandle, ' ', visibleWidth * visibleHeight, topLeft, &cellsWritten);
    FillConsoleOutputAttribute(outputHandle, screenInfo.wAttributes, visibleWidth * visibleHeight, topLeft, &cellsWritten);
    SetConsoleCursorPosition(outputHandle, topLeft);
}

void drawBoard(int left, int top, int board[FIELD_SIZE][FIELD_SIZE], bool hideShips) {
    HANDLE outputHandle = GetStdHandle(STD_OUTPUT_HANDLE);

    /* Широкие буквы — гарантированно кириллица */
    const wchar_t columnLetters[FIELD_SIZE] = {
        L'А', L'Б', L'В', L'Г', L'Д', L'Е', L'Ж', L'З', L'И', L'К'
    };

    debugLog("[drawBoard] left=%d top=%d hideShips=%d\n", left, top, (int)hideShips);

    /* Буквы сверху: 5 визуальных колонок на ячейку — пробел, пробел, буква, пробел, пробел */
    for (int col = 0; col < FIELD_SIZE; col++) {
        wchar_t out[6];
        out[0] = L' ';
        out[1] = L' ';
        out[2] = columnLetters[col];
        out[3] = L' ';
        out[4] = L' ';
        out[5] = L'\0';
        writeWideAt(left + col * CELL_WIDTH, top - 1, out);
    }

    for (int row = 0; row < FIELD_SIZE; row++) {
        moveCursorTo(left - 3, top + row * CELL_HEIGHT + 1);
        printf("%2d ", row + 1);

        for (int col = 0; col < FIELD_SIZE; col++) {
            int cellValue = board[row][col];

            moveCursorTo(left + col * CELL_WIDTH, top + row * CELL_HEIGHT);
            printf("+---+");

            moveCursorTo(left + col * CELL_WIDTH, top + row * CELL_HEIGHT + 1);
            SetConsoleTextAttribute(outputHandle, FOREGROUND_INTENSITY);
            printf("|");

            WORD backgroundColor = FOREGROUND_INTENSITY;
            char fillCharacter = ' ';

            bool isLastSelected = false;
            if (manualMode && battleStarted) {
                if (lastSelectedRow == row && lastSelectedCol == col) {
                    bool isPlayerBoard = (left == PLAYER_BOARD_LEFT);
                    if (isPlayerBoard == lastSelectedOnPlayerBoard) {
                        isLastSelected = true;
                    }
                }
            }

            if (cellValue == CELL_SHIP) {
                if (!hideShips) {
                    backgroundColor = BACKGROUND_INTENSITY | FOREGROUND_INTENSITY;
                }
            }
            else if (cellValue == CELL_MISS) {
                backgroundColor = BACKGROUND_BLUE;
                fillCharacter = 'o';
            }
            else if (cellValue == CELL_HIT) {
                backgroundColor = BACKGROUND_RED;
                fillCharacter = 'X';
            }

            if (isLastSelected) {
                backgroundColor = BACKGROUND_GREEN | FOREGROUND_INTENSITY;
            }

            SetConsoleTextAttribute(outputHandle, backgroundColor | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
            printf(" %c ", fillCharacter);

            SetConsoleTextAttribute(outputHandle, FOREGROUND_INTENSITY);
            printf("|");
        }

        moveCursorTo(left, top + row * CELL_HEIGHT + 2);
        for (int col = 0; col < FIELD_SIZE; col++) {
            printf("+---+");
        }
    }

    SetConsoleTextAttribute(outputHandle, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

void drawInterface() {
    HANDLE outputHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    clearScreen(outputHandle);

    moveCursorTo(PLAYER_BOARD_LEFT, 1);
    printf("YOUR BOARD");
    moveCursorTo(ENEMY_BOARD_LEFT, 1);
    printf("ENEMY BOARD");

    drawBoard(PLAYER_BOARD_LEFT, BOARD_TOP_OFFSET, playerBoard, false);

    /* В режиме с ботом скрываем корабли врага, пока игра не закончена.
       В ручном режиме (рефери) показываем всё, как раньше. */
    bool hideEnemyShips = playingAgainstBot && !gameFinished;
    drawBoard(ENEMY_BOARD_LEFT, BOARD_TOP_OFFSET, enemyBoard, hideEnemyShips);

    debugLog("[drawInterface] bot=%d manual=%d battleStarted=%d gameFinished=%d hideEnemy=%d\n",
        (int)playingAgainstBot, (int)manualMode, (int)battleStarted,
        (int)gameFinished, (int)hideEnemyShips);

    int menuTop = BOARD_TOP_OFFSET + FIELD_SIZE * CELL_HEIGHT + 2;
    moveCursorTo(0, menuTop);

    if (!battleStarted) {
        printf("--- SHIP SELECTION (Click to choose) ---\n");
        for (int length = 1; length <= 4; length++) {
            if (length == selectedLength) {
                SetConsoleTextAttribute(outputHandle, BACKGROUND_GREEN | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
            }
            else {
                SetConsoleTextAttribute(outputHandle, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
            }
            moveCursorTo((length - 1) * 14, menuTop + 1);
            printf(" [%d] (left:%d) ", length, shipsLeft[length]);
        }
        SetConsoleTextAttribute(outputHandle, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        printf("\n\n");

        printf("--- DIRECTION (Click to choose) ---\n");
        const char* directionNames[4] = { "UP", "LEFT", "DOWN", "RIGHT" };
        char directionKeys[4] = { 'w', 'a', 's', 'd' };

        for (int i = 0; i < 4; i++) {
            if (directionKeys[i] == selectedDirection) {
                SetConsoleTextAttribute(outputHandle, BACKGROUND_BLUE | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
            }
            else {
                SetConsoleTextAttribute(outputHandle, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
            }
            moveCursorTo(i * 14, menuTop + 4);
            printf(" [%c] %s ", directionKeys[i], directionNames[i]);
        }
        SetConsoleTextAttribute(outputHandle, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        printf("\n\n");
    }
    else {
        if (manualMode) {
            printf("MANUAL MODE: Click cell, then press [1] Hit or [2] Miss\n\n\n");
        }
        else if (playingAgainstBot) {
            printf("BATTLE AGAINST BOT\n\n\n");
        }
    }

    moveCursorTo(0, menuTop + 7);
    printf("Status: %-60s\n", statusMessage);
}

int shootAtCell(int board[FIELD_SIZE][FIELD_SIZE], int row, int col) {
    if (board[row][col] == CELL_MISS || board[row][col] == CELL_HIT) {
        return -1;
    }

    if (board[row][col] == CELL_SHIP) {
        board[row][col] = CELL_HIT;
        return 1;
    }

    board[row][col] = CELL_MISS;
    return 0;
}

bool hasAliveShips(int board[FIELD_SIZE][FIELD_SIZE]) {
    for (int row = 0; row < FIELD_SIZE; row++) {
        for (int col = 0; col < FIELD_SIZE; col++) {
            if (board[row][col] == CELL_SHIP) {
                return true;
            }
        }
    }
    return false;
}

void enemyTurn() {
    while (true) {
        int randomRow = rand() % FIELD_SIZE;
        int randomCol = rand() % FIELD_SIZE;

        int result = shootAtCell(playerBoard, randomRow, randomCol);

        if (result == -1) {
            continue;
        }

        if (!hasAliveShips(playerBoard)) {
            strcpy(statusMessage, "=== YOU LOSE ===");
            gameFinished = true;
            drawInterface();
            return;
        }

        if (result == 1) {
            strcpy(statusMessage, "Bot hit! Bot moves again.");
            drawInterface();
            Sleep(400);
            enemyTurn();
            return;
        }
        else {
            strcpy(statusMessage, "Bot missed. Your turn.");
            drawInterface();
            return;
        }
    }
}

void applyManualMark(wchar_t key) {
    int* cell;
    if (lastSelectedOnPlayerBoard) {
        cell = &playerBoard[lastSelectedRow][lastSelectedCol];
    }
    else {
        cell = &enemyBoard[lastSelectedRow][lastSelectedCol];
    }

    if (*cell == CELL_MISS || *cell == CELL_HIT) {
        strcpy(statusMessage, "Already marked there.");
        return;
    }

    if (key == L'1') {
        *cell = CELL_HIT;
        strcpy(statusMessage, "Marked as HIT.");
    }
    else if (key == L'2') {
        *cell = CELL_MISS;
        strcpy(statusMessage, "Marked as MISS.");
    }

    lastSelectedRow = -1;
    lastSelectedCol = -1;
    lastSelectedOnPlayerBoard = false;
}

void handlePlayerClick(int clickX, int clickY) {
    if (gameFinished) {
        return;
    }

    debugLog("[click] x=%d y=%d battleStarted=%d manualMode=%d\n",
        clickX, clickY, (int)battleStarted, (int)manualMode);

    int menuTop = BOARD_TOP_OFFSET + FIELD_SIZE * CELL_HEIGHT + 2;

    if (!battleStarted) {
        if (clickY == menuTop + 1) {
            for (int length = 1; length <= 4; length++) {
                int buttonLeft = (length - 1) * 14;
                int buttonRight = buttonLeft + 14;
                if (clickX >= buttonLeft && clickX < buttonRight) {
                    selectedLength = length;
                    return;
                }
            }
        }

        if (clickY == menuTop + 4) {
            for (int i = 0; i < 4; i++) {
                int buttonLeft = i * 14;
                int buttonRight = buttonLeft + 14;
                if (clickX >= buttonLeft && clickX < buttonRight) {
                    selectedDirection = "wasd"[i];
                    return;
                }
            }
        }
    }

    int playerRow = (clickY - BOARD_TOP_OFFSET) / CELL_HEIGHT;
    int playerCol = (clickX - PLAYER_BOARD_LEFT) / CELL_WIDTH;
    bool clickedOnPlayerBoard = isInsideField(playerRow, playerCol)
        && clickX >= PLAYER_BOARD_LEFT
        && clickY >= BOARD_TOP_OFFSET
        && clickX < PLAYER_BOARD_LEFT + FIELD_SIZE * CELL_WIDTH
        && clickY < BOARD_TOP_OFFSET + FIELD_SIZE * CELL_HEIGHT;

    int enemyRow = (clickY - BOARD_TOP_OFFSET) / CELL_HEIGHT;
    int enemyCol = (clickX - ENEMY_BOARD_LEFT) / CELL_WIDTH;
    bool clickedOnEnemyBoard = isInsideField(enemyRow, enemyCol)
        && clickX >= ENEMY_BOARD_LEFT
        && clickY >= BOARD_TOP_OFFSET
        && clickX < ENEMY_BOARD_LEFT + FIELD_SIZE * CELL_WIDTH
        && clickY < BOARD_TOP_OFFSET + FIELD_SIZE * CELL_HEIGHT;

    if (!battleStarted && clickedOnPlayerBoard) {
        int length = selectedLength;

        if (shipsLeft[length] <= 0) {
            sprintf(statusMessage, "No ships of length %d left.", length);
            return;
        }

        int deltaRow, deltaCol;
        directionToDelta(selectedDirection, deltaRow, deltaCol);

        if (canPlaceShip(playerBoard, playerRow, playerCol, length, deltaRow, deltaCol)) {
            placeShip(playerBoard, playerRow, playerCol, length, deltaRow, deltaCol);
            shipsLeft[length]--;

            int totalLeft = shipsLeft[1] + shipsLeft[2] + shipsLeft[3] + shipsLeft[4];

            if (totalLeft == 0) {
                battleStarted = true;
                if (manualMode) {
                    strcpy(statusMessage, "All ships placed! Click cell, then 1=Hit / 2=Miss.");
                }
                else if (playingAgainstBot) {
                    strcpy(statusMessage, "All ships placed! Shoot at enemy board.");
                }
            }
            else {
                for (int i = 4; i >= 1; i--) {
                    if (shipsLeft[i] > 0) {
                        selectedLength = i;
                        break;
                    }
                }
                sprintf(statusMessage, "Ship placed. Next: length %d.", selectedLength);
            }
        }
        else {
            strcpy(statusMessage, "Cannot place ship here.");
        }
        return;
    }

    if (battleStarted && manualMode) {
        if (clickedOnPlayerBoard) {
            lastSelectedRow = playerRow;
            lastSelectedCol = playerCol;
            lastSelectedOnPlayerBoard = true;
            sprintf(statusMessage, "Cell (%d, %c) selected. Press 1=Hit / 2=Miss.", playerRow + 1, 'A' + playerCol);
        }
        else if (clickedOnEnemyBoard) {
            lastSelectedRow = enemyRow;
            lastSelectedCol = enemyCol;
            lastSelectedOnPlayerBoard = false;
            sprintf(statusMessage, "Cell (%d, %c) selected. Press 1=Hit / 2=Miss.", enemyRow + 1, 'A' + enemyCol);
        }
        return;
    }

    if (battleStarted && clickedOnEnemyBoard && playingAgainstBot) {
        int result = shootAtCell(enemyBoard, enemyRow, enemyCol);

        if (result == -1) {
            strcpy(statusMessage, "Already shot there.");
            return;
        }

        if (!hasAliveShips(enemyBoard)) {
            strcpy(statusMessage, "=== YOU WIN ===");
            gameFinished = true;
            return;
        }

        if (result == 1) {
            strcpy(statusMessage, "Hit! Shoot again.");
        }
        else {
            strcpy(statusMessage, "Miss! Bot moves...");
            drawInterface();
            Sleep(400);
            enemyTurn();
        }
        return;
    }
}

void showMainMenu(HANDLE outputHandle) {
    clearScreen(outputHandle);
    moveCursorTo(30, 10);
    printf("=== BATTLESHIP ===");
    moveCursorTo(30, 12);
    printf("Choose game mode:");
    moveCursorTo(30, 14);
    printf("[1] Play against Bot");
    moveCursorTo(30, 15);
    printf("[2] Manual mode (referee)");
    moveCursorTo(30, 17);
    printf("Press 1 or 2");
}

int main() {
    SetConsoleOutputCP(65001);
    srand((unsigned)time(NULL));

    /* очищаем старый лог */
    FILE* dbg = fopen("debug.log", "w");
    if (dbg) fclose(dbg);

    clearBoard(playerBoard);
    clearBoard(enemyBoard);

    HANDLE inputHandle = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE outputHandle = GetStdHandle(STD_OUTPUT_HANDLE);

    setupConsoleWindow(outputHandle);

    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(outputHandle, &cursorInfo);
    cursorInfo.bVisible = FALSE;
    SetConsoleCursorInfo(outputHandle, &cursorInfo);

    DWORD oldConsoleMode;
    GetConsoleMode(inputHandle, &oldConsoleMode);
    SetConsoleMode(inputHandle,
        (oldConsoleMode & ~ENABLE_QUICK_EDIT_MODE)
        | ENABLE_EXTENDED_FLAGS
        | ENABLE_MOUSE_INPUT
        | ENABLE_PROCESSED_INPUT);

    showMainMenu(outputHandle);

    bool modeSelected = false;
    while (!modeSelected) {
        INPUT_RECORD inputRecord;
        DWORD eventsRead;
        ReadConsoleInput(inputHandle, &inputRecord, 1, &eventsRead);

        if (inputRecord.EventType == KEY_EVENT && inputRecord.Event.KeyEvent.bKeyDown) {
            wchar_t pressedKey = inputRecord.Event.KeyEvent.uChar.UnicodeChar;
            if (pressedKey == L'1') {
                playingAgainstBot = true;
                manualMode = false;
                modeSelected = true;
            }
            else if (pressedKey == L'2') {
                playingAgainstBot = false;
                manualMode = true;
                modeSelected = true;
            }
        }
    }

    debugLog("[main] mode selected: bot=%d manual=%d\n", (int)playingAgainstBot, (int)manualMode);

    if (playingAgainstBot) {
        placeAllEnemyShips();
    }

    drawInterface();

    while (true) {
        INPUT_RECORD inputRecord;
        DWORD eventsRead;

        ReadConsoleInput(inputHandle, &inputRecord, 1, &eventsRead);

        if (inputRecord.EventType == MOUSE_EVENT) {
            MOUSE_EVENT_RECORD mouseEvent = inputRecord.Event.MouseEvent;

            bool isButtonClick = (mouseEvent.dwEventFlags == 0);
            bool isLeftButtonPressed = (mouseEvent.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) != 0;

            if (isButtonClick && isLeftButtonPressed) {
                int clickX = mouseEvent.dwMousePosition.X;
                int clickY = mouseEvent.dwMousePosition.Y;

                handlePlayerClick(clickX, clickY);
                drawInterface();
            }
        }
        else if (inputRecord.EventType == KEY_EVENT) {
            KEY_EVENT_RECORD keyEvent = inputRecord.Event.KeyEvent;

            if (!keyEvent.bKeyDown) {
                continue;
            }

            wchar_t pressedKey = towlower(keyEvent.uChar.UnicodeChar);

            debugLog("[key] vk=%d char=%d\n", (int)keyEvent.wVirtualKeyCode, (int)keyEvent.uChar.UnicodeChar);

            if (pressedKey == 27) {
                break;
            }

            if (battleStarted && manualMode && lastSelectedRow != -1) {
                if (pressedKey == L'1' || pressedKey == L'2') {
                    applyManualMark(pressedKey);
                    drawInterface();
                    continue;
                }
            }

            if (!battleStarted) {
                if (pressedKey >= L'1' && pressedKey <= L'4') {
                    selectedLength = (int)(pressedKey - L'0');
                }
                else if (pressedKey == L'w' || pressedKey == L'ц') {
                    selectedDirection = 'w';
                }
                else if (pressedKey == L'a' || pressedKey == L'ф') {
                    selectedDirection = 'a';
                }
                else if (pressedKey == L's' || pressedKey == L'ы') {
                    selectedDirection = 's';
                }
                else if (pressedKey == L'd' || pressedKey == L'в') {
                    selectedDirection = 'd';
                }
            }

            if (!gameFinished) {
                drawInterface();
            }
        }
    }

    SetConsoleMode(inputHandle, oldConsoleMode);
    cursorInfo.bVisible = TRUE;
    SetConsoleCursorInfo(outputHandle, &cursorInfo);

    return 0;
}