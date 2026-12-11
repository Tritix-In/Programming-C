#ifndef MONSTER_H
#define MONSTER_H

#include "common.h"

#define MAX_MONSTERS 32
#define MONSTER_SIGHT_RANGE 6

typedef enum {
    MONSTER_STATE_IDLE,
    MONSTER_STATE_CHASE,
    MONSTER_STATE_ATTACK
} MonsterState;

typedef struct {
    char name[32];
    MonsterType type;
    int hp;
    int maxhp;
    int damage;
    int defense;
    int x;
    int y;
    int exp;
    int boss;      /* 0 обычный, 1 первый бос, 2 второй */
    bool alive;
    MonsterState state;
} Monster;

/* Floor определён в dungeon.h; здесь достаточно объявления тега. */
struct Floor;

void monster_init(Monster *m, MonsterType type, int boss,
                  int x, int y, int floor);

void monster_take_damage(Monster *m, int damage);

Monster *monster_at(Monster *monsters, int count, int x, int y);

bool monster_is_adjacent(const Monster *m, int x, int y);

int monster_boss_for_floor(int floor);

bool monster_turn(Monster *m, struct Floor *floor, int px, int py,
                  Monster *monsters, int count);

#endif
