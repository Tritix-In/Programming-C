#include "monster.h"
#include "dungeon.h"
#include "map.h"

#include <stdlib.h>
#include <string.h>
#include <limits.h>

/**
 * @brief Заполняет боевые характеристики монстра.
 */
static void set_stats(Monster *m, const char *name,
                      int hp, int damage, int defense, int exp)
{
    strcpy(m->name, name);
    m->maxhp = hp;
    m->hp = hp;
    m->damage = damage;
    m->defense = defense;
    m->exp = exp;
}

/**
 * @brief Инициализирует монстра или босса с характеристиками этажа.
 */
void monster_init(Monster *m, MonsterType type, int boss,
                  int x, int y, int floor)
{
    if (!m) return;
    if (floor < 1) floor = 1;

    m->type = boss ? MONSTER_BOSS : type;
    m->state = MONSTER_STATE_IDLE;

    if (boss == 1) {
        set_stats(m, "Skeleton King", 50, 7, 3, 40);
    } else if (boss == 2) {
        set_stats(m, "Dungeon Lord", 90, 10, 4, 80);
    } else {
        if (type == MONSTER_SKELETON)
            set_stats(m, "Skeleton", 12, 4, 1, 5);
        else if (type == MONSTER_GOBLIN)
            set_stats(m, "Goblin", 8, 3, 0, 6);
        else if (type == MONSTER_ORC)
            set_stats(m, "Orc", 22, 6, 3, 12);
        else if (type == MONSTER_SLIME)
            set_stats(m, "Slime", 18, 3, 2, 7);
        else
            set_stats(m, "Skeleton", 12, 4, 1, 5);

        /* Чем глубже этаж, тем сильнее монстр. */
        m->maxhp += m->maxhp * (floor - 1) / 10;
        m->hp = m->maxhp;
        m->damage += (floor - 1) / 4;
        m->defense += (floor - 1) / 8;
        m->exp += (floor - 1) * 2;
    }

    m->x = x;
    m->y = y;
    m->boss = boss;
    m->alive = true;
}

/**
 * @brief Наносит монстру урон и фиксирует его смерть.
 */
void monster_take_damage(Monster *m, int damage)
{
    if (!m || !m->alive) return;
    if (damage < 0) damage = 0;

    if (damage >= m->hp) {
        m->hp = 0;
        m->alive = false;
    } else {
        m->hp -= damage;
    }
}

/**
 * @brief Находит живого монстра по координатам.
 */
Monster *monster_at(Monster *monsters, int count, int x, int y)
{
    if (!monsters || count <= 0) return NULL;

    for (int i = 0; i < count; i++) {
        if (monsters[i].alive &&
            monsters[i].x == x &&
            monsters[i].y == y) {
            return &monsters[i];
        }
    }
    return NULL;
}

/**
 * @brief Проверяет, находится ли монстр в соседней клетке.
 */
bool monster_is_adjacent(const Monster *m, int x, int y)
{
    if (!m) return false;

    int dx = m->x - x;
    int dy = m->y - y;

    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;

    return dx + dy == 1;
}

/**
 * @brief Определяет тип босса для номера этажа.
 */
int monster_boss_for_floor(int floor)
{
    if (floor <= 0) return 0;

    /* Сначала десятки, потом пятёрки: 10 делится и на 5. */
    if (floor % 10 == 0) return 2;  /* 10, 20, 30, ... */
    if (floor % 5 == 0)  return 1;  /* 5, 15, 25, ...  */

    return 0;
}

/**
 * @brief Проверяет, может ли монстр занять указанную клетку.
 */
static bool monster_can_move(struct Floor *floor, Monster *monsters,
                             int count, int x, int y, int px, int py)
{
    if (x == px && y == py) return false;
    if (!map_is_walkable(floor, x, y)) return false;
    if (monster_at(monsters, count, x, y) != NULL) return false;
    return true;
}

/* Ищет кратчайший путь до игрока и возвращает первую клетку маршрута. */
/**
 * @brief Находит кратчайший путь до игрока алгоритмом BFS.
 */
static bool monster_find_next_step(struct Floor *floor, Monster *monster,
                                   Monster *monsters, int count,
                                   int px, int py, int *nextX, int *nextY)
{
    static const int dx[4] = { 0, 0, -1, 1 };
    static const int dy[4] = { -1, 1, 0, 0 };
    size_t cellCount;
    int *parent = NULL;
    int *queue = NULL;
    int start;
    int target;
    int head = 0;
    int tail = 0;
    bool found = false;

    if (floor == NULL || monster == NULL || floor->tiles == NULL ||
        floor->width <= 0 || floor->height <= 0 ||
        nextX == NULL || nextY == NULL ||
        !map_is_inside(floor, monster->x, monster->y) ||
        !map_is_inside(floor, px, py)) {
        return false;
    }

    cellCount = (size_t)floor->width * (size_t)floor->height;
    if (cellCount > (size_t)INT_MAX || cellCount > SIZE_MAX / sizeof(int)) {
        return false;
    }

    parent = (int *)malloc(cellCount * sizeof(int));
    queue = (int *)malloc(cellCount * sizeof(int));
    if (parent == NULL || queue == NULL) {
        free(parent);
        free(queue);
        return false;
    }

    for (size_t i = 0; i < cellCount; ++i) parent[i] = -1;
    start = monster->y * floor->width + monster->x;
    target = py * floor->width + px;
    parent[start] = start;
    queue[tail++] = start;

    while (head < tail) {
        int current = queue[head++];
        int x = current % floor->width;
        int y = current / floor->width;

        if (current == target) {
            found = true;
            break;
        }

        for (int direction = 0; direction < 4; ++direction) {
            int nx = x + dx[direction];
            int ny = y + dy[direction];
            int nextIndex;

            if (!map_is_inside(floor, nx, ny)) continue;
            if (!(nx == px && ny == py) &&
                !monster_can_move(floor, monsters, count, nx, ny, px, py)) {
                continue;
            }
            if (nx == px && ny == py && !map_is_walkable(floor, nx, ny)) continue;

            nextIndex = ny * floor->width + nx;
            if (parent[nextIndex] != -1) continue;

            parent[nextIndex] = current;
            queue[tail++] = nextIndex;
        }
    }

    if (found) {
        int step = target;
        while (parent[step] != start && step != start) {
            step = parent[step];
        }
        if (step != start) {
            *nextX = step % floor->width;
            *nextY = step / floor->width;
        } else {
            found = false;
        }
    }

    free(parent);
    free(queue);
    return found;
}

/**
 * @brief Выполняет ход монстра с проверкой видимости и поиском пути.
 */
bool monster_turn(Monster *m, struct Floor *floor, int px, int py,
                  Monster *monsters, int count)
{
    int dx;
    int dy;
    int distance;
    int nextX;
    int nextY;

    if (m == NULL || floor == NULL || !m->alive) return false;

    dx = px - m->x;
    dy = py - m->y;
    distance = abs(dx) + abs(dy);

    if (distance == 0) {
        m->state = MONSTER_STATE_IDLE;
        return false;
    }

    if (distance == 1) {
        m->state = MONSTER_STATE_ATTACK;
        return true;
    }

    if (distance > MONSTER_SIGHT_RANGE ||
        !map_has_line_of_sight(floor, (Position){ m->x, m->y },
                              (Position){ px, py })) {
        m->state = MONSTER_STATE_IDLE;
        return false;
    }

    m->state = MONSTER_STATE_CHASE;
    if (!monster_find_next_step(floor, m, monsters, count, px, py,
                                &nextX, &nextY)) {
        return false;
    }

    m->x = nextX;
    m->y = nextY;
    return true;
}
