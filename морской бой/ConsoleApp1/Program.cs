#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>

char field[10][10];

void clearInput(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) ;
}

void matrx(void)
{
    for (int i = 0; i < 10; i++)
        for (int j = 0; j < 10; j++)
            field[i][j] = '.';
}

void show(void)
{
    printf("    1 2 3 4 5 6 7 8 9 10\n");
    printf("   ......................\n");
    for (int i = 0; i < 10; i++)
    {
        printf("%2d |", i + 1);
        for (int j = 0; j < 10; j++)
            printf("%c ", field[i][j]);
        printf("|\n");
    }
    printf("   ......................\n");
}

void showHidden(void)
{
    printf("    1 2 3 4 5 6 7 8 9 10\n");
    printf("   ......................\n");
    for (int i = 0; i < 10; i++)
    {
        printf("%2d |", i + 1);
        for (int j = 0; j < 10; j++)
        {
            char c = field[i][j];
            if (c == 's') c = '.'; // корабли противнику не видны
            printf("%c ", c);
        }
        printf("|\n");
    }
    printf("   ......................\n");
}

void placeShip(void)
{
    int ships[] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };

    for (int s = 0; s < 10; s++)
    {
        show();
        int x, y, dir;

        while (1)
        {
            printf("\nКораблик размером %d. Введите x, y и направление (1-горизонт, 2-вертик): ", ships[s]);

            if (scanf_s("%d %d %d", &x, &y, &dir) != 3)
            {
                printf("Ошибка: нужны три числа!\n");
                clearInput();
                continue;
            }
            clearInput();

            if (dir < 1 || dir > 2 || x < 1 || x > 10 || y < 1 || y > 10)
            {
                printf("Ошибка: координаты 1-10, направление 1 или 2.\n");
                continue;
            }
            if ((dir == 1 && x + ships[s] - 1 > 10) || (dir == 2 && y + ships[s] - 1 > 10))
            {
                printf("Ошибка: корабль не помещается на поле!\n");
                continue;
            }

            int busy = 0;
            for (int k = 0; k < ships[s]; k++)
            {
                int cx = (dir == 1) ? x - 1 + k : x - 1;
                int cy = (dir == 1) ? y - 1 : y - 1 + k;
                if (field[cy][cx] != '.') { busy = 1; break; }
            }
            if (busy)
            {
                printf("Ошибка: здесь уже есть корабль!\n");
                continue;
            }
            break;
        }

        for (int k = 0; k < ships[s]; k++)
        {
            if (dir == 1) field[y - 1][x - 1 + k] = 's';
            else field[y - 1 + k][x - 1] = 's';
        }
    }
}

void play(void)
{
    int ships[] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    int total_ships = 0;
    for (int i = 0; i < 10; i++) total_ships += ships[i];

    int hits = 0;
    int x, y;

    while (hits < total_ships)
    {
        showHidden();
        printf("\nВыстрел (x y): ");

        if (scanf_s("%d %d", &x, &y) != 2)
        {
            printf("Ошибка: нужны два числа!\n");
            clearInput();
            continue;
        }
        clearInput();

        if (x < 1 || x > 10 || y < 1 || y > 10)
        {
            printf("Мимо поля! Нажмите Enter...\n");
            getchar();
            continue;
        }

        int cx = x - 1, cy = y - 1;

        if (field[cy][cx] == 's')
        {
            printf("ПОПАЛ! Нажмите Enter...\n");
            field[cy][cx] = 'X';
            hits++;
        }
        else if (field[cy][cx] == '.')
        {
            printf("МИМО! Нажмите Enter...\n");
            field[cy][cx] = 'o';
        }
        else
        {
            printf("Вы уже стреляли сюда! Нажмите Enter...\n");
        }
        getchar();
    }

    show();
    printf("\nПОБЕДА! Все корабли уничтожены.\n");
}

int main(void)
{
    system("chcp 1251 > nul");

    matrx();
    placeShip();
    play();

    return 0;
}
