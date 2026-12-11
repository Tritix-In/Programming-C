#include <assert.h>
#include <stdio.h>
#include "dungeon.h"
#include "monster.h"
#include "map.h"

/**
 * @brief Выполняет проверку main для автоматического тестирования проекта.
 */
int main(void)
{
    Floor floor;
    Monster monsters[1];
    Position player = { 4, 3 };

    assert(floor_init(&floor, 1, 7, 7, 123u));
    map_fill(&floor, TILE_FLOOR);
    assert(map_set_tile(&floor, 2, 1, TILE_WALL));

    monster_init(&monsters[0], MONSTER_GOBLIN, 0, 1, 1, 1);
    assert(monster_turn(&monsters[0], &floor, player.x, player.y,
                        monsters, 1));
    assert(map_is_walkable(&floor, monsters[0].x, monsters[0].y));
    assert(!(monsters[0].x == 2 && monsters[0].y == 1));
    assert(monsters[0].x != 1 || monsters[0].y != 1);

    floor_free(&floor);
    puts("test_monster_path passed!");
    return 0;
}
