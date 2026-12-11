#include "ui.h"
#include "game.h"
#include "dungeon.h"
#include "map.h"
#include "combat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static unsigned int game_seed = 12345u;
static unsigned int game_seed_sequence = 0u;



/**
 * @brief Возвращает указатель на текущий этаж или NULL при некорректном состоянии.
 */
static Floor *game_current_floor(Game *game)
{
    if (game == NULL || game->dungeon.floors == NULL ||
        game->dungeon.currentFloor < 0 ||
        game->dungeon.currentFloor >= game->dungeon.floorCount) {
        return NULL;
    }

    return &game->dungeon.floors[game->dungeon.currentFloor];
}

/**
 * @brief Находит сундук по координатам на заданном этаже.
 */
static Chest *game_chest_at(Floor *floor, int x, int y)
{
    if (floor == NULL) return NULL;

    for (int i = 0; i < floor->chestCount; ++i) {
        if (floor->chests[i].pos.x == x && floor->chests[i].pos.y == y) {
            return &floor->chests[i];
        }
    }
    return NULL;
}

/**
 * @brief Показывает доступные этажи и выполняет переход через лифт.
 */
static void game_use_lift(Game *game, Floor *currentFloor)
{
    char input[32];
    char *end = NULL;
    long targetNumber;
    int hasDestination = 0;

    if (game == NULL || currentFloor == NULL || !currentFloor->hasLift) {
        ui_show_message("На этом этаже нет лифта.");
        ui_wait_for_enter();
        return;
    }

    ui_draw_elevator_menu();
    printf("Доступные этажи: ");
    for (int i = 0; i < game->dungeon.floorCount; ++i) {
        const Floor *candidate = &game->dungeon.floors[i];
        if (candidate->isGenerated && candidate->isVisited && candidate->hasLift &&
            candidate->floorNumber != currentFloor->floorNumber) {
            printf("%d ", candidate->floorNumber);
            hasDestination = 1;
        }
    }

    if (!hasDestination) {
        printf("нет\n");
        ui_show_message("Пока нет других посещённых этажей с лифтом.");
        ui_wait_for_enter();
        return;
    }

    printf("\nВведите номер этажа (0 - отмена): ");
    fflush(stdout);
    if (fgets(input, sizeof(input), stdin) == NULL) return;

    targetNumber = strtol(input, &end, 10);
    while (end != NULL && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')) {
        ++end;
    }
    if (end == input || (end != NULL && *end != '\0') || targetNumber == 0) {
        ui_show_message("Некорректный ввод.");
        ui_wait_for_enter();
        return;
    }
    if (targetNumber < 1 || targetNumber > game->dungeon.floorCount) {
        ui_show_message("Некорректный номер этажа.");
        ui_wait_for_enter();
        return;
    }

    if (!dungeon_take_lift(&game->dungeon, (int)targetNumber)) {
        ui_show_message("Нельзя переместиться на выбранный этаж.");
        ui_wait_for_enter();
        return;
    }

    Floor *destination = game_current_floor(game);
    if (destination != NULL) {
        game->player.pos = destination->liftPosition;
        map_update_visibility(destination, game->player.pos, VIEW_RADIUS);
        ui_show_message("Вы воспользовались лифтом.");
        ui_wait_for_enter();
    }
}

/* Инициализация игры. */
/**
 * @brief Инициализирует структуру игры и задаёт начальное состояние.
 */
bool game_init(Game *game)
{
    if (game == NULL) return false;
    memset(game, 0, sizeof(Game));
    game_seed = (unsigned int)time(NULL);
    game->state = GAME_MENU;
    game->turn = 0;
    game->isRunning = true;
    game->dungeon.currentFloor = -1;
    return true;
}

/* Запуск игрового процесса. */
/**
 * @brief Выполняет главный цикл и переключает состояния игры.
 */
void game_start(Game *game)
{
    if (game == NULL) return;

    while (game->isRunning) {
        switch (game->state) {
            case GAME_MENU: {
                ui_draw_main_menu();
                UIMenuChoice choice = ui_get_menu_choice();

                switch (choice) {
                    case UI_MENU_NEW_GAME: {
                        game->turn = 0;
                        ++game_seed_sequence;
                        game_seed = (unsigned int)time(NULL) ^
                                    (unsigned int)clock() ^
                                    (game_seed_sequence * 2654435761u);
                        if (game_seed == 0u) game_seed = 1u;
                        dungeon_free(&game->dungeon);

                        if (!dungeon_init(&game->dungeon, game_seed) ||
                            !dungeon_generate_floor(&game->dungeon, 1)) {
                            ui_show_message("Не удалось создать подземелье.");
                            game->state = GAME_MENU;
                            dungeon_free(&game->dungeon);
                            break;
                        }

                        Floor *floor = dungeon_get_floor(&game->dungeon, 1);
                        if (floor == NULL ||
                            player_init(&game->player, "Knight",
                                        floor->startPosition.x,
                                        floor->startPosition.y) != RESULT_OK) {
                            dungeon_free(&game->dungeon);
                            ui_show_message("Не удалось создать персонажа.");
                            game->state = GAME_MENU;
                            break;
                        }

                        floor->isVisited = true;
                        game->state = GAME_PLAYING;
                        break;
                    }
                    case UI_MENU_CONTINUE:
                        ui_show_message("Сохранений нет");
                        ui_wait_for_enter();
                        break;
                    case UI_MENU_EXIT:
                        game->state = GAME_EXIT;
                        game->isRunning = false;
                        break;
                    case UI_MENU_INVALID:
                    default:
                        ui_show_message("Неверный выбор.");
                        ui_wait_for_enter();
                        break;
                }
                break;
            }

            case GAME_PLAYING:
                game_update(game);
                break;

            case GAME_INVENTORY: {
                ui_draw_inventory(&game->player);
                int itemCount = game->player.inventory.itemCount;
                int choiceItem = ui_get_inventory_choice(itemCount);

                if (choiceItem == 0) {
                    game->state = GAME_PLAYING;
                    break;
                }
                if (choiceItem == -2) {
                    int slot = ui_get_equipment_slot_choice();
                    if (slot >= 0) {
                        ActionResult unequipResult =
                            equipment_unequip(&game->player, (EquipmentSlot)slot);
                        if (unequipResult == RESULT_OK) {
                            ui_show_message("Предмет снят и помещён в инвентарь.");
                        } else if (unequipResult == RESULT_ERR_FULL) {
                            ui_show_message("В инвентаре нет места. Экипировка не изменена.");
                        } else if (unequipResult == RESULT_ERR_NOT_FOUND) {
                            ui_show_message("В выбранном слоте ничего не надето.");
                        } else {
                            ui_show_message("Не удалось снять предмет.");
                        }
                        ui_wait_for_enter();
                    }
                    game->state = GAME_PLAYING;
                    break;
                }
                if (choiceItem < 1 || choiceItem > itemCount) {
                    ui_show_message("Некорректный ввод.");
                    ui_wait_for_enter();
                    break;
                }

                Item *selectedItem = &game->player.inventory.items[choiceItem - 1];
                int action = ui_get_item_action(selectedItem);
                ActionResult result = RESULT_ERR_INVALID_ARG;

                switch (action) {
                    case 1:
                        result = equipment_equip(&game->player, selectedItem->id);
                        ui_show_message(result == RESULT_OK ?
                                        "Предмет экипирован." :
                                        "Не удалось экипировать предмет.");
                        ui_wait_for_enter();
                        break;
                    case 2:
                        result = item_use(&game->player, selectedItem->id);
                        ui_show_message(result == RESULT_OK ?
                                        "Предмет использован." :
                                        "Не удалось использовать предмет.");
                        ui_wait_for_enter();
                        break;
                    case 3:
                        result = inventory_remove_item(&game->player.inventory,
                                                       selectedItem->id, 1);
                        ui_show_message(result == RESULT_OK ?
                                        "Предмет выброшен." :
                                        "Не удалось выбросить предмет.");
                        ui_wait_for_enter();
                        break;
                    case 0:
                        break;
                    default:
                        ui_show_message("Некорректное действие.");
                        ui_wait_for_enter();
                        break;
                }
                game->state = GAME_PLAYING;
                break;
            }

            case GAME_DUNGEON_MAP:
                ui_draw_dungeon_map(&game->dungeon);
                ui_wait_for_enter();
                game->state = GAME_PLAYING;
                break;

            case GAME_GAME_OVER:
                ui_clear();
                ui_show_message("Вы погибли. Игра окончена.");
                ui_wait_for_enter();
                dungeon_free(&game->dungeon);
                game->state = GAME_MENU;
                break;

            case GAME_EXIT:
                game->isRunning = false;
                break;

            default:
                game->state = GAME_MENU;
                break;
        }
    }
}

/* Отрисовка текущего состояния и обработка одной команды игрока. */
/**
 * @brief Отрисовывает текущий экран, принимает и обрабатывает одну команду игрока.
 */
void game_update(Game *game)
{
    if (game == NULL) return;

    Floor *floor = game_current_floor(game);
    if (floor == NULL || !floor->isGenerated) return;

    ui_draw_game(game->turn, game->player.pos, floor);
    UICommand command = ui_get_input();
    bool turnSpent = game_process_action(game, command);

    if (turnSpent) {
        game_next_turn(game);
        game_check_state(game);
    }
}

/* Обработка команды игрока. true означает, что действие потратило ход. */
/**
 * @brief Обрабатывает игровую команду и сообщает, расходует ли она ход.
 */
bool game_process_action(Game *game, UICommand command)
{
    if (game == NULL) return false;

    Floor *floor = game_current_floor(game);
    if (floor == NULL || !floor->isGenerated) return false;

    switch (command) {
        case UI_CMD_MOVE_UP:
        case UI_CMD_MOVE_DOWN:
        case UI_CMD_MOVE_LEFT:
        case UI_CMD_MOVE_RIGHT: {
            Position nextPosition = game->player.pos;
            switch (command) {
                case UI_CMD_MOVE_UP:    nextPosition.y--; break;
                case UI_CMD_MOVE_DOWN:  nextPosition.y++; break;
                case UI_CMD_MOVE_LEFT:  nextPosition.x--; break;
                case UI_CMD_MOVE_RIGHT: nextPosition.x++; break;
                default: return false;
            }

            Monster *target = monster_at(floor->monsters, floor->monsterCount,
                                         nextPosition.x, nextPosition.y);
            if (target != NULL) {
                int damage = combat_attack(target, game->player.strength);
                char message[128];
                snprintf(message, sizeof(message), "Вы нанесли %d урона: %s (%d/%d HP).",
                         damage, target->name, target->hp, target->maxhp);
                ui_show_message(message);
                if (!target->alive) {
                    int experience = combat_reward_exp(target);
                    player_add_experience(&game->player, experience);
                    snprintf(message, sizeof(message), "%s повержен. Получено опыта: %d.",
                             target->name, experience);
                    ui_show_message(message);
                }
                ui_wait_for_enter();
                return true;
            }

            if (!map_is_walkable(floor, nextPosition.x, nextPosition.y)) {
                ui_show_message("Вы упёрлись в стену!");
                ui_wait_for_enter();
                return false;
            }

            game->player.pos = nextPosition;
            map_update_visibility(floor, game->player.pos, VIEW_RADIUS);
            return true;
        }

        case UI_CMD_INTERACT: {
            Tile *tile = map_tile_at(floor, game->player.pos.x, game->player.pos.y);
            Chest *chest = game_chest_at(floor, game->player.pos.x, game->player.pos.y);

            if (chest != NULL) {
                if (chest->isOpened) {
                    ui_show_message("Этот сундук уже открыт.");
                    ui_wait_for_enter();
                    return false;
                }

                ActionResult result = chest_open(chest, &game->player);
                if (result == RESULT_OK) {
                    ui_show_message("Вы открыли сундук и забрали добычу.");
                    ui_wait_for_enter();
                    return true;
                }
                if (result == RESULT_ERR_FULL) {
                    ui_show_message("В инвентаре недостаточно места. Сундук не изменён.");
                } else {
                    ui_show_message("Не удалось открыть сундук.");
                }
                ui_wait_for_enter();
                return false;
            }

            if (tile != NULL && tile->type == TILE_STAIRS_DOWN) {
                int newFloorNumber = floor->floorNumber + 1;
                /* Помечаем старый этаж до генерации: массив floors может realloc. */
                floor->isVisited = true;
                if (!dungeon_generate_floor(&game->dungeon, newFloorNumber)) {
                    ui_show_message("Ошибка генерации этажа.");
                    ui_wait_for_enter();
                    return false;
                }

                Floor *nextFloor = dungeon_get_floor(&game->dungeon, newFloorNumber);
                if (nextFloor == NULL) return false;

                game->dungeon.currentFloor = newFloorNumber - 1;
                nextFloor->isVisited = true;
                game->player.pos = nextFloor->stairsUp;
                map_update_visibility(nextFloor, game->player.pos, VIEW_RADIUS);
                ui_show_message("Вы спустились на следующий этаж!");
                ui_wait_for_enter();
                return true;
            }

            if (tile != NULL && tile->type == TILE_STAIRS_UP) {
                if (!dungeon_go_up(&game->dungeon)) return false;
                Floor *previousFloor = game_current_floor(game);
                if (previousFloor == NULL) return false;
                game->player.pos = previousFloor->stairsDown;
                map_update_visibility(previousFloor, game->player.pos, VIEW_RADIUS);
                ui_show_message("Вы поднялись на предыдущий этаж!");
                ui_wait_for_enter();
                return true;
            }

            if (tile != NULL && tile->type == TILE_LIFT) {
                game_use_lift(game, floor);
                return game->dungeon.currentFloor != floor->floorNumber - 1;
            }

            ui_show_message("Здесь нечего использовать.");
            ui_wait_for_enter();
            return false;
        }

        case UI_CMD_INVENTORY:
            game->state = GAME_INVENTORY;
            return false;
        case UI_CMD_STATS:
            ui_draw_stats(&game->player);
            ui_wait_for_enter();
            return false;
        case UI_CMD_MAP:
            game->state = GAME_DUNGEON_MAP;
            return false;
        case UI_CMD_BACK:
            game->state = GAME_MENU;
            return false;
        case UI_CMD_EXIT:
            game->state = GAME_EXIT;
            game->isRunning = false;
            return false;
        case UI_CMD_NONE:
        default:
            ui_show_message("Нет такой команды.");
            ui_wait_for_enter();
            return false;
    }
}

/* После действия игрока монстры выполняют свою фазу. */
/**
 * @brief Выполняет фазу монстров и увеличивает счётчик ходов.
 */
void game_next_turn(Game *game)
{
    if (game == NULL) return;

    game->turn++;
    Floor *floor = game_current_floor(game);
    if (floor == NULL) return;

    int totalDamage = combat_monster_phase(floor->monsters, floor->monsterCount,
                                           floor, game->player.pos.x,
                                           game->player.pos.y, game->player.defense,
                                           &game->player.health);
    if (totalDamage > 0) {
        char message[96];
        snprintf(message, sizeof(message), "Монстры нанесли вам %d урона. Здоровье: %d/%d.",
                 totalDamage, game->player.health, game->player.maxHealth);
        ui_show_message(message);
        ui_wait_for_enter();
    }
}

/* Проверка состояния персонажа. */
/**
 * @brief Проверяет состояние персонажа и переводит игру в GAME_OVER при смерти.
 */
void game_check_state(Game *game)
{
    if (game == NULL) return;
    if (!player_is_alive(&game->player)) {
        game->state = GAME_GAME_OVER;
    }
}

/* Завершение игры и освобождение ресурсов. */
/**
 * @brief Завершает игру и освобождает занятые ресурсы.
 */
void game_end(Game *game)
{
    if (game == NULL) return;
    game->isRunning = false;
    game->state = GAME_EXIT;
    dungeon_free(&game->dungeon);
    ui_shutdown();
}
