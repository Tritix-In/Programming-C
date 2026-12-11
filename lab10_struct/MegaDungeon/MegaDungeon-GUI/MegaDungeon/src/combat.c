#include "combat.h"

#include <limits.h>

/**
 * @brief Рассчитывает итоговый урон с учётом защиты.
 */
int combat_calculate_damage(int attack, int defense)
{
    long long damage = (long long)attack - (long long)defense;
    if (damage < 1) return 1;
    if (damage > INT_MAX) return INT_MAX;
    return (int)damage;
}

/**
 * @brief Наносит урон выбранному монстру.
 */
int combat_attack(Monster *target, int attack)
{
    if (!target || !target->alive) return 0;

    int damage = combat_calculate_damage(attack, target->defense);
    monster_take_damage(target, damage);
    return damage;
}

/**
 * @brief Рассчитывает урон монстра по защите игрока.
 */
int combat_monster_attack(const Monster *attacker, int player_defense)
{
    if (!attacker || !attacker->alive) return 0;
    return combat_calculate_damage(attacker->damage, player_defense);
}

/**
 * @brief Выполняет действия всех живых монстров в течение фазы.
 */
int combat_monster_phase(Monster *monsters, int count, struct Floor *floor,
                         int px, int py, int player_defense, int *player_hp)
{
    if (!monsters || !player_hp || *player_hp <= 0) return 0;

    int total_damage = 0;

    for (int i = 0; i < count; i++) {
        Monster *m = &monsters[i];
        if (!m->alive) continue;

        if (monster_is_adjacent(m, px, py)) {
            int damage = combat_monster_attack(m, player_defense);
            *player_hp -= damage;
            total_damage += damage;
            m->state = MONSTER_STATE_ATTACK;

            if (*player_hp <= 0) {
                *player_hp = 0;
                break;
            }
        } else {
            monster_turn(m, floor, px, py, monsters, count);
        }
    }

    return total_damage;
}

/**
 * @brief Возвращает награду опыта за побеждённого монстра.
 */
int combat_reward_exp(const Monster *m)
{
    if (!m || m->alive) return 0;
    return m->exp;
}
