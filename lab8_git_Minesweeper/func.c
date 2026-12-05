#include <stdio.h>
#include <stdlib.h>
#include "func.h"

#define GREEN "\033[32m"
#define RESET "\033[0m"

// Нужна если захочу поменять то чем закрывается матрица
#define CLOSED '*'
#define MINE -1
int opened = 0;
int flags = 0;
// Выделяет память для создание матрицы, заполненную нулями
char **input_matrix(int rows, int cols) {

    char **matrix = calloc(rows, sizeof(char*));

    if (matrix == NULL) {
        printf("Ошибка выделения памяти!\n");
        return NULL;
    }

    for (int i = 0; i < rows; i++) {
        matrix[i] = calloc(cols, sizeof(char));

        if (matrix[i] == NULL) {
        printf("Ошибка выделения памяти!\n");
        return NULL;
        }
    }

    return matrix;
}

// Освобождает память, чтобы не было утечек в памяти
void free_matrix(char **matrix, int rows) {
    for (int i = 0; i < rows; i++) {
        free(matrix[i]);
    }
    free(matrix);
}

// По названию понятно что выводит матрицу
void print_num_matrix(char **matrix, int rows, int cols) {
    //Вывод нумерации столбцов
    printf("    ");
    for (int j = 0; j < cols; j++) {
        printf(GREEN "%3d" RESET " ", j);
    }
    printf("\n");
    // Вывод матрицы
    for (int i = 0; i < rows; i++) {
        // Вывод нумерации строк
        printf(GREEN "%3d" RESET " ", i);
        for (int j = 0; j < cols; j++) {
            printf("%3d ",matrix[i][j]);
        }
        printf("\n");
    }
    printf("\n");
}

// Заполняет матрицу звездочками
void init_visible(char **matrix, int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            matrix[i][j] = CLOSED;
        }
    }

}

// Делаем матрицу мин
void place_mines(char **hidden, int rows, int cols, int mines, int save_r, int save_c) {

    int k = 0;

    while (k < mines) {
        int r = rand() % rows;
        int c = rand() % cols;
        if (r == save_r && c == save_c) {
            continue;
        }
        if (hidden[r][c] == MINE) {
            continue;
        }
        else {
            hidden[r][c] = MINE;
            k++;
        }
    }
}

void print_char_matrix(char **matrix, int rows, int cols) {
    //Вывод нумерации столбцов
    printf("    ");
    for (int j = 0; j < cols; j++) {
        printf(GREEN "%3d" RESET " ", j);
    }
    printf("\n");
    // Вывод матрицы
    for (int i = 0; i < rows; i++) {
        // Вывод нумерации строк
        printf(GREEN "%3d" RESET " ", i);
        for (int j = 0; j < cols; j++) {
            printf("%3c ",matrix[i][j]);
        }
        printf("\n");
    }
    printf("\n");
}

int count_mines_around(char **hidden, int rows, int cols, int r, int c) {
    int cnt = 0;

    for (int di = -1; di < 2; di++) {
        for (int dj = -1; dj < 2; dj++) {
            if (di == 0 && dj == 0) {
                continue;   
            }

            int nr = r + di;
            int nc = c + dj;

            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) {
                continue;         
            }

            if (hidden[nr][nc] == MINE) {
                cnt++;
            }
        }
    }

return cnt;
}

int open_cell(char **hidden, char **matrix, int rows, int cols, int r, int c) {
    if (matrix[r][c] != '*') {
        return 0;
    }
    if (hidden[r][c] == MINE) {
        return 1;
    }

    int n = count_mines_around(hidden, rows, cols, r, c);
    matrix[r][c] = '0' + n;
    ++opened;

    if (n == 0) {
        for (int di = -1; di < 2; ++di) {
            for (int dj = -1; dj < 2; ++dj) {
                if (di == 0 && dj == 0) {
                    continue;
                }
                int nr = r + di;
                int nc = c + dj;

                if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) {
                    continue;
                }
                if (matrix[nr][nc] != '*') {
                    continue;
                }
                else {
                    open_cell(hidden, matrix, rows, cols, nr, nc);
                }
            }
        }
    }
return 0;
}

void all_open(char **matrix, char **hidden, int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (hidden[i][j] == MINE) {
                matrix[i][j] = 'M';
            } else if (matrix[i][j] == '*') {
                int n = count_mines_around(hidden, rows, cols, i, j);
                matrix[i][j] = '0' + n;
            }
        }
    }
}
