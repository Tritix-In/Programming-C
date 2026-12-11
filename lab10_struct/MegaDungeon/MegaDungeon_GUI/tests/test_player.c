#include <assert.h>
#include <stdio.h>
#include "player.h"

/**
 * @brief Выполняет проверку main для автоматического тестирования проекта.
 */
int main(void) {
    Player p;
    assert(player_init(&p, "Arthur", 2, 3) == RESULT_OK);
    assert(player_is_alive(&p) == true);
    assert(p.pos.x == 2 && p.pos.y == 3);
    assert(p.health == PLAYER_START_HP);
    assert(p.strength == PLAYER_START_STRENGTH);

    assert(player_take_damage(&p, 30) == RESULT_OK);
    assert(p.health == PLAYER_START_HP - 30);

    assert(player_heal(&p, 50) == RESULT_OK);
    assert(p.health == PLAYER_START_HP);

    assert(player_add_experience(&p, 320) == RESULT_OK);
    assert(p.level == 3);
    assert(p.experience == 20);
    assert(p.maxHealth == PLAYER_START_HP + 30);
    assert(p.health == p.maxHealth);

    assert(player_take_damage(&p, 9999) == RESULT_OK);
    assert(p.health == 0);
    assert(player_is_alive(&p) == false);
    assert(player_heal(&p, 10) == RESULT_ERR_DEAD);

    printf("test_player passed!\n");
    return 0;
}
