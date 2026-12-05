#include <stdio.h>
#include <stdlib.h>
#include "func.h"
#include <time.h>
#include <stdbool.h>

// gcc main.c func.c -o main
// clang func.c main.c -omain

int main(void) {

    srand(time(NULL));

    int mines = 0;
    int rows = 0;
    int cols = 0;

    printf("\nПривет, это Minesweeper!\n\n");

    printf("Это сапер, думаю правила известны, у игрока 2 действия o-open, открывает клетку и f-flag, ставит флаг на координатах\nкоординаты считаются так, сначала строка, потом столбец\nвводятся через пробел Пример: o 0 1 или f 1 2\n");

    printf("\nВведите размеры поля, два числа: ");
    scanf("%d %d",&rows, &cols);
    printf("\n");
 
    printf("Сколько мин хочешь: ");
    scanf("%d", &mines);
    printf("\n");
    if (mines >= rows * cols) {
        printf("Слишком много мин для такого поля!\n");
        return 1;
    }

    if (mines <= 0) {
        printf("Хотя бы одна мина должна быть!\n");
        return 1;
    }

    if ((rows <= 0) || (cols <= 0)) {
        printf("Числа должны быть положительные и больше нуля!\n");
        return 1;
    }

    // Создание видимой матрицы
    char **matrix = input_matrix(rows, cols);
    if (matrix == NULL) return 1;

    init_visible(matrix, rows, cols);

    // Создание невидимой матрицы
    char **hidden = input_matrix(rows, cols);
    if (hidden == NULL) return 1;

    print_char_matrix(matrix, rows, cols);

    bool game = true;
    bool first = true;

    while (game) {
    char cmd;
    int r, c;

    printf("Введите действие и координаты: ");
    if (scanf(" %c %d %d", &cmd, &r, &c) != 3) {
        printf("Неверный ввод\n");
        continue;
    }
    printf("\n");

    if (r < 0 || r >= rows || c < 0 || c >= cols) {
        printf("Вне поля, попробуй ещё раз\n");
        continue;
    }

    switch (cmd) {
        case 'o':
        case 'O': {
            if (first) {
                place_mines(hidden, rows, cols, mines, r, c);
                first = false;
            }

            int res = open_cell(hidden, matrix, rows, cols, r, c);

            if (res == 1) {
                matrix[r][c] = 'M';
                print_char_matrix(matrix, rows, cols);
                printf("Бомба! Ты проиграл.\n");
                all_open(matrix, hidden, rows, cols);
                print_char_matrix(matrix, rows, cols);
                printf("Кол-во открытых клеток: %d\n",opened);
                printf("Кол-во поставленных флагов: %d\n",flags);
                printf("Кол-во оставшихся мин: %d\n", mines - flags - 1);
                free_matrix(matrix, rows);
                free_matrix(hidden, rows);

                game = false;
            } else {
                print_char_matrix(matrix, rows, cols);
                if (opened == (rows * cols - mines)) {
                    all_open(matrix, hidden, rows, cols);
                    print_char_matrix(matrix, rows, cols);
                    printf("Победа!\n");
                    printf("Кол-во открытых клеток: %d\n",opened);
                    printf("Кол-во поставленных флагов: %d\n",flags);
                    printf("Кол-во оставшихся мин: %d\n", 0);
                    free_matrix(matrix, rows);
                    free_matrix(hidden, rows);
                    game = false;
                    
                }
            }
            break;
        }

        case 'f':
        case 'F':
            if (first) {
                printf("Сначала открой клетку\n");
                break;
            }
            if (matrix[r][c] == '*') {
                matrix[r][c] = 'F';
                flags++;
            } else if (matrix[r][c] == 'F') {
                matrix[r][c] = '*';
                flags--;
            } else {
                printf("Нельзя поставить флаг на открытую клетку\n");
            }
            print_char_matrix(matrix, rows, cols);
            break;

        default:
            printf("Не корректный ввод, введите [o/f]\n");
            break;
    }
}
return 0;
}

