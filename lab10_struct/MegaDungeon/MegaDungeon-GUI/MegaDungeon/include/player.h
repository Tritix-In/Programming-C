#ifndef PLAYER_H
#define PLAYER_H

#include "common.h"
#include "item.h"

typedef struct {
    int health;
    int maxHealth;
    int strength;
    int defense;
    int agility;
    float critChance;
    int level;
    int experience;
    int expToNextLevel;
} PlayerStats;

typedef struct Player {
    char name[MAX_NAME_LENGTH];

    int health;
    int baseMaxHealth;
    int maxHealth;

    int baseStrength;
    int baseDefense;
    int baseAgility;
    float baseCritChance;

    int strength;
    int defense;
    int agility;
    float critChance;

    int level;
    int experience;
    Position pos;

    Inventory inventory;
    Equipment equipment;
} Player;

ActionResult player_init(Player *player, const char *name, int startX, int startY);
void player_recalculate_stats(Player *player);

ActionResult player_take_damage(Player *player, int damage);
ActionResult player_heal(Player *player, int amount);
bool player_is_alive(const Player *player);

int player_get_exp_requirement(int level);
ActionResult player_add_experience(Player *player, int exp);
ActionResult player_level_up(Player *player);

ActionResult player_get_stats(const Player *player, PlayerStats *outStats);

#endif // PLAYER_H
