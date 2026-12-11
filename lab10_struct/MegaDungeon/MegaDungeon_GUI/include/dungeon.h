#ifndef DUNGEON_H
#define DUNGEON_H

#include "map.h"
#include "monster.h"
#include "item.h"

/* =========================
   КОНСТАНТЫ ГЕНЕРАЦИИ СУЩНОСТЕЙ
   ========================= */
#define MAX_MONSTERS_PER_FLOOR 16
#define MIN_MONSTERS_PER_FLOOR 3
/* MAX_CHESTS_PER_FLOOR определяется в item.h. */
#define MIN_CHESTS_PER_FLOOR 1

/* =========================
   FLOOR - один этаж подземелья
   =========================
   Хранит карту (непрерывный массив Tile), список комнат,
   стартовую позицию, лестницы, монстров и сундуки.

   tiles - одномерный массив размером width*height.
   Доступ к клетке: tiles[y * width + x].
   Такой формат проще выделять/освобождать одной парой malloc/free.
*/
typedef struct Floor  {
    int floorNumber;           /* Номер этажа (1, 2, 3, ...). 0 - не инициализирован */
    int width;                 /* Ширина карты */
    int height;                /* Высота карты */
    Tile *tiles;               /* Непрерывный массив клеток */

    Room rooms[MAX_ROOMS];     /* Комнаты этажа */
    int roomCount;             /* Сколько комнат реально создано */

    Position startPosition;    /* Где появляется игрок на этаже */
    Position stairsDown;       /* Координаты лестницы вниз */
    Position stairsUp;         /* Координаты лестницы вверх */
    Position liftPosition;     /* Координаты лифта (рядом с лестницами) */
    bool hasLift;              /* Есть ли лифт на этом этаже */

    unsigned int seed;         /* Seed, по которому сгенерирован этот этаж */
    bool isGenerated;          /* Этаж уже сгенерирован и готов к игре */
    bool isVisited;            /* Игрок уже заходил на этот этаж */

    /* Монстры, заспавненные на этаже. */
    Monster monsters[MAX_MONSTERS_PER_FLOOR];
    int monsterCount;

    /* Сундуки с лутом. */
    Chest chests[MAX_CHESTS_PER_FLOOR];
    int chestCount;

    /* Счётчик id предметов для этого этажа (чтобы id были уникальными). */
    int nextItemId;
} Floor;

/* =========================
   DUNGEON - всё подземелье
   =========================
   Динамический массив этажей. Этажи создаются лениво:
   при старте есть только первый, остальные - по мере спуска.

   currentFloor - ИНДЕКС в массиве (0-based).
   Номер этажа = индекс + 1.
*/
typedef struct {
    Floor *floors;             /* Динамический массив этажей */
    int floorCount;            /* Сколько этажей уже создано */
    int capacity;              /* Под сколько этажей выделена память */
    int currentFloor;          /* Индекс текущего этажа (-1, если пусто) */
    unsigned int baseSeed;     /* Базовый seed для всей игры */
} Dungeon;

/* ---------- Управление подземельем ---------- */

/* Инициализирует пустое подземелье. Первый этаж НЕ создаёт.
   Его нужно создать отдельным вызовом dungeon_generate_floor(). */
bool dungeon_init(Dungeon *dungeon, unsigned int seed);

/* Освобождает все этажи и сам массив floors. */
void dungeon_free(Dungeon *dungeon);

/* Возвращает этаж по номеру (1-based) или NULL, если его нет. */
Floor *dungeon_get_floor(Dungeon *dungeon, int floorNumber);

/* Создаёт и генерирует этаж, если он ещё не существует.
   Повторный вызов для уже готового этажа просто вернёт true. */
bool dungeon_generate_floor(Dungeon *dungeon, int floorNumber);

/* Спускает игрока на этаж ниже. Если этаж не создан - генерирует его. */
bool dungeon_go_down(Dungeon *dungeon);

/* Поднимает игрока на этаж выше. На первом этаже вернёт false. */
bool dungeon_go_up(Dungeon *dungeon);

/* Детерминированный seed для конкретного этажа.
   Одинаковые baseSeed+floorNumber всегда дают одинаковый результат. */
unsigned int dungeon_floor_seed(unsigned int baseSeed, int floorNumber);

/* ---------- Лифт ---------- */

/* Возвращает true, если на этом номере этажа должен быть лифт.
   Правило: этаж 1 и каждый кратный 5 (1, 5, 10, 15, ...). */
bool dungeon_floor_has_lift(int floorNumber);

/* Перемещает игрока на указанный этаж через лифт.
   Разрешено только если:
   - этаж назначения имеет лифт;
   - этаж назначения уже посещён (isVisited == true) и сгенерирован;
   - текущий этаж тоже имеет лифт.
   Возвращает false, если переход невозможен. */
bool dungeon_take_lift(Dungeon *dungeon, int targetFloorNumber);

/* Возвращает ближайший доступный (посещённый) этаж с лифтом в заданном направлении.
   direction > 0 - искать выше (больший номер), direction < 0 - искать ниже.
   Если подходящего этажа нет, возвращает 0. */
int dungeon_next_lift_floor(const Dungeon *dungeon, int direction);

/* ---------- Жизненный цикл этажа ---------- */

/* Инициализирует структуру этажа и выделяет карту. */
bool floor_init(Floor *floor, int floorNumber, int width, int height, unsigned int seed);

/* Освобождает карту этажа и сбрасывает поля. */
void floor_free(Floor *floor);

/* ---------- Генерация этажа ---------- */

/* Размещает случайные непересекающиеся прямоугольные комнаты. */
bool floor_generate_rooms(Floor *floor);

/* Соединяет комнаты L-образными коридорами. */
bool floor_generate_corridors(Floor *floor);

/* Ставит стартовую позицию игрока в центре первой комнаты. */
bool floor_place_start(Floor *floor);

/* Ставит лестницу вниз (и лестницу вверх, если этаж не первый).
   Также ставит лифт рядом с лестницей на "лифтовых" этажах (1,5,10,...). */
bool floor_place_stairs(Floor *floor);

/* Проверяет, что из точки from можно дойти до to по проходимым клеткам. */
bool floor_is_reachable(const Floor *floor, Position from, Position to);

/* Находит случайную свободную клетку пола с учётом уже занятых позиций.
   Продвигает seed этажа. Возвращает false, если свободных клеток нет. */
bool floor_find_free_position(Floor *floor, Position *out);

/* ---------- Спавн монстров и сундуков ---------- */

/* Спавнит монстров на этаже. Количество зависит от глубины.
   На этажах 5,10,15,... вместо одного обычного монстра ставится босс. */
bool floor_spawn_monsters(Floor *floor);

/* Спавнит сундуки с лутом в случайных свободных позициях. */
bool floor_spawn_chests(Floor *floor);

#endif /* DUNGEON_H */
