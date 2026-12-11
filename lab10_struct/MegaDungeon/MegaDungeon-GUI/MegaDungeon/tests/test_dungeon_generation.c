#include <assert.h>
#include <stdio.h>
#include "dungeon.h"
#include "map.h"

/**
 * @brief Выполняет проверку check_floor для автоматического тестирования проекта.
 */
static void check_floor(const Floor *floor, int expectedFloor)
{
    assert(floor != NULL);
    assert(floor->isGenerated);
    assert(floor->floorNumber == expectedFloor);
    assert(floor->hasLift == dungeon_floor_has_lift(expectedFloor));
    assert(floor_is_reachable(floor, floor->startPosition, floor->stairsDown));

    for (int i = 0; i < floor->monsterCount; ++i) {
        const Monster *monster = &floor->monsters[i];
        assert(map_is_walkable(floor, monster->x, monster->y));
        assert(!(monster->x == floor->startPosition.x &&
                 monster->y == floor->startPosition.y));
        for (int j = i + 1; j < floor->monsterCount; ++j) {
            assert(monster->x != floor->monsters[j].x ||
                   monster->y != floor->monsters[j].y);
        }
        for (int j = 0; j < floor->chestCount; ++j) {
            assert(monster->x != floor->chests[j].pos.x ||
                   monster->y != floor->chests[j].pos.y);
        }
    }

    for (int i = 0; i < floor->chestCount; ++i) {
        const Chest *chest = &floor->chests[i];
        assert(map_is_walkable(floor, chest->pos.x, chest->pos.y));
        for (int j = i + 1; j < floor->chestCount; ++j) {
            assert(chest->pos.x != floor->chests[j].pos.x ||
                   chest->pos.y != floor->chests[j].pos.y);
        }
    }

    if (floor->hasLift) {
        assert(map_is_walkable(floor, floor->liftPosition.x, floor->liftPosition.y));
    }
}

/**
 * @brief Выполняет проверку main для автоматического тестирования проекта.
 */
int main(void)
{
    for (unsigned int seed = 1; seed <= 30; ++seed) {
        Dungeon dungeon;
        assert(dungeon_init(&dungeon, seed * 7919u));
        assert(dungeon_generate_floor(&dungeon, 1));
        assert(dungeon_generate_floor(&dungeon, 5));
        assert(dungeon_generate_floor(&dungeon, 10));

        check_floor(dungeon_get_floor(&dungeon, 1), 1);
        check_floor(dungeon_get_floor(&dungeon, 5), 5);
        check_floor(dungeon_get_floor(&dungeon, 10), 10);

        const Floor *floor5 = dungeon_get_floor(&dungeon, 5);
        const Floor *floor10 = dungeon_get_floor(&dungeon, 10);
        int boss5 = 0;
        int boss10 = 0;
        for (int i = 0; i < floor5->monsterCount; ++i) {
            if (floor5->monsters[i].boss == 1) boss5++;
        }
        for (int i = 0; i < floor10->monsterCount; ++i) {
            if (floor10->monsters[i].boss == 2) boss10++;
        }
        assert(boss5 == 1);
        assert(boss10 == 1);

        dungeon_free(&dungeon);
    }

    puts("test_dungeon_generation passed!");
    return 0;
}
