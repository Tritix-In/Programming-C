#include "ui.h"
#include "game.h"
#include "dungeon.h"
#include "map.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* Читает одну строку и удаляет остаток слишком длинного ввода. */
/**
 * @brief Безопасно считывает строку и удаляет остаток слишком длинного ввода.
 */
static bool ui_read_line(char *buffer, size_t capacity)
{
    size_t length;
    int ch;

    if (buffer == NULL || capacity < 2 || fgets(buffer, (int)capacity, stdin) == NULL) {
        return false;
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        return true;
    }

    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* discard */
    }
    return true;
}


//Инициализация интерфейса

/**
 * @brief Инициализирует консольный интерфейс.
 */
void ui_init(void){
    ui_clear();

    printf("====================================\n");
    printf("          MEGA DUNGEON              \n");
    printf("====================================\n\n");

}

//очистка экрана
/**
 * @brief Очищает консоль.
 */
void ui_clear(void){
    printf("\033[2J\033[H");
    fflush(stdout);
}

/**
 * @brief Отображает главное меню игры.
 */
void ui_draw_main_menu(void){

    ui_clear();

    printf("====================================\n");
    printf("          MEGA DUNGEON              \n");
    printf("====================================\n\n");

    printf("       1. Новая игра\n");
    printf("       2. Продолжить\n");
    printf("       3. Выход\n\n");

    printf("Выберите действие: ");
    fflush(stdout);

}

//Выбор в меню

/**
 * @brief Считывает и проверяет выбор в главном меню.
 */
UIMenuChoice ui_get_menu_choice(void)
{
    char input[32];
    char *end = NULL;
    long choice;

    if (!ui_read_line(input, sizeof(input))) return UI_MENU_EXIT;
    choice = strtol(input, &end, 10);
    while (end != NULL && isspace((unsigned char)*end)) ++end;
    if (end == input || (end != NULL && *end != '\0')) return UI_MENU_INVALID;

    switch (choice) {
        case 1: return UI_MENU_NEW_GAME;
        case 2: return UI_MENU_CONTINUE;
        case 3: return UI_MENU_EXIT;
        default: return UI_MENU_INVALID;
    }
}

/**
 * @brief Считывает команду управления игрока.
 */
UICommand ui_get_input(void)
{
    char input[32];
    size_t length;

    printf("\nКоманда: ");
    fflush(stdout);
    if (!ui_read_line(input, sizeof(input))) return UI_CMD_EXIT;

    length = strlen(input);
    if (length > 0 && input[length - 1] == '\n') input[--length] = '\0';
    if (length != 1) return UI_CMD_NONE;

    switch (input[0]) {
        case 'w': case 'W': return UI_CMD_MOVE_UP;
        case 's': case 'S': return UI_CMD_MOVE_DOWN;
        case 'a': case 'A': return UI_CMD_MOVE_LEFT;
        case 'd': case 'D': return UI_CMD_MOVE_RIGHT;
        case 'e': case 'E': return UI_CMD_INTERACT;
        case 'i': case 'I': return UI_CMD_INVENTORY;
        case 'c': case 'C': return UI_CMD_STATS;
        case 'm': case 'M': return UI_CMD_MAP;
        case 'b': case 'B': return UI_CMD_BACK;
        case 27: return UI_CMD_BACK;
        default: return UI_CMD_NONE;
    }
}

/**
 * @brief Выводит завершающее сообщение интерфейса.
 */
void ui_shutdown(void){
    printf("\nСпасибо за игру!\n");
}

/* =========================
   ПОСТОЯННОЕ ИГРОВОЕ ПОЛЕ
   ========================= */
// Символ отрисовки
/**
 * @brief Преобразует тип клетки карты в символ для отображения.
 */
static char ui_tile_to_char(TileType type)
{
    switch (type) {
        case TILE_WALL:       return '#';
        case TILE_DOOR:       return '+';
        case TILE_FLOOR:      return '.';
        case TILE_STAIRS_DOWN:return '>';
        case TILE_STAIRS_UP:  return '<';
        case TILE_LIFT:       return 'H';
        default:              return '?';
    }
}

/**
 * @brief Преобразует тип монстра в символ карты.
 */
static char ui_monster_to_char(const Monster *monster)
{
    if (monster == NULL) return '?';
    if (monster->boss > 0) return 'B';

    switch (monster->type) {
        case MONSTER_SKELETON: return 'S';
        case MONSTER_GOBLIN:   return 'G';
        case MONSTER_ORC:      return 'O';
        case MONSTER_SLIME:    return 'J';
        case MONSTER_BOSS:     return 'B';
        default:               return 'M';
    }
}

/**
 * @brief Отображает игровое поле, сущности и подсказки управления.
 */
void ui_draw_game(unsigned int turn, Position playerPosition, const Floor *floor)
{
    if (floor == NULL || floor->tiles == NULL) return;

    ui_clear();
    printf("====================================\n");
    printf("          MEGA DUNGEON              \n");
    printf("====================================\n");
    printf("Ход: %u\n", turn);
    printf("Этаж: %d\n", floor->floorNumber);
    printf("Координаты: X=%d Y=%d\n\n", playerPosition.x, playerPosition.y);

    for (int y = 0; y < floor->height; ++y) {
        for (int x = 0; x < floor->width; ++x) {
            const Tile *tile = map_tile_at_const(floor, x, y);
            if (tile == NULL) {
                putchar(' ');
                continue;
            }

            if (x == playerPosition.x && y == playerPosition.y) {
                putchar('@');
                continue;
            }

            if (!tile->visible) {
                putchar(tile->explored ? ui_tile_to_char(tile->type) : ' ');
                continue;
            }

            const Monster *monster = NULL;
            for (int i = 0; i < floor->monsterCount; ++i) {
                const Monster *candidate = &floor->monsters[i];
                if (candidate->alive && candidate->x == x && candidate->y == y) {
                    monster = candidate;
                    break;
                }
            }
            if (monster != NULL) {
                putchar(ui_monster_to_char(monster));
                continue;
            }

            const Chest *chest = NULL;
            for (int i = 0; i < floor->chestCount; ++i) {
                const Chest *candidate = &floor->chests[i];
                if (candidate->pos.x == x && candidate->pos.y == y) {
                    chest = candidate;
                    break;
                }
            }
            if (chest != NULL) {
                putchar(chest->isOpened ? 'o' : '$');
                continue;
            }

            putchar(ui_tile_to_char(tile->type));
        }
        putchar('\n');
    }

    printf("\n@ - Вы\n");
    printf("S - Скелет   G - Гоблин   O - Орк   J - Слизень\n");
    printf("B - Босс     $ - Закрытый сундук   o - Открытый сундук\n");
    printf("# - Стена    . - Пол    + - Дверь\n");
    printf("> - Лестница вниз   < - Лестница вверх   H - Лифт\n");
    printf("\nУПРАВЛЕНИЕ:\n");
    printf("W A S D - Движение / атака при столкновении с мобом\n");
    printf("E - Открыть сундук / лестница / лифт\n");
    printf("I - Инвентарь\n");
    printf("C - Характеристики\n");
    printf("M - Карта подземелья\n");
    printf("B - Главное меню\n");
}

/* =========================
   МЕНЮ ЛИФТА
   ========================= */

/**
 * @brief Отображает меню перемещения между лифтами.
 */
void ui_draw_elevator_menu(void)
{
    ui_clear();
    printf("====================================\n");
    printf("             ЛИФТ                   \n");
    printf("====================================\n\n");
    printf("Лифт позволяет перемещаться только между уже посещёнными этажами,\n");
    printf("на которых установлен лифт.\n\n");
}

/* =========================
   ИНВЕНТАРЬ
   ========================= */

/**
 * @brief Выводит характеристики и описание предмета.
 */
static void ui_print_item_stats(const Item *item)
{
    if (item == NULL) return;

    printf("    Тип: %s | Редкость: %s\n",
           item_type_name(item->type), item_rarity_name(item->rarity));
    if (item->damageBonus != 0) printf("    Урон: %+d\n", item->damageBonus);
    if (item->defenseBonus != 0) printf("    Защита: %+d\n", item->defenseBonus);
    if (item->healthBonus != 0) {
        printf(item->type == ITEM_POTION ? "    Восстановление HP: %+d\n"
                                         : "    Максимум HP: %+d\n",
               item->healthBonus);
    }
    if (item->agilityBonus != 0) printf("    Ловкость: %+d\n", item->agilityBonus);
    if (item->critBonus != 0.0f) {
        printf("    Критический шанс: %+.1f%%\n", item->critBonus * 100.0f);
    }
    if (item->description[0] != '\0') printf("    Описание: %s\n", item->description);
}

/**
 * @brief Отображает предметы инвентаря и надетую экипировку.
 */
void ui_draw_inventory(const Player *player)
{
    if (player == NULL) return;

    ui_clear();
    printf("====================================\n");
    printf("             ИНВЕНТАРЬ              \n");
    printf("====================================\n\n");

    const Inventory *inv = &player->inventory;
    printf("Вместимость: %d / %d\n\n", inv->itemCount, inv->capacity);
    if (inv->itemCount == 0) {
        printf("Инвентарь пуст.\n");
    } else {
        for (int i = 0; i < inv->itemCount; ++i) {
            const Item *item = &inv->items[i];
            printf("%d. %s", i + 1, item->name);
            if (item->quantity > 1) printf(" x%d", item->quantity);
            putchar('\n');
            ui_print_item_stats(item);
        }
    }

    printf("\n====================================\n");
    printf("             ЭКИПИРОВКА             \n");
    printf("====================================\n");
    static const char *const slotNames[SLOT_COUNT] = {
        "Оружие", "Броня", "Шлем", "Щит", "Аксессуар"
    };
    for (int slot = 0; slot < SLOT_COUNT; ++slot) {
        printf("%d. %s: ", slot + 1, slotNames[slot]);
        if (player->equipment.hasItem[slot]) {
            printf("%s\n", player->equipment.slots[slot].name);
            ui_print_item_stats(&player->equipment.slots[slot]);
        } else {
            printf("Нет\n");
        }
    }
    printf("\nВведите номер предмета для действий, U — снять экипировку, 0 — назад.\n");
}

/* Возвращает -2 для команды снятия экипировки и -1 при некорректном вводе. */
/**
 * @brief Считывает выбор предмета или команду снятия экипировки.
 */
int ui_get_inventory_choice(int itemCount)
{
    char input[64];
    char *end = NULL;
    long choice;

    printf("\nВыбор: ");
    fflush(stdout);
    if (!ui_read_line(input, sizeof(input))) return -1;

    if (input[0] == 'u' || input[0] == 'U') {
        size_t i = 1;
        while (input[i] != '\0' && isspace((unsigned char)input[i])) ++i;
        return input[i] == '\0' ? -2 : -1;
    }

    choice = strtol(input, &end, 10);
    while (end != NULL && isspace((unsigned char)*end)) ++end;
    if (end == input || (end != NULL && *end != '\0')) return -1;
    if (choice < 0 || choice > itemCount) return -1;
    return (int)choice;
}

/* Запрашивает слот экипировки, который игрок хочет снять. */
/**
 * @brief Считывает слот экипировки, который нужно снять.
 */
int ui_get_equipment_slot_choice(void)
{
    char input[32];
    char *end = NULL;
    long choice;

    printf("\nСнять какой слот? 1-Оружие 2-Броня 3-Шлем 4-Щит 5-Аксессуар (0 — назад): ");
    fflush(stdout);
    if (!ui_read_line(input, sizeof(input))) return -1;
    choice = strtol(input, &end, 10);
    while (end != NULL && isspace((unsigned char)*end)) ++end;
    if (end == input || (end != NULL && *end != '\0') || choice < 1 || choice > SLOT_COUNT) {
        return -1;
    }
    return (int)choice - 1;
}

/* Показывает доступные действия для выбранного предмета. */
/**
 * @brief Считывает действие для выбранного предмета.
 */
int ui_get_item_action(const Item *item)
{
    char input[32];
    char *end = NULL;
    long choice;

    if (item == NULL) return -1;
    printf("\nПредмет: %s\n", item->name);
    ui_print_item_stats(item);
    printf("\nДействия: 1 — экипировать, 2 — использовать, 3 — выбросить, 0 — назад: ");
    fflush(stdout);

    if (!ui_read_line(input, sizeof(input))) return -1;
    choice = strtol(input, &end, 10);
    while (end != NULL && isspace((unsigned char)*end)) ++end;
    if (end == input || (end != NULL && *end != '\0') || choice < 0 || choice > 3) {
        return -1;
    }

    if (choice == 1 && !item_is_equippable(item)) return -1;
    if (choice == 2 && !item->isUsable) return -1;
    return (int)choice;
}

/**
 * @brief Отображает характеристики персонажа.
 */
void ui_draw_stats(const Player *player)
{
    if (player == NULL) return;

    ui_clear();

    printf("====================================\n");
    printf("          ХАРАКТЕРИСТИКИ            \n");
    printf("====================================\n\n");

    printf("Имя: %s\n", player->name);
    printf("- Уровень: %d\n", player->level);
    printf("- Опыт: %d\n", player->experience);
    printf("- Здоровье: %d / %d\n", player->health, player->maxHealth);
    printf("- Сила: %d\n", player->strength);
    printf("- Защита: %d\n", player->defense);
    printf("- Ловкость: %d\n", player->agility);
    printf("- Шанс критического удара: %.0f%%\n",
        player->critChance * 100.0f);
}

/* =========================
   КАРТА ПОДЗЕМЕЛЬЯ
   ========================= */

/**
 * @brief Отображает список созданных и посещённых этажей.
 */
void ui_draw_dungeon_map(const Dungeon *dungeon)
{
    if (dungeon == NULL || dungeon->floors == NULL) return;
    ui_clear();

    printf("====================================\n");
    printf("          КАРТА ПОДЗЕМЕЛЬЯ          \n");
    printf("====================================\n\n");

    for (int i = 0; i < dungeon->floorCount; ++i) {
        const Floor *floor = &dungeon->floors[i];
        printf("Этаж № %d", floor->floorNumber);
        if (i == dungeon->currentFloor) printf("  @ (текущий)");
        else if (floor->isVisited) printf("  ✓ (посещён)");
        else printf("  ? (не посещён)");

        if (floor->stairsUp.x >= 0 && floor->stairsUp.y >= 0) printf("  < вверх");
        if (floor->stairsDown.x >= 0 && floor->stairsDown.y >= 0) printf("  > вниз");
        if (floor->hasLift) printf("  H лифт");
        putchar('\n');

        if (i < dungeon->floorCount - 1) printf("    |\n");
    }
}

/* =========================
   ВЫВОД СООБЩЕНИЯ
   ========================= */

/**
 * @brief Выводит игровое сообщение.
 */
void ui_show_message(const char *message)
{
    if (message == NULL)
        return;

    printf("\n%s\n", message);
    fflush(stdout);
}

/* =========================
   ОЖИДАНИЕ ENTER
   ========================= */

/**
 * @brief Ожидает нажатия Enter.
 */
void ui_wait_for_enter(void)
{
    char input[8];

    printf("\nНажмите Enter для продолжения...");
    fflush(stdout);

    (void)ui_read_line(input, sizeof(input));
}
