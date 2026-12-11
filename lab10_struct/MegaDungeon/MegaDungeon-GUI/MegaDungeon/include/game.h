#ifndef GAME_H
#define GAME_H

#include "ui.h"
#include "dungeon.h"
#include "player.h"

/* Главная структура игры.
   Полное определение добавим после появления
   структур Player и Dungeon.
*/
typedef struct{
    GameState state;
    unsigned int turn;
    bool isRunning;

    Player player;

    Dungeon dungeon;
} Game;

/* Инициализация игры.
   Возвращает false при ошибке.
*/
bool game_init(Game *game);

/* Запуск игрового процесса */
void game_start(Game *game);

/* Обновление игрового цикла */
void game_update(Game *game);

/* Обработка команды игрока.
   Возвращает true, если действие потратило ход.
*/
bool game_process_action(Game *game, UICommand command);

/* Обработка следующего хода */
void game_next_turn(Game *game);

/* Проверка состояния игры */
void game_check_state(Game *game);

/* Завершение игры и освобождение ресурсов */
void game_end(Game *game);

#endif // GAME_H
