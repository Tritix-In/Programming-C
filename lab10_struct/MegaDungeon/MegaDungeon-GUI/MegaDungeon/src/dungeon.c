#include "dungeon.h"

#include <stdlib.h>
#include <limits.h>

/* =========================
   ВНУТРЕННИЕ ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
   =========================
   Они static, поэтому не видны из других .c файлов.
*/

/* Простой детерминированный генератор случайных чисел (LCG).
   Мы не используем rand(), чтобы:
   - генерация этажа зависела только от его seed;
   - одинаковый seed всегда давал одинаковую карту;
   - разные модули не мешали друг другу общим глобальным состоянием rand().

   Функция обновляет *state и возвращает псевдослучайное значение. */
/**
 * @brief Продвигает внутреннее состояние генератора подземелья.
 */
static unsigned int rng_next(unsigned int *state)
{
    /* Константы из Numerical Recipes (классический LCG). */
    *state = (*state * 1664525u) + 1013904223u;
    return *state;
}

/* Возвращает случайное число в диапазоне [min, max] включительно.
   Если min > max - меняет их местами. */
/**
 * @brief Возвращает псевдослучайное число в заданном диапазоне.
 */
static int rng_range(unsigned int *state, int min, int max)
{
    unsigned int value;
    int temp;
    int range;

    if (state == NULL) {
        return min;
    }

    if (min > max) {
        temp = min;
        min = max;
        max = temp;
    }

    range = max - min + 1;
    value = rng_next(state);
    return min + (int)(value % (unsigned int)range);
}

/* Увеличивает массив этажей при необходимости.
   Новый capacity растёт в 2 раза, чтобы не делать realloc на каждый этаж. */
/**
 * @brief Увеличивает вместимость массива этажей.
 */
static bool dungeon_reserve_floors(Dungeon *dungeon, int needed)
{
    int new_capacity;
    Floor *new_floors;

    if (dungeon == NULL || needed <= 0) {
        return false;
    }

    if (dungeon->capacity >= needed) {
        return true;
    }

    new_capacity = dungeon->capacity;
    if (new_capacity <= 0) {
        new_capacity = 4;
    }
    while (new_capacity < needed) {
        if (new_capacity > INT_MAX / 2) {
            new_capacity = needed;
            break;
        }
        new_capacity *= 2;
    }
    if ((size_t)new_capacity > SIZE_MAX / sizeof(Floor)) {
        return false;
    }

    new_floors = (Floor *)realloc(dungeon->floors, (size_t)new_capacity * sizeof(Floor));
    if (new_floors == NULL) {
        return false;
    }

    dungeon->floors = new_floors;
    dungeon->capacity = new_capacity;
    return true;
}

/* Вырезает комнату: делает клетки внутри прямоугольника полом.
   Предполагается, что координаты уже проверены. */
/**
 * @brief Вырезает прямоугольную комнату на карте.
 */
static void floor_carve_room(Floor *floor, const Room *room)
{
    int y;
    int x;

    if (floor == NULL || room == NULL) {
        return;
    }

    for (y = room->y; y < room->y + room->height; y++) {
        for (x = room->x; x < room->x + room->width; x++) {
            map_set_tile(floor, x, y, TILE_FLOOR);
        }
    }
}

/* Вырезает горизонтальный коридор шириной 1 клетка.
   Оставляет существующие лестницы/двери/лифты нетронутыми. */
/**
 * @brief Вырезает горизонтальный коридор.
 */
static void floor_carve_horizontal_corridor(Floor *floor, int x1, int x2, int y)
{
    int from;
    int to;
    int x;

    if (floor == NULL) {
        return;
    }

    from = x1 < x2 ? x1 : x2;
    to = x1 < x2 ? x2 : x1;

    for (x = from; x <= to; x++) {
        Tile *tile = map_tile_at(floor, x, y);

        if (tile == NULL) {
            continue;
        }

        /* Не затираем специальные клетки, если коридор проходит через них. */
        if (tile->type == TILE_WALL) {
            tile->type = TILE_FLOOR;
        }
    }
}

/* Вырезает вертикальный коридор шириной 1 клетка. */
/**
 * @brief Вырезает вертикальный коридор.
 */
static void floor_carve_vertical_corridor(Floor *floor, int y1, int y2, int x)
{
    int from;
    int to;
    int y;

    if (floor == NULL) {
        return;
    }

    from = y1 < y2 ? y1 : y2;
    to = y1 < y2 ? y2 : y1;

    for (y = from; y <= to; y++) {
        Tile *tile = map_tile_at(floor, x, y);

        if (tile == NULL) {
            continue;
        }

        if (tile->type == TILE_WALL) {
            tile->type = TILE_FLOOR;
        }
    }
}

/* Вырезает L-образный коридор между двумя точками.
   Случайно выбираем порядок: сначала горизонталь, потом вертикаль, или наоборот.
   Это даёт немного больше разнообразия при одинаковой логике. */
/**
 * @brief Соединяет две комнаты L-образным коридором.
 */
static void floor_carve_corridor(Floor *floor, Position from, Position to, unsigned int *rng_state)
{
    bool horizontal_first;

    if (floor == NULL || rng_state == NULL) {
        return;
    }

    horizontal_first = (rng_next(rng_state) % 2u) == 0u;
    if (horizontal_first) {
        floor_carve_horizontal_corridor(floor, from.x, to.x, from.y);
        floor_carve_vertical_corridor(floor, from.y, to.y, to.x);
    } else {
        floor_carve_vertical_corridor(floor, from.y, to.y, from.x);
        floor_carve_horizontal_corridor(floor, from.x, to.x, to.y);
    }
}

/* Проверяет, можно ли разместить комнату:
   - не выходит за границы карты;
   - соблюдён отступ от краёв (минимум 1 клетка для стены);
   - не пересекается с уже размещёнными комнатами. */
/**
 * @brief Проверяет, можно ли разместить комнату без пересечения.
 */
static bool floor_room_is_free(const Floor *floor, const Room *room)
{
    int i;

    if (floor == NULL || room == NULL) {
        return false;
    }

    /* Отступ 1 клетка от края карты, чтобы вокруг комнаты оставалась стена. */
    if (room->x < 1 || room->y < 1) {
        return false;
    }
    if (room->x + room->width >= floor->width - 1) {
        return false;
    }
    if (room->y + room->height >= floor->height - 1) {
        return false;
    }

    /* Проверяем пересечение с уже существующими комнатами. */
    for (i = 0; i < floor->roomCount; i++) {
        if (room_intersects(room, &floor->rooms[i], ROOM_PADDING)) {
            return false;
        }
    }

    return true;
}

/* Полностью обнуляет структуру этажа до безопасного состояния. */
/**
 * @brief Сбрасывает структуру этажа в безопасное начальное состояние.
 */
static void floor_reset(Floor *floor)
{
    if (floor == NULL) {
        return;
    }

    floor->floorNumber = 0;
    floor->width = 0;
    floor->height = 0;
    floor->tiles = NULL;
    floor->roomCount = 0;
    floor->startPosition.x = 0;
    floor->startPosition.y = 0;
    floor->stairsDown.x = 0;
    floor->stairsDown.y = 0;
    floor->stairsUp.x = 0;
    floor->stairsUp.y = 0;
    floor->liftPosition.x = -1;
    floor->liftPosition.y = -1;
    floor->hasLift = false;
    floor->seed = 0u;
    floor->isGenerated = false;
    floor->isVisited = false;
    floor->monsterCount = 0;
    floor->chestCount = 0;
    floor->nextItemId = 1;
}

/* Возвращает индекс этажа в массиве по номеру (номер 1 -> индекс 0). */
/**
 * @brief Преобразует номер этажа в индекс массива.
 */
static int dungeon_floor_index(int floorNumber)
{
    return floorNumber - 1;
}

/* Проверяет, занята ли клетка важным объектом этажа (старт/лестницы/лифт). */
/**
 * @brief Проверяет, зарезервирована ли клетка под старт, лестницу или лифт.
 */
static bool floor_is_reserved_tile(const Floor *floor, int x, int y)
{
    if (floor == NULL) {
        return false;
    }

    if (x == floor->startPosition.x && y == floor->startPosition.y) return true;
    if (x == floor->stairsDown.x && y == floor->stairsDown.y) return true;
    if (x == floor->stairsUp.x && y == floor->stairsUp.y) return true;
    if (floor->hasLift && x == floor->liftPosition.x && y == floor->liftPosition.y) return true;
    return false;
}

/* Проверяет, есть ли на клетке уже заспавненный монстр. */
/**
 * @brief Проверяет наличие живого монстра в клетке.
 */
static bool floor_has_monster_at(const Floor *floor, int x, int y)
{
    int i;
    if (floor == NULL) {
        return false;
    }
    for (i = 0; i < floor->monsterCount; i++) {
        if (floor->monsters[i].alive && floor->monsters[i].x == x && floor->monsters[i].y == y) {
            return true;
        }
    }
    return false;
}

/* Проверяет, есть ли на клетке сундук. */
/**
 * @brief Проверяет наличие сундука в клетке.
 */
static bool floor_has_chest_at(const Floor *floor, int x, int y)
{
    int i;
    if (floor == NULL) {
        return false;
    }
    for (i = 0; i < floor->chestCount; i++) {
        if (floor->chests[i].pos.x == x && floor->chests[i].pos.y == y) {
            return true;
        }
    }
    return false;
}

/* Подбирает случайную свободную позицию для сущности.
   Не ставит на старт, лестницы, лифт, других монстров и сундуки. */
/**
 * @brief Выбирает свободную клетку для размещения сущности.
 */
static bool floor_pick_spawn_position(Floor *floor, unsigned int *rng_state, Position *out)
{
    int attempts;
    int max_attempts;

    if (floor == NULL || rng_state == NULL || out == NULL || floor->tiles == NULL) {
        return false;
    }

    max_attempts = floor->width * floor->height;
    for (attempts = 0; attempts < max_attempts; attempts++) {
        int x = rng_range(rng_state, 1, floor->width - 2);
        int y = rng_range(rng_state, 1, floor->height - 2);
        const Tile *tile = map_tile_at_const(floor, x, y);

        if (tile == NULL || tile->type != TILE_FLOOR) {
            continue;
        }
        if (floor_is_reserved_tile(floor, x, y)) {
            continue;
        }
        if (floor_has_monster_at(floor, x, y)) {
            continue;
        }
        if (floor_has_chest_at(floor, x, y)) {
            continue;
        }

        out->x = x;
        out->y = y;
        return true;
    }

    return false;
}
/* =========================
   УПРАВЛЕНИЕ ПОДЗЕМЕЛЬЕМ
   ========================= */

/**
 * @brief Инициализирует пустое подземелье и базовый seed.
 */
bool dungeon_init(Dungeon *dungeon, unsigned int seed)
{
    if (dungeon == NULL) {
        return false;
    }

    dungeon->floors = NULL;
    dungeon->floorCount = 0;
    dungeon->capacity = 0;
    dungeon->currentFloor = -1;
    dungeon->baseSeed = seed;

    /* Этажи создаём лениво: пока не было запроса - ничего не выделяем. */
    return true;
}

/**
 * @brief Освобождает все созданные этажи и массив подземелья.
 */
void dungeon_free(Dungeon *dungeon)
{
    int i;

    if (dungeon == NULL) {
        return;
    }

    /* Освобождаем каждый этаж по отдельности, затем сам массив. */
    for (i = 0; i < dungeon->floorCount; i++) {
        floor_free(&dungeon->floors[i]);
    }

    free(dungeon->floors);
    dungeon->floors = NULL;
    dungeon->floorCount = 0;
    dungeon->capacity = 0;
    dungeon->currentFloor = -1;
    dungeon->baseSeed = 0u;
}

/**
 * @brief Возвращает этаж по его номеру.
 */
Floor *dungeon_get_floor(Dungeon *dungeon, int floorNumber)
{
    int index = dungeon_floor_index(floorNumber);

    if (dungeon == NULL || dungeon->floors == NULL) {
        return NULL;
    }

    if (index < 0 || index >= dungeon->floorCount) {
        return NULL;
    }

    return &dungeon->floors[index];
}

/**
 * @brief Вычисляет детерминированный seed для отдельного этажа.
 */
unsigned int dungeon_floor_seed(unsigned int baseSeed, int floorNumber)
{
    unsigned int floor_value = (unsigned int)floorNumber;

    /* Небольшое смешивание битов: один и тот же baseSeed даёт разные,
       но детерминированные seed для разных этажей.
       Константы подобраны так, чтобы seed не "склеивались". */
    return baseSeed ^ (floor_value * 2654435761u) ^ (floor_value << 16);
}

/**
 * @brief Проверяет, предусмотрен ли лифт на заданном этаже.
 */
bool dungeon_floor_has_lift(int floorNumber)
{
    /* Лифт стоит на первом этаже и затем на каждом 5-м: 1,5,10,15,... */
    if (floorNumber < 1) {
        return false;
    }
    return (floorNumber == 1) || (floorNumber % 5 == 0);
}

/**
 * @brief Создаёт и генерирует этаж, если он ещё не создан.
 */
bool dungeon_generate_floor(Dungeon *dungeon, int floorNumber)
{
    int index;
    Floor *floor;
    unsigned int seed;
    unsigned int rng_state;
    int attempt;

    if (dungeon == NULL || floorNumber < 1) {
        return false;
    }

    index = dungeon_floor_index(floorNumber);

    /* Если этаж уже есть и он сгенерирован - ничего не делаем. */
    if (index >= 0 && index < dungeon->floorCount) {
        floor = &dungeon->floors[index];
        if (floor->isGenerated && floor->tiles != NULL) {
            return true;
        }
    }

    /* Гарантируем, что в массиве есть место под нужный индекс. */
    if (!dungeon_reserve_floors(dungeon, floorNumber)) {
        return false;
    }

    /* Если мы расширили массив, новые слоты нужно обнулить. */
    while (dungeon->floorCount < floorNumber) {
        floor_reset(&dungeon->floors[dungeon->floorCount]);
        dungeon->floorCount++;
    }

    floor = &dungeon->floors[index];
    if (floor->isGenerated && floor->tiles != NULL) {
        return true;
    }

    seed = dungeon_floor_seed(dungeon->baseSeed, floorNumber);

    /* Если раньше была неудачная попытка, освобождаем старую карту. */
    if (floor->tiles != NULL) {
        floor_free(floor);
    }

    if (!floor_init(floor, floorNumber, MAP_WIDTH, MAP_HEIGHT, seed)) {
        return false;
    }

    /* Генерация может случайно получиться "плохой" (редко, но лучше подстраховаться).
       Поэтому даём несколько попыток, немного меняя состояние генератора. */
    rng_state = seed;
    for (attempt = 0; attempt < 5; attempt++) {
        Position stairs;

        /* Перезаполняем карту стенами перед новой попыткой. */
        map_fill(floor, TILE_WALL);
        floor->roomCount = 0;
        floor->monsterCount = 0;
        floor->chestCount = 0;

        /* Важно: используем локальную копию rng_state для попытки,
           но сохраняем продвижение между попытками, чтобы они отличались. */
        floor->seed = rng_state;

        if (!floor_generate_rooms(floor)) {
            rng_state = rng_next(&rng_state);
            continue;
        }
        if (!floor_generate_corridors(floor)) {
            rng_state = rng_next(&rng_state);
            continue;
        }
        if (!floor_place_start(floor)) {
            rng_state = rng_next(&rng_state);
            continue;
        }
        if (!floor_place_stairs(floor)) {
            rng_state = rng_next(&rng_state);
            continue;
        }

        /* Проверяем, что до лестницы вниз действительно можно дойти. */
        stairs = floor->stairsDown;
        if (!floor_is_reachable(floor, floor->startPosition, stairs)) {
            rng_state = rng_next(&rng_state);
            continue;
        }

        /* Спавним монстров и сундуки. Если не получилось - пробуем ещё раз. */
        if (!floor_spawn_monsters(floor)) {
            rng_state = rng_next(&rng_state);
            continue;
        }
        if (!floor_spawn_chests(floor)) {
            rng_state = rng_next(&rng_state);
            continue;
        }

        /* Успех: выставляем видимость вокруг старта и фиксируем состояние. */
        map_update_visibility(floor, floor->startPosition, VIEW_RADIUS);
        floor->isGenerated = true;
        floor->seed = seed;

        /* Если текущий этаж ещё не выбран - делаем этот текущим. */
        if (dungeon->currentFloor < 0) {
            dungeon->currentFloor = index;
        }

        return true;
    }

    /* Все попытки не удались - освобождаем частично созданный этаж. */
    floor_free(floor);
    return false;
}

/**
 * @brief Переводит подземелье на следующий этаж.
 */
bool dungeon_go_down(Dungeon *dungeon)
{
    Floor *current;
    int next_number;

    if (dungeon == NULL || dungeon->currentFloor < 0) {
        return false;
    }

    current = &dungeon->floors[dungeon->currentFloor];
    current->isVisited = true;

    next_number = current->floorNumber + 1;

    /* Создаём следующий этаж только когда он реально понадобился. */
    if (!dungeon_generate_floor(dungeon, next_number)) {
        return false;
    }

    dungeon->currentFloor = dungeon_floor_index(next_number);

    /* При входе на этаж (новый или старый) помечаем его посещённым.
       Содержимое уже сохранено в структуре Floor. */
    dungeon->floors[dungeon->currentFloor].isVisited = true;
    return true;
}

/**
 * @brief Переводит подземелье на предыдущий этаж.
 */
bool dungeon_go_up(Dungeon *dungeon)
{
    if (dungeon == NULL || dungeon->currentFloor <= 0) {
        /* Уже на первом этаже или подземелье не готово. */
        return false;
    }

    dungeon->floors[dungeon->currentFloor].isVisited = true;
    dungeon->currentFloor--;
    dungeon->floors[dungeon->currentFloor].isVisited = true;
    return true;
}

/**
 * @brief Ищет ближайший посещённый этаж с лифтом в заданном направлении.
 */
int dungeon_next_lift_floor(const Dungeon *dungeon, int direction)
{
    int i;
    int current_number;

    if (dungeon == NULL || dungeon->currentFloor < 0 || dungeon->currentFloor >= dungeon->floorCount) {
        return 0;
    }

    current_number = dungeon->floors[dungeon->currentFloor].floorNumber;

    if (direction > 0) {
        /* Ищем ближайший этаж выше. */
        for (i = dungeon->currentFloor + 1; i < dungeon->floorCount; i++) {
            Floor *f = &dungeon->floors[i];
            if (f->isGenerated && f->isVisited && f->hasLift) {
                return f->floorNumber;
            }
        }
    } else if (direction < 0) {
        /* Ищем ближайший этаж ниже. */
        for (i = dungeon->currentFloor - 1; i >= 0; i--) {
            Floor *f = &dungeon->floors[i];
            if (f->isGenerated && f->isVisited && f->hasLift) {
                return f->floorNumber;
            }
        }
    }

    (void)current_number;
    return 0;
}

/**
 * @brief Переводит игрока на доступный этаж через лифт.
 */
bool dungeon_take_lift(Dungeon *dungeon, int targetFloorNumber)
{
    Floor *current;
    Floor *target;

    if (dungeon == NULL || dungeon->currentFloor < 0) {
        return false;
    }

    current = &dungeon->floors[dungeon->currentFloor];

    /* Лифт должен быть на текущем этаже. */
    if (!current->hasLift) {
        return false;
    }

    /* Нельзя "ехать" на тот же этаж и нельзя на не-лифтовый этаж. */
    if (targetFloorNumber == current->floorNumber) {
        return false;
    }
    if (!dungeon_floor_has_lift(targetFloorNumber)) {
        return false;
    }

    target = dungeon_get_floor(dungeon, targetFloorNumber);
    if (target == NULL || !target->isGenerated) {
        return false;
    }

    /* Ключевое правило: ехать можно только на уже ИССЛЕДОВАННЫЙ этаж. */
    if (!target->isVisited) {
        return false;
    }

    /* Переключаем текущий этаж. Состояние этажей не пересоздаётся. */
    current->isVisited = true;
    dungeon->currentFloor = dungeon_floor_index(targetFloorNumber);
    target->isVisited = true;
    return true;
}
/* =========================
   ЖИЗНЕННЫЙ ЦИКЛ ЭТАЖА
   ========================= */

/**
 * @brief Инициализирует этаж и выделяет память карты.
 */
bool floor_init(Floor *floor, int floorNumber, int width, int height, unsigned int seed)
{
    if (floor == NULL || floorNumber < 1) {
        return false;
    }

    /* Сначала приводим структуру в безопасное состояние. */
    floor_reset(floor);

    floor->floorNumber = floorNumber;
    floor->seed = seed;
    floor->isGenerated = false;
    floor->isVisited = false;
    floor->roomCount = 0;
    floor->monsterCount = 0;
    floor->chestCount = 0;
    floor->nextItemId = floorNumber * 1000 + 1; /* раздельные диапазоны id на этаж */

    /* Создаём карту (map_init заполнит её стенами и обнулит туман войны). */
    if (!map_init(floor, width, height)) {
        floor_reset(floor);
        return false;
    }

    return true;
}

/**
 * @brief Освобождает память и сбрасывает данные этажа.
 */
void floor_free(Floor *floor)
{
    if (floor == NULL) {
        return;
    }

    /* Освобождаем только то, чем владеет этаж (пока это только tiles). */
    map_free(floor);
    floor_reset(floor);
}

/* =========================
   ГЕНЕРАЦИЯ ЭТАЖА
   ========================= */

/**
 * @brief Генерирует непересекающиеся комнаты этажа.
 */
bool floor_generate_rooms(Floor *floor)
{
    unsigned int rng_state;
    int target_count;
    int attempts;

    if (floor == NULL || floor->tiles == NULL) {
        return false;
    }

    /* Локальное состояние генератора: зависит от seed этажа.
       Никаких глобальных переменных. */
    rng_state = floor->seed;
    if (rng_state == 0u) {
        rng_state = 1u;
    }

    target_count = rng_range(&rng_state, MIN_ROOMS, MAX_ROOMS);
    attempts = 0;
    floor->roomCount = 0;

    /* Пытаемся разместить target_count комнат, но не бесконечно. */
    while (floor->roomCount < target_count && attempts < ROOM_PLACEMENT_ATTEMPTS) {
        Room room;

        room.width = rng_range(&rng_state, MIN_ROOM_WIDTH, MAX_ROOM_WIDTH);
        room.height = rng_range(&rng_state, MIN_ROOM_HEIGHT, MAX_ROOM_HEIGHT);

        /* Диапазон позиций учитывает стены по краям карты. */
        room.x = rng_range(&rng_state, 1, floor->width - room.width - 2);
        room.y = rng_range(&rng_state, 1, floor->height - room.height - 2);

        attempts++;

        if (!floor_room_is_free(floor, &room)) {
            continue;
        }

        /* Комната подходит - вырезаем пол и сохраняем её. */
        floor_carve_room(floor, &room);
        floor->rooms[floor->roomCount] = room;
        floor->roomCount++;
    }

    /* Сохраняем продвинутое состояние RNG обратно в seed,
       чтобы следующие этапы генерации продолжили ту же последовательность. */
    floor->seed = rng_state;

    return floor->roomCount >= MIN_ROOMS;
}

/**
 * @brief Соединяет комнаты коридорами.
 */
bool floor_generate_corridors(Floor *floor)
{
    unsigned int rng_state;
    int i;

    if (floor == NULL || floor->tiles == NULL) {
        return false;
    }

    if (floor->roomCount < 2) {
        return false;
    }

    rng_state = floor->seed;
    if (rng_state == 0u) {
        rng_state = 1u;
    }

    /* Соединяем каждую комнату с предыдущей.
       Этого достаточно, чтобы граф комнат стал связным. */
    for (i = 1; i < floor->roomCount; i++) {
        Position from = room_center(&floor->rooms[i - 1]);
        Position to = room_center(&floor->rooms[i]);
        floor_carve_corridor(floor, from, to, &rng_state);
    }

    floor->seed = rng_state;
    return true;
}

/**
 * @brief Размещает начальную позицию игрока.
 */
bool floor_place_start(Floor *floor)
{
    if (floor == NULL || floor->roomCount <= 0) {
        return false;
    }

    /* Простое и предсказуемое правило: старт в центре первой комнаты. */
    floor->startPosition = room_center(&floor->rooms[0]);
    return map_is_inside(floor, floor->startPosition.x, floor->startPosition.y);
}

/**
 * @brief Размещает лестницы и лифт на этаже.
 */
bool floor_place_stairs(Floor *floor)
{
    int farthest_index;
    int farthest_distance;
    int i;

    if (floor == NULL || floor->roomCount <= 0) {
        return false;
    }

    /* Ищем комнату, центр которой дальше всего от старта.
       Так игроку придётся пройти через уровень, а не спуститься сразу. */
    farthest_index = 0;
    farthest_distance = -1;

    for (i = 0; i < floor->roomCount; i++) {
        Position center = room_center(&floor->rooms[i]);
        int dx = center.x - floor->startPosition.x;
        int dy = center.y - floor->startPosition.y;
        int distance = dx * dx + dy * dy;

        if (distance > farthest_distance) {
            farthest_distance = distance;
            farthest_index = i;
        }
    }

    floor->stairsDown = room_center(&floor->rooms[farthest_index]);
    if (!map_set_tile(floor, floor->stairsDown.x, floor->stairsDown.y, TILE_STAIRS_DOWN)) {
        return false;
    }

    /* Лестница вверх нужна только начиная со второго этажа. */
    if (floor->floorNumber > 1) {
        floor->stairsUp = floor->startPosition;
        if (!map_set_tile(floor, floor->stairsUp.x, floor->stairsUp.y, TILE_STAIRS_UP)) {
            return false;
        }
    } else {
        /* На первом этаже лестницы вверх нет - ставим "пустую" позицию. */
        floor->stairsUp.x = -1;
        floor->stairsUp.y = -1;
    }

    /* Лифт ставим на этажах 1,5,10,15,...
       Размещаем его рядом с лестницей вниз (или рядом со стартом на 1 этаже),
       чтобы игрок видел "узел перехода" в одном месте. */
    floor->hasLift = dungeon_floor_has_lift(floor->floorNumber);
    floor->liftPosition.x = -1;
    floor->liftPosition.y = -1;

    if (floor->hasLift) {
        /* Кандидаты: соседние клетки вокруг лестницы вниз (и вокруг старта для надёжности). */
        Position anchors[2];
        int anchor_count = 0;
        int a;

        anchors[anchor_count++] = floor->stairsDown;
        if (floor->floorNumber == 1) {
            anchors[anchor_count++] = floor->startPosition;
        }

        for (a = 0; a < anchor_count && floor->liftPosition.x < 0; a++) {
            /* Порядок: справа, слева, снизу, сверху - детерминированно. */
            const int dx[4] = { 1, -1, 0, 0 };
            const int dy[4] = { 0, 0, 1, -1 };
            int k;

            for (k = 0; k < 4; k++) {
                int lx = anchors[a].x + dx[k];
                int ly = anchors[a].y + dy[k];
                const Tile *tile = map_tile_at_const(floor, lx, ly);

                if (tile == NULL) {
                    continue;
                }
                /* Не ставим лифт на лестницу/старт и не ломаем стену. */
                if (lx == floor->startPosition.x && ly == floor->startPosition.y) continue;
                if (lx == floor->stairsDown.x && ly == floor->stairsDown.y) continue;
                if (lx == floor->stairsUp.x && ly == floor->stairsUp.y) continue;
                if (tile->type != TILE_FLOOR) {
                    continue;
                }

                if (map_set_tile(floor, lx, ly, TILE_LIFT)) {
                    floor->liftPosition.x = lx;
                    floor->liftPosition.y = ly;
                    break;
                }
            }
        }

        /* Если рядом не нашлось пола (очень редкий случай) - пробуем найти любую клетку в комнате. */
        if (floor->liftPosition.x < 0) {
            Room *room = &floor->rooms[farthest_index];
            int ry;
            int rx;
            for (ry = room->y; ry < room->y + room->height && floor->liftPosition.x < 0; ry++) {
                for (rx = room->x; rx < room->x + room->width && floor->liftPosition.x < 0; rx++) {
                    const Tile *tile = map_tile_at_const(floor, rx, ry);
                    if (tile != NULL && tile->type == TILE_FLOOR &&
                        !floor_is_reserved_tile(floor, rx, ry)) {
                        map_set_tile(floor, rx, ry, TILE_LIFT);
                        floor->liftPosition.x = rx;
                        floor->liftPosition.y = ry;
                    }
                }
            }
        }

        /* Если лифт так и не удалось поставить - считаем, что его нет на этом этаже. */
        if (floor->liftPosition.x < 0) {
            floor->hasLift = false;
        }
    }

    return true;
}
/**
 * @brief Проверяет связность двух точек на карте.
 */
bool floor_is_reachable(const Floor *floor, Position from, Position to)
{
    int width;
    int height;
    size_t count;
    unsigned char *visited;
    Position *queue;
    int head;
    int tail;
    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    if (floor == NULL || floor->tiles == NULL) {
        return false;
    }

    if (!map_is_inside(floor, from.x, from.y) || !map_is_inside(floor, to.x, to.y)) {
        return false;
    }

    /* Тривиальный случай. */
    if (from.x == to.x && from.y == to.y) {
        return true;
    }

    if (!map_is_walkable(floor, from.x, from.y) || !map_is_walkable(floor, to.x, to.y)) {
        return false;
    }

    width = floor->width;
    height = floor->height;
    count = (size_t)width * (size_t)height;

    /* visited - отметка посещённых клеток, queue - очередь BFS.
       BFS подходит идеально: нам нужен факт достижимости, а не кратчайший путь. */
    visited = (unsigned char *)calloc(count, 1);
    queue = (Position *)malloc(count * sizeof(Position));
    if (visited == NULL || queue == NULL) {
        free(visited);
        free(queue);
        return false;
    }

    head = 0;
    tail = 0;

    queue[tail++] = from;
    visited[(size_t)from.y * (size_t)width + (size_t)from.x] = 1u;

    while (head < tail) {
        Position current = queue[head++];
        int i;

        /* Проверяем 4 соседей (вверх/вниз/влево/вправо). */
        for (i = 0; i < 4; i++) {
            int nx = current.x + dx[i];
            int ny = current.y + dy[i];
            size_t index;

            if (!map_is_inside(floor, nx, ny)) {
                continue;
            }

            index = (size_t)ny * (size_t)width + (size_t)nx;
            if (visited[index]) {
                continue;
            }
            if (!map_is_walkable(floor, nx, ny)) {
                continue;
            }

            /* Цель достигнута - путь существует. */
            if (nx == to.x && ny == to.y) {
                free(visited);
                free(queue);
                return true;
            }

            visited[index] = 1u;
            queue[tail].x = nx;
            queue[tail].y = ny;
            tail++;
        }
    }

    free(visited);
    free(queue);
    return false;
}

/**
 * @brief Находит свободную клетку с продвижением seed этажа.
 */
bool floor_find_free_position(Floor *floor, Position *out)
{
    unsigned int rng_state;
    bool found;

    if (floor == NULL || out == NULL || floor->tiles == NULL) {
        return false;
    }

    /* Продвигаем seed этажа, чтобы последовательные вызовы не возвращали
       одну и ту же позицию. Проверка выполняется с учётом уже занятых клеток. */
    rng_state = floor->seed ^ 0xA5A5A5A5u;
    if (rng_state == 0u) rng_state = 1u;

    found = floor_pick_spawn_position(floor, &rng_state, out);
    floor->seed = rng_state;
    return found;
}

/**
 * @brief Размещает монстров и босса на этаже.
 */
bool floor_spawn_monsters(Floor *floor)
{
    unsigned int rng_state;
    int target_count;
    int i;
    int boss_type;

    if (floor == NULL || floor->tiles == NULL) {
        return false;
    }

    rng_state = floor->seed ^ 0xC0FFEEu;
    if (rng_state == 0u) {
        rng_state = 1u;
    }

    /* Количество монстров растёт с глубиной, но ограничено массивом. */
    target_count = MIN_MONSTERS_PER_FLOOR + (floor->floorNumber / 2);
    if (target_count > MAX_MONSTERS_PER_FLOOR) {
        target_count = MAX_MONSTERS_PER_FLOOR;
    }

    floor->monsterCount = 0;

    /* На "боссовых" этажах (5,10,15,...) ставим босса.
       На этаже 10,20,... тип босса 2, иначе 1 (см. monster_boss_for_floor). */
    boss_type = monster_boss_for_floor(floor->floorNumber);
    if (boss_type > 0) {
        Position pos;
        if (!floor_pick_spawn_position(floor, &rng_state, &pos)) {
            /* Если места нет - не валим генерацию этажа, просто без босса. */
            boss_type = 0;
        } else {
            /* Босс использует тип SKELETON как базу, но флаг boss задаёт статы. */
            monster_init(&floor->monsters[floor->monsterCount], MONSTER_SKELETON,
                         boss_type, pos.x, pos.y, floor->floorNumber);
            floor->monsterCount++;
            /* Босс занимает один слот из лимита. */
            if (target_count > 1) {
                target_count--;
            } else {
                target_count = 0;
            }
        }
    }

    /* Обычные монстры. */
    for (i = 0; i < target_count && floor->monsterCount < MAX_MONSTERS_PER_FLOOR; i++) {
        Position pos;
        MonsterType type;
        int roll;

        if (!floor_pick_spawn_position(floor, &rng_state, &pos)) {
            break; /* Мест больше нет - это не ошибка генерации. */
        }

        /* Выбираем тип монстра детерминированно от rng_state.
           Чем глубже этаж, тем выше шанс сильных типов. */
        roll = rng_range(&rng_state, 0, 99);
        if (floor->floorNumber >= 6 && roll < 20) {
            type = MONSTER_ORC;
        } else if (roll < 40) {
            type = MONSTER_GOBLIN;
        } else if (roll < 65) {
            type = MONSTER_SKELETON;
        } else {
            type = MONSTER_SLIME;
        }

        monster_init(&floor->monsters[floor->monsterCount], type, 0,
                     pos.x, pos.y, floor->floorNumber);
        floor->monsterCount++;
    }

    /* Сохраняем сдвинутый seed, чтобы спавн сундуков не копировал позиции монстров. */
    floor->seed = rng_state;
    return true;
}

/**
 * @brief Размещает сундуки и генерирует их добычу.
 */
bool floor_spawn_chests(Floor *floor)
{
    unsigned int rng_state;
    int target_count;
    int i;

    if (floor == NULL || floor->tiles == NULL) {
        return false;
    }

    rng_state = floor->seed ^ 0xBADC0DEu;
    if (rng_state == 0u) {
        rng_state = 1u;
    }

    /* 1-2 сундука на ранних этажах, дальше немного больше. */
    target_count = MIN_CHESTS_PER_FLOOR + (floor->floorNumber / 3);
    if (target_count > MAX_CHESTS_PER_FLOOR) {
        target_count = MAX_CHESTS_PER_FLOOR;
    }

    /* Небольшая вариативность. */
    target_count += rng_range(&rng_state, 0, 1);
    if (target_count > MAX_CHESTS_PER_FLOOR) {
        target_count = MAX_CHESTS_PER_FLOOR;
    }

    floor->chestCount = 0;

    for (i = 0; i < target_count && floor->chestCount < MAX_CHESTS_PER_FLOOR; i++) {
        Position pos;
        Chest *chest;
        ActionResult ar;

        if (!floor_pick_spawn_position(floor, &rng_state, &pos)) {
            break;
        }

        chest = &floor->chests[floor->chestCount];

        /* chest_generate заполняет редкость, лут и позицию.
           nextItemId передаём по указателю - он увеличится внутри генератора. */
        ar = chest_generate(chest, pos, floor->floorNumber, &floor->nextItemId, &rng_state);
        if (ar != RESULT_OK) {
            /* Не удалось сгенерировать сундук - пропускаем слот. */
            continue;
        }

        floor->chestCount++;
    }

    floor->seed = rng_state;
    return true;
}
