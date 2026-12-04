#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <ctype.h>
#include <wchar.h>
#include <wctype.h>

#define SIZE 10
#define CELL_W 5
#define CELL_H 3
#define OFFSET_Y 4
#define OFFSET_X_PLAYER 4
#define OFFSET_X_BOT 60

=#define WIN_W 120
#define WIN_H 50

int player_board[SIZE][SIZE];
int bot_board[SIZE][SIZE];

int ships_left[5];
int current_length = 4;
char current_dir = 'd';

bool in_battle = false;
bool game_over = false;
char status_text[256] = "Place your ships. Choose length, direction, click left board.";

bool inside(int r, int c) {
    return r >= 0 && r < SIZE && c >= 0 && c < SIZE;
}

void new_board(int board[SIZE][SIZE]) {
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            board[r][c] = 0;
}

bool can_place(int board[SIZE][SIZE], int r, int c, int len, int dr, int dc) {
    for (int i = 0; i < len; i++) {
        int nr = r + i * dr, nc = c + i * dc;
        if (!inside(nr, nc)) return false;
        for (int x = nr - 1; x <= nr + 1; x++) {
            for (int y = nc - 1; y <= nc + 1; y++) {
                if (inside(x, y) && board[x][y] != 0) return false;
            }
        }
    }
    return true;
}

void do_place(int board[SIZE][SIZE], int r, int c, int len, int dr, int dc) {
    for (int i = 0; i < len; i++)
        board[r + i * dr][c + i * dc] = 1;
}

void dir_to_delta(char dir, int& dr, int& dc) {
    dr = dc = 0;
    if (dir == 'w') dr = -1;
    else if (dir == 's') dr = 1;
    else if (dir == 'a') dc = -1;
    else if (dir == 'd') dc = 1;
}

void bot_place_all() {
    new_board(bot_board);
    int directions[4][2] = { {1,0},{0,1},{-1,0},{0,-1} };
    int lengths[10] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    for (int k = 0; k < 10; k++) {
        int len = lengths[k];
        while (true) {
            int r = rand() % SIZE;
            int c = rand() % SIZE;
            int d = rand() % 4;
            int dr = directions[d][0], dc = directions[d][1];
            if (can_place(bot_board, r, c, len, dr, dc)) {
                do_place(bot_board, r, c, len, dr, dc);
                break;
            }
        }
    }
}

void set_cursor(int x, int y) {
    COORD pos = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);
}

  void setup_console(HANDLE hOut) {
    SMALL_RECT windowSize = { 0, 0, WIN_W - 1, WIN_H - 1 };
    SetConsoleWindowInfo(hOut, TRUE, &windowSize);

    COORD bufferSize = { WIN_W, WIN_H };
    SetConsoleScreenBufferSize(hOut, bufferSize);
}

void clear_screen(HANDLE hOut) {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    DWORD count;
    DWORD cellCount;
    COORD homeCoords = { 0, 0 };

    if (!GetConsoleScreenBufferInfo(hOut, &csbi)) return;

    int width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    int height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
    cellCount = width * height;

    FillConsoleOutputCharacter(hOut, (TCHAR)' ', cellCount, homeCoords, &count);
    FillConsoleOutputAttribute(hOut, csbi.wAttributes, cellCount, homeCoords, &count);
    SetConsoleCursorPosition(hOut, homeCoords);
}

void draw_board_at(int x, int y, int board[SIZE][SIZE], bool hide_ships) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);

    set_cursor(x + 1, y - 1);
    for (int c = 0; c < SIZE; c++) printf("  %-3c", 'A' + c);

    for (int r = 0; r < SIZE; r++) {
        set_cursor(x - 3, y + r * CELL_H + 1);
        printf("%2d ", r + 1);

        for (int c = 0; c < SIZE; c++) {
            int v = board[r][c];

            set_cursor(x + c * CELL_W, y + r * CELL_H);
            printf("+---+");

            set_cursor(x + c * CELL_W, y + r * CELL_H + 1);

            SetConsoleTextAttribute(h, FOREGROUND_INTENSITY);
            printf("|");

            WORD bg_color = FOREGROUND_INTENSITY;
            WORD fg_color = FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
            char fill_char = ' ';

            if (v == 1) {
                if (!hide_ships) {
                    bg_color = BACKGROUND_INTENSITY | FOREGROUND_INTENSITY;
                    fill_char = ' ';
                }
                else {
                    bg_color = FOREGROUND_INTENSITY;
                }
            }
            else if (v == 2) {
                bg_color = BACKGROUND_BLUE;
                fill_char = 'o';
            }
            else if (v == 3) {
                bg_color = BACKGROUND_RED;
                fill_char = 'X';
            }

            SetConsoleTextAttribute(h, bg_color | fg_color);
            printf(" %c ", fill_char);

            SetConsoleTextAttribute(h, FOREGROUND_INTENSITY);
            printf("|");
        }

        set_cursor(x, y + r * CELL_H + 2);
        for (int c = 0; c < SIZE; c++) printf("+---+");
    }
    SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

void draw_ui() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    clear_screen(h);

    set_cursor(OFFSET_X_PLAYER, 1);
    printf("YOUR BOARD");
    set_cursor(OFFSET_X_BOT, 1);
    printf("ENEMY BOARD");

    draw_board_at(OFFSET_X_PLAYER, OFFSET_Y, player_board, false);
    draw_board_at(OFFSET_X_BOT, OFFSET_Y, bot_board, true);

    int menu_y = OFFSET_Y + SIZE * CELL_H + 2;

    set_cursor(0, menu_y);

    if (!in_battle) {
        printf("--- SHIP SELECTION (Click to choose) ---\n");
        for (int i = 1; i <= 4; i++) {
            if (i == current_length) {
                SetConsoleTextAttribute(h, BACKGROUND_GREEN | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
            }
            else {
                SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
            }
            set_cursor((i - 1) * 14, menu_y + 1);
            printf(" [%d] (left:%d) ", i, ships_left[i]);
        }
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        printf("\n\n");

        printf("--- DIRECTION (Click to choose) ---\n");
        for (int i = 0; i < 4; i++) {
            char d = "wasd"[i];
            const char* name = (d == 'w') ? "UP" : (d == 's') ? "DOWN" : (d == 'a') ? "LEFT" : "RIGHT";

            if (d == current_dir) {
                SetConsoleTextAttribute(h, BACKGROUND_BLUE | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
            }
            else {
                SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
            }
            set_cursor(i * 14, menu_y + 4);
            printf(" [%c] %s ", d, name);
        }
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        printf("\n\n");
    }
    else {
        printf("BATTLE IN PROGRESS\n\n\n");
    }

    set_cursor(0, menu_y + 7);
    printf("Status: %-60s\n", status_text);
}

int shoot_at(int board[SIZE][SIZE], int r, int c) {
    if (board[r][c] == 2 || board[r][c] == 3) return -1;
    if (board[r][c] == 1) { board[r][c] = 3; return 1; }
    board[r][c] = 2;
    return 0;
}

bool alive(int board[SIZE][SIZE]) {
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            if (board[r][c] == 1) return true;
    return false;
}
}

void bot_turn() {
    while (true) {
        int r = rand() % SIZE;
        int c = rand() % SIZE;
        int res = shoot_at(player_board, r, c);

        if (res == -1) continue;

        if (!alive(player_board)) {
            strcpy(status_text, "=== YOU LOSE ===");
            game_over = true;
            draw_ui();
            return;
        }

        if (res == 1) {
            strcpy(status_text, "Bot hit! Bot moves again.");
            draw_ui();
            Sleep(400);
            bot_turn();
            return;
        }
        else {
            strcpy(status_text, "Bot missed. Your turn.");
            draw_ui();
            return;
        }
    }
}

void handle_player_click(int px, int py) {
    if (game_over) return;

    int menu_y = OFFSET_Y + SIZE * CELL_H + 2;

    if (!in_battle) {
        if (py == menu_y + 1) {
            for (int i = 1; i <= 4; i++) {
                int start_x = (i - 1) * 14;
                if (px >= start_x && px < start_x + 14) {
                    current_length = i;
                    return;
                }
            }
        }
        if (py == menu_y + 4) {
            for (int i = 0; i < 4; i++) {
                int start_x = i * 14;
                if (px >= start_x && px < start_x + 14) {
                    current_dir = "wasd"[i];
                    return;
                }
            }
        }
    }

    int pr = (py - OFFSET_Y) / CELL_H;
    int pc = (px - OFFSET_X_PLAYER) / CELL_W;
    bool in_player = inside(pr, pc)
        && px >= OFFSET_X_PLAYER && py >= OFFSET_Y
        && px < OFFSET_X_PLAYER + SIZE * CELL_W
        && py < OFFSET_Y + SIZE * CELL_H;

    int br = (py - OFFSET_Y) / CELL_H;
    int bc = (px - OFFSET_X_BOT) / CELL_W;
    bool in_bot = inside(br, bc)
        && px >= OFFSET_X_BOT && py >= OFFSET_Y
        && px < OFFSET_X_BOT + SIZE * CELL_W
        && py < OFFSET_Y + SIZE * CELL_H;

    if (!in_battle && in_player) {
        int len = current_length;
        if (ships_left[len] <= 0) {
            sprintf(status_text, "No ships of length %d left.", len);
            return;
        }
        int dr, dc;
        dir_to_delta(current_dir, dr, dc);
        if (can_place(player_board, pr, pc, len, dr, dc)) {
            do_place(player_board, pr, pc, len, dr, dc);
            ships_left[len]--;
            int left = ships_left[1] + ships_left[2] + ships_left[3] + ships_left[4];
            if (left == 0) {
                in_battle = true;
                strcpy(status_text, "All ships placed! Shoot at enemy board.");
            }
            else {
                for (int i = 4; i >= 1; i--) {
                    if (ships_left[i] > 0) { current_length = i; break; }
                }
                sprintf(status_text, "Ship placed. Next: length %d.", current_length);
            }
        }
        else {
            strcpy(status_text, "Cannot place ship here.");
        }
        return;
    }

    if (in_battle && in_bot) {
        int res = shoot_at(bot_board, br, bc);
        if (res == -1) {
            strcpy(status_text, "Already shot there.");
            return;
        }
        if (!alive(bot_board)) {
            strcpy(status_text, "=== YOU WIN ===");
            game_over = true;
            return;
        }
        if (res == 1) {
            strcpy(status_text, "Hit! Shoot again.");
        }
        else {
            strcpy(status_text, "Miss! Bot moves...");
            draw_ui();
            Sleep(400);
            bot_turn();
        }
    }
}

int main() {
    SetConsoleOutputCP(65001);
    srand((unsigned)time(NULL));

    new_board(player_board);
    new_board(bot_board);
    for (int i = 0; i < 5; i++) ships_left[i] = 0;
    ships_left[4] = 1;
    ships_left[3] = 2;
    ships_left[2] = 3;
    ships_left[1] = 4;

    bot_place_all();

    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);


    setup_console(hOut);

    CONSOLE_CURSOR_INFO ci;
    GetConsoleCursorInfo(hOut, &ci);
    ci.bVisible = FALSE;
    SetConsoleCursorInfo(hOut, &ci);

    DWORD oldMode;
    GetConsoleMode(hIn, &oldMode);
    SetConsoleMode(hIn, (oldMode & ~ENABLE_QUICK_EDIT_MODE) | ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_PROCESSED_INPUT);

    draw_ui();

    while (true) {
        INPUT_RECORD rec;
        DWORD read;
        ReadConsoleInput(hIn, &rec, 1, &read);

        if (rec.EventType == MOUSE_EVENT) {
            MOUSE_EVENT_RECORD m = rec.Event.MouseEvent;
            if (m.dwEventFlags == 0 && (m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED)) {
                int px = m.dwMousePosition.X;
                int py = m.dwMousePosition.Y;
                handle_player_click(px, py);
                draw_ui();
            }
        }
        else if (rec.EventType == KEY_EVENT) {
            KEY_EVENT_RECORD k = rec.Event.KeyEvent;
            if (k.bKeyDown) {
                wchar_t wch = k.uChar.UnicodeChar;

                if (wch == 27) break;

                wchar_t lower = towlower(wch);

                if (lower >= L'1' && lower <= L'4') {
                    if (!in_battle) current_length = (int)(lower - L'0');
                }
                else if (lower == L'w') { if (!in_battle) current_dir = 'w'; }
                else if (lower == L'a') { if (!in_battle) current_dir = 'a'; }
                else if (lower == L's') { if (!in_battle) current_dir = 's'; }
                else if (lower == L'd') { if (!in_battle) current_dir = 'd'; }
                else if (lower == L'ц') { if (!in_battle) current_dir = 'w'; }
                else if (lower == L'ф') { if (!in_battle) current_dir = 'a'; }
                else if (lower == L'ы') { if (!in_battle) current_dir = 's'; }
                else if (lower == L'в') { if (!in_battle) current_dir = 'd'; }

                if (!game_over) draw_ui();
            }
        }
    }

    SetConsoleMode(hIn, oldMode);
    ci.bVisible = TRUE;
    SetConsoleCursorInfo(hOut, &ci);
    return 0;
}
