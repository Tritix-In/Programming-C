#ifndef FUNC_H
#define FUNC_H
#define MINE -1
#define CLOSED '*'
// открытые клетки
extern int opened;
// поставленные флаги
extern int flags;
// Выделяет память для создание матрицы, заполненную нулями
char **input_matrix(int rows, int cols);

// Освобождает память, чтобы не было утечек в памяти
void free_matrix(char **matrix, int rows);

// По названию понятно что выводит матрицу
void print_num_matrix(char **matrix, int rows, int cols);

// Заполняет матрицу звездочками
void init_visible(char **matrix, int rows, int cols);

// Делаем матрицу мин
void place_mines(char **hidden, int rows, int cols, int mines, int save_r, int save_c);

void print_char_matrix(char **matrix, int rows, int cols);

int count_mines_around(char **hidden, int rows, int cols, int r, int c);


int open_cell(char **hidden, char **matrix, int rows, int cols, int r, int c);

void all_open(char **matrix, char **hidden, int rows, int cols);

#endif