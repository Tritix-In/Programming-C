#include "game.h"

/**
 * @brief Точка входа: инициализирует игру, запускает игровой цикл и освобождает ресурсы.
 */
int main(void)
{
    Game game;

    /* Инициализация игры */
    if (!game_init(&game))
        return 1;

    /* Подготовка интерфейса */
    ui_init();

    /* Запуск игрового цикла */
    game_start(&game);

    /* Завершение игры */
    game_end(&game);

    return 0;
}
