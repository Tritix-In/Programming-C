#include "monster.h"
#include "dungeon.h"
#include "map.h"

#include <stdlib.h>
#include <string.h>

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

void monster_take_damage(Monster *m, int damage)
{
    if (!m || !m->alive) return;
    if (damage < 0) damage = 0;

    m->hp -= damage;
    if (m->hp <= 0) {
        m->hp = 0;
        m->alive = false;
    }
}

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

bool monster_is_adjacent(const Monster *m, int x, int y)
{
    if (!m) return false;

    int dx = m->x - x;
    int dy = m->y - y;

    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;

    return dx + dy == 1;
}

int monster_boss_for_floor(int floor)
{
    if (floor <= 0) return 0;

    /* Сначала десятки, потом пятёрки: 10 делится и на 5. */
    if (floor % 10 == 0) return 2;  /* 10, 20, 30, ... */
    if (floor % 5 == 0)  return 1;  /* 5, 15, 25, ...  */

    return 0;
}

static bool monster_can_move(struct Floor *floor, Monster *monsters,
                             int count, int x, int y, int px, int py)
{
    if (x == px && y == py) return false;
    if (!map_is_walkable(floor, x, y)) return false;
    if (monster_at(monsters, count, x, y) != NULL) return false;
    return true;
}

bool monster_turn(Monster *m, struct Floor *floor, int px, int py,
                  Monster *monsters, int count)
{
    if (m == NULL || !m->alive) return false;

    int dx = px - m->x;
    int dy = py - m->y;
    int dist = abs(dx) + abs(dy);

    /* Монстр и игрок в одной клетке — стоим. */
    if (dist == 0) {
        m->state = MONSTER_STATE_IDLE;
        return false;
    }

    /* Игрок рядом — атакуем. Урон наносит combat.c. */
    if (dist == 1) {
        m->state = MONSTER_STATE_ATTACK;
        return true;
    }

    /* Игрок далеко — стоим. */
    if (dist > MONSTER_SIGHT_RANGE) {
        m->state = MONSTER_STATE_IDLE;
        return false;
    }

    /* Игрок в радиусе видимости — идём к нему. */
    m->state = MONSTER_STATE_CHASE;

    int nx = m->x;
    int ny = m->y;

    /* Шаг по той оси, где расстояние больше. */
    if (abs(dx) >= abs(dy)) {
        nx += (dx > 0) ? 1 : -1;
    } else {
        ny += (dy > 0) ? 1 : -1;
    }

    if (monster_can_move(floor, monsters, count, nx, ny, px, py)) {
        m->x = nx;
        m->y = ny;
        return true;
    }

    /* Если основная ось закрыта, пробуем другую. */
    nx = m->x;
    ny = m->y;

    if (abs(dx) >= abs(dy)) {
        ny += (dy > 0) ? 1 : (dy < 0 ? -1 : 0);
    } else {
        nx += (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
    }

    if ((nx != m->x || ny != m->y) &&
        monster_can_move(floor, monsters, count, nx, ny, px, py)) {
        m->x = nx;
        m->y = ny;
        return true;
    }

    return false;
}