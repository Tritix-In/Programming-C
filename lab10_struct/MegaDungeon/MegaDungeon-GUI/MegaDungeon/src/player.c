#include "player.h"
#include <string.h>

/**
 * @brief Создаёт персонажа с начальными характеристиками и пустым инвентарём.
 */
ActionResult player_init(Player *player, const char *name, int startX, int startY) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }

    memset(player, 0, sizeof(Player));

    if (name != NULL && name[0] != '\0') {
        strncpy(player->name, name, MAX_NAME_LENGTH - 1);
        player->name[MAX_NAME_LENGTH - 1] = '\0';
    } else {
        strncpy(player->name, "Knight", MAX_NAME_LENGTH - 1);
        player->name[MAX_NAME_LENGTH - 1] = '\0';
    }

    player->baseMaxHealth = PLAYER_START_HP;
    player->maxHealth = PLAYER_START_HP;
    player->health = PLAYER_START_HP;

    player->baseStrength = PLAYER_START_STRENGTH;
    player->baseDefense = PLAYER_START_DEFENSE;
    player->baseAgility = PLAYER_START_AGILITY;
    player->baseCritChance = PLAYER_START_CRIT;

    player->level = 1;
    player->experience = 0;
    player->pos.x = startX;
    player->pos.y = startY;

    inventory_init(&player->inventory, DEFAULT_INVENTORY_CAPACITY);
    player_recalculate_stats(player);

    return RESULT_OK;
}

/**
 * @brief Пересчитывает итоговые характеристики с учётом экипировки.
 */
void player_recalculate_stats(Player *player) {
    if (player == NULL) {
        return;
    }

    int bonusDamage = 0;
    int bonusDefense = 0;
    int bonusHealth = 0;
    int bonusAgility = 0;
    float bonusCrit = 0.0f;

    for (int i = 0; i < SLOT_COUNT; ++i) {
        if (player->equipment.hasItem[i]) {
            bonusDamage += player->equipment.slots[i].damageBonus;
            bonusDefense += player->equipment.slots[i].defenseBonus;
            bonusHealth += player->equipment.slots[i].healthBonus;
            bonusAgility += player->equipment.slots[i].agilityBonus;
            bonusCrit += player->equipment.slots[i].critBonus;
        }
    }

    player->maxHealth = player->baseMaxHealth + bonusHealth;
    if (player->maxHealth < 1) {
        player->maxHealth = 1;
    }
    if (player->health > player->maxHealth) {
        player->health = player->maxHealth;
    }

    player->strength = player->baseStrength + bonusDamage;
    player->defense = player->baseDefense + bonusDefense;
    player->agility = player->baseAgility + bonusAgility;
    player->critChance = player->baseCritChance + (float)player->agility * 0.005f + bonusCrit;
    if (player->critChance > 0.75f) {
        player->critChance = 0.75f;
    }
    if (player->critChance < 0.0f) {
        player->critChance = 0.0f;
    }
}

/**
 * @brief Уменьшает здоровье персонажа с защитой от отрицательного значения.
 */
ActionResult player_take_damage(Player *player, int damage) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }
    if (damage < 0) {
        return RESULT_ERR_INVALID_ARG;
    }
    if (!player_is_alive(player)) {
        return RESULT_ERR_DEAD;
    }

    if (damage >= player->health) {
        player->health = 0;
    } else {
        player->health -= damage;
    }

    return RESULT_OK;
}

/**
 * @brief Восстанавливает здоровье, не превышая максимальное значение.
 */
ActionResult player_heal(Player *player, int amount) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }
    if (amount < 0) {
        return RESULT_ERR_INVALID_ARG;
    }
    if (!player_is_alive(player)) {
        return RESULT_ERR_DEAD;
    }

    if (amount >= player->maxHealth - player->health) {
        player->health = player->maxHealth;
    } else {
        player->health += amount;
    }

    return RESULT_OK;
}

/**
 * @brief Проверяет, жив ли персонаж.
 */
bool player_is_alive(const Player *player) {
    if (player == NULL) {
        return false;
    }
    return player->health > 0;
}

/**
 * @brief Возвращает требуемый опыт для следующего уровня.
 */
int player_get_exp_requirement(int level) {
    if (level < 1) {
        level = 1;
    }
    return PLAYER_BASE_EXP_REQ * level;
}

/**
 * @brief Повышает уровень и базовые характеристики персонажа.
 */
ActionResult player_level_up(Player *player) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }
    if (!player_is_alive(player)) {
        return RESULT_ERR_DEAD;
    }

    player->level++;
    player->baseMaxHealth += 15;
    player->baseStrength += 3;
    player->baseDefense += 2;
    player->baseAgility += 1;

    player_recalculate_stats(player);
    player->health = player->maxHealth;

    return RESULT_OK;
}

/**
 * @brief Начисляет опыт и обрабатывает повышение уровня.
 */
ActionResult player_add_experience(Player *player, int exp) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }
    if (exp < 0) {
        return RESULT_ERR_INVALID_ARG;
    }
    if (!player_is_alive(player)) {
        return RESULT_ERR_DEAD;
    }

    player->experience += exp;

    while (player->experience >= player_get_exp_requirement(player->level)) {
        player->experience -= player_get_exp_requirement(player->level);
        player_level_up(player);}

    return RESULT_OK;
}

/**
 * @brief Копирует текущие характеристики в структуру PlayerStats.
 */
ActionResult player_get_stats(const Player *player, PlayerStats *outStats) {
    if (player == NULL || outStats == NULL) {
        return RESULT_ERR_NULL;
    }

    outStats->health = player->health;
    outStats->maxHealth = player->maxHealth;
    outStats->strength = player->strength;
    outStats->defense = player->defense;
    outStats->agility = player->agility;
    outStats->critChance = player->critChance;
    outStats->level = player->level;
    outStats->experience = player->experience;
    outStats->expToNextLevel = player_get_exp_requirement(player->level);

    return RESULT_OK;
}
