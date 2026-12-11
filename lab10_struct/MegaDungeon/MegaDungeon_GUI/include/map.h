#ifndef MAP_H
#define MAP_H

#include "common.h"

/* =========================
   КОНСТАНТЫ ГЕНЕРАЦИИ
   =========================
   Эти значения задают геометрию комнат.
   При желании командой их можно подстроить,
   но имена лучше оставить общими.
*/
#define MIN_ROOM_WIDTH 4             /* Минимальная ширина комнаты (в клетках пола) */
#define MIN_ROOM_HEIGHT 3            /* Минимальная высота комнаты (в клетках пола) */
#define MAX_ROOM_WIDTH 12            /* Максимальная ширина комнаты */
#define MAX_ROOM_HEIGHT 8            /* Максимальная высота комнаты */
#define ROOM_PADDING 1               /* Минимальный отступ между комнатами */
#define ROOM_PLACEMENT_ATTEMPTS 100  /* Сколько раз пытаемся разместить комнату */

/* Forward-declaration: Floor объявлен в dungeon.h.
   Здесь он нужен только как указатель в параметрах функций,
   поэтому полного определения достаточно не иметь. */
typedef struct Floor Floor;

/* =========================
   ROOM - прямоугольная комната
   =========================
   x, y - координаты левого верхнего угла ПОЛА комнаты.
   width, height - размер комнаты в клетках пола.
   Стены рисуются вокруг комнаты при вырезании.
*/
typedef struct {
    int x;
    int y;
    int width;
    int height;
} Room;

/* =========================
   TILE - одна клетка карты
   =========================
   visible  - видна ли клетка игроку прямо сейчас.
   explored - видел ли игрок эту клетку раньше.
   Вместе дают 3 состояния тумана войны (см. docs/structures.md).
*/
typedef struct {
    TileType type;
    bool visible;
    bool explored;
} Tile;

/* ---------- Инициализация и память ---------- */

/* Выделяет карту width*height, заполняет стенами и сбрасывает туман войны.
   Возвращает false при ошибке (NULL, плохие размеры, нет памяти). */
bool map_init(Floor *floor, int width, int height);

/* Освобождает массив клеток этажа и обнуляет связанные поля. */
void map_free(Floor *floor);

/* Заполняет всю карту одним типом клетки (туман войны не трогает). */
void map_fill(Floor *floor, TileType type);

/* ---------- Доступ к клеткам ---------- */

/* Проверяет, что координата находится внутри границ карты. */
bool map_is_inside(const Floor *floor, int x, int y);

/* Возвращает указатель на клетку или NULL, если координата вне карты. */
Tile *map_tile_at(Floor *floor, int x, int y);

/* То же, но только для чтения (через const). */
const Tile *map_tile_at_const(const Floor *floor, int x, int y);

/* Устанавливает тип клетки. Возвращает false, если координата вне карты. */
bool map_set_tile(Floor *floor, int x, int y, TileType type);

/* Можно ли пройти по клетке.
   Проходимые типы: пол, дверь, лестницы, лифт.
   Стена и выход за границы - непроходимы. */
bool map_is_walkable(const Floor *floor, int x, int y);

/* ---------- Туман войны и видимость ---------- */

/* Проверяет прямую видимость между двумя точками (алгоритм Брезенхэма).
   Стены блокируют обзор. Саму клетку стены увидеть можно, но "за" неё нет. */
bool map_has_line_of_sight(const Floor *floor, Position from, Position to);

/* Пересчитывает видимость вокруг игрока:
   1) снимает visible со всех клеток;
   2) помечает видимыми клетки в радиусе, до которых есть линия видимости;
   3) все видимые клетки помечает как explored. */
void map_update_visibility(Floor *floor, Position player, int radius);

/* Клетка видна игроку прямо сейчас? */
bool map_is_visible(const Floor *floor, int x, int y);

/* Игрок когда-либо видел эту клетку? */
bool map_is_explored(const Floor *floor, int x, int y);

/* ---------- Геометрия комнат ---------- */

/* Проверяет, пересекаются ли комнаты с учётом отступа padding.
   padding=1 означает, что между комнатами должна быть хотя бы 1 клетка. */
bool room_intersects(const Room *a, const Room *b, int padding);

/* Точка (x,y) находится внутри комнаты? */
bool room_contains(const Room *room, int x, int y);

/* Возвращает центр комнаты (используется для старта, лестницы, коридоров). */
Position room_center(const Room *room);

#endif /* MAP_H */
