# Справочник функций MegaDungeon

Документ перечисляет основные функции публичного API. В исходниках `src/*.c` перед каждой реализацией также размещён Doxygen-комментарий `@brief`.

## 1. Game (`game.h`)

| Функция | Назначение |
|---|---|
| `game_init(Game *)` | Инициализация структуры и начального seed |
| `game_start(Game *)` | Главный цикл состояний игры |
| `game_update(Game *)` | Отрисовка и обработка одной команды |
| `game_process_action(Game *, UICommand)` | Обработка действия; возвращает `true`, если ход потрачен |
| `game_next_turn(Game *)` | Фаза монстров и увеличение счётчика хода |
| `game_check_state(Game *)` | Проверка смерти персонажа |
| `game_end(Game *)` | Завершение игры и освобождение подземелья |

Внутренние функции `game_current_floor()`, `game_chest_at()` и `game_use_lift()` используются только в `game.c`.

## 2. UI (`ui.h`)

- `ui_init()`, `ui_clear()`, `ui_shutdown()` — жизненный цикл консольного интерфейса.
- `ui_draw_main_menu()`, `ui_get_menu_choice()` — главное меню.
- `ui_get_input()` — чтение команды игрока.
- `ui_draw_game()` — отображение карты и сущностей.
- `ui_draw_dungeon_map()` — список этажей и точек перехода.
- `ui_draw_elevator_menu()` — подсказки для лифта.
- `ui_draw_inventory()` — список предметов, их характеристики и экипировка.
- `ui_get_inventory_choice()` — выбор предмета, `U` для снятия экипировки, `0` для выхода.
- `ui_get_equipment_slot_choice()` — выбор слота для снятия.
- `ui_get_item_action()` — экипировать, использовать или выбросить предмет.
- `ui_draw_stats()` — характеристики персонажа.
- `ui_show_message()` и `ui_wait_for_enter()` — сообщения и пауза.

UI отвечает за отображение и чтение ввода. Изменение игрового состояния выполняется в `game.c` и соответствующих логических модулях.

## 3. Dungeon (`dungeon.h`)

- `dungeon_init()` / `dungeon_free()` — создание и освобождение подземелья.
- `dungeon_get_floor()` — получение этажа по номеру.
- `dungeon_floor_seed()` — вычисление seed этажа.
- `dungeon_generate_floor()` — генерация этажа.
- `dungeon_go_down()` / `dungeon_go_up()` — переход по лестницам на уровне модели подземелья.
- `dungeon_floor_has_lift()` — правило размещения лифта.
- `dungeon_take_lift()` — проверка и выполнение перехода через лифт.
- `dungeon_next_lift_floor()` — поиск доступного этажа с лифтом.
- `floor_init()` / `floor_free()` — жизненный цикл этажа.
- `floor_generate_rooms()` / `floor_generate_corridors()` — геометрия уровня.
- `floor_place_start()` / `floor_place_stairs()` — старт, лестницы и лифт.
- `floor_is_reachable()` — проверка связности.
- `floor_find_free_position()` — выбор свободной клетки с продвижением seed.
- `floor_spawn_monsters()` / `floor_spawn_chests()` — размещение существ и добычи.

## 4. Map (`map.h`)

- `map_init()`, `map_free()`, `map_fill()` — память и заполнение карты.
- `map_is_inside()` — проверка координат.
- `map_tile_at()` / `map_tile_at_const()` — доступ к клетке.
- `map_set_tile()` — изменение типа клетки.
- `map_is_walkable()` — проверка проходимости.
- `map_has_line_of_sight()` — проверка прямой видимости.
- `map_update_visibility()` — обновление тумана войны.
- `map_is_visible()` / `map_is_explored()` — получение флагов видимости.
- `room_intersects()`, `room_contains()`, `room_center()` — геометрия комнат.

## 5. Player (`player.h`)

- `player_init()` — создание персонажа.
- `player_recalculate_stats()` — пересчёт итоговых характеристик с учётом экипировки.
- `player_take_damage()` / `player_heal()` — здоровье.
- `player_is_alive()` — проверка жизни.
- `player_get_exp_requirement()` — требование опыта для уровня.
- `player_add_experience()` / `player_level_up()` — развитие персонажа.
- `player_get_stats()` — получение снимка характеристик.

## 6. Monster (`monster.h`)

- `monster_init()` — создание монстра/босса.
- `monster_take_damage()` — получение урона.
- `monster_at()` — поиск живого монстра по координатам.
- `monster_is_adjacent()` — проверка соседства.
- `monster_boss_for_floor()` — выбор босса по этажу.
- `monster_turn()` — ход монстра; проверяет видимость и использует BFS для обхода препятствий.

## 7. Combat (`combat.h`)

- `combat_calculate_damage()` — расчёт урона.
- `combat_attack()` — атака игрока по монстру.
- `combat_monster_attack()` — расчёт атаки монстра.
- `combat_monster_phase()` — действия монстров за ход.
- `combat_reward_exp()` — награда опыта за убийство.

## 8. Item (`item.h`)

### Генерация
- `item_random_next()`, `item_random_range()`, `item_random_chance()` — детерминированный генератор.
- `item_roll_rarity()`, `item_type_name()`, `item_rarity_name()` — выбор и описание предметов.
- `item_generate()`, `item_generate_typed()`, `item_generate_potion()` — создание предметов.

### Инвентарь и экипировка
- `inventory_init()`, `inventory_is_full()` — состояние инвентаря.
- `inventory_add_item()` — атомарное добавление с учётом стека и вместимости.
- `inventory_remove_item()` — удаление заданного количества.
- `inventory_find_item()` / `inventory_find_item_const()` — поиск по ID.
- `item_use()` — использование расходуемого предмета.
- `item_type_to_slot()` — соответствие типа и слота.
- `equipment_equip()` — надевание и замена предмета.
- `equipment_unequip()` — снятие экипировки с возвратом в инвентарь.

### Сундуки
- `chest_roll_rarity()` / `chest_roll_loot_count()` — редкость и размер добычи.
- `chest_generate()` / `chest_generate_loot()` — создание сундука и добычи.
- `chest_generate_floor()` — генерация сундуков этажа.
- `chest_open()` — атомарный перенос всей добычи в инвентарь; при нехватке места сундук остаётся закрытым.

## 9. Результаты операций

Функции, изменяющие игровые данные, возвращают `ActionResult` или `bool`. Проверяйте результат операции до вывода сообщения об успехе. Основные коды `ActionResult` определены в `common.h`.
