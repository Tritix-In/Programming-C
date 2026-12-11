#ifndef COMBAT_H
#define COMBAT_H

#include "monster.h"

struct Floor;

int combat_calculate_damage(int attack, int defense);

int combat_attack(Monster *target, int attack);

int combat_monster_attack(const Monster *attacker, int player_defense);

int combat_monster_phase(Monster *monsters, int count, struct Floor *floor,
                         int px, int py, int player_defense, int *player_hp);

int combat_reward_exp(const Monster *m);

#endif
