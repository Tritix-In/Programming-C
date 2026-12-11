#ifndef UI_H
#define UI_H
#include "dungeon.h"
#include "player.h"
#include "common.h"
// Команды игрока

typedef enum{
    UI_CMD_NONE,
    UI_CMD_MOVE_UP,
    UI_CMD_MOVE_DOWN,
    UI_CMD_MOVE_LEFT,
    UI_CMD_MOVE_RIGHT,
    UI_CMD_INTERACT,
    UI_CMD_INVENTORY,
    UI_CMD_STATS,
    UI_CMD_MAP,
    UI_CMD_BACK,
    UI_CMD_EXIT
} UICommand;

//Выбор в главном меню

typedef enum{
    UI_MENU_NEW_GAME,
    UI_MENU_CONTINUE,
    UI_MENU_EXIT,
    UI_MENU_INVALID
} UIMenuChoice;

//Функции интерфейса

void ui_init(void); //Подготовка интерфейса
void ui_clear(void); //	Очистка экрана

void ui_draw_main_menu(void); //	Показ главного меню

UIMenuChoice ui_get_menu_choice(void); //	Получение выбора меню

UICommand ui_get_input(void); //Получение команды игрока

void ui_shutdown(void); //	Завершение работы интерфейса

void ui_draw_elevator_menu(void);

void ui_draw_game(unsigned int turn,
                    Position playerPosition,
                    const Floor *floor);

void ui_draw_dungeon_map(const Dungeon *dungeon);

void ui_draw_stats(const Player *player);





/* Вспомогательные функции интерфейса */
void ui_show_message(const char *message);
void ui_wait_for_enter(void);

/* функции инвентаря */
void ui_draw_inventory(const Player *player);
int ui_get_inventory_choice(int itemCount);
/** @brief Запрашивает слот экипировки для снятия; возвращает -1 при отмене. */
int ui_get_equipment_slot_choice(void);
int ui_get_item_action(const Item *item);


#endif
