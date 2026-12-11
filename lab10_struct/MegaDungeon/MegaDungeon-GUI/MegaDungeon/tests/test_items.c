#include <assert.h>
#include <stdio.h>
#include "player.h"
#include "item.h"

/**
 * @brief Выполняет проверку main для автоматического тестирования проекта.
 */
int main(void) {
    Player p;
    player_init(&p, "Lancelot", 0, 0);

    Item sword = item_create(1, "Iron Sword", ITEM_WEAPON, RARITY_COMMON, 7, 0, 0, 1, false);
    Item greatSword = item_create(2, "Steel Greatsword", ITEM_WEAPON, RARITY_RARE, 15, 0, 0, 1, false);
    Item potion1 = item_create(10, "Health Potion", ITEM_POTION, RARITY_COMMON, 0, 0, 25, 2, true);
    Item potion2 = item_create(10, "Health Potion", ITEM_POTION, RARITY_COMMON, 0, 0, 25, 3, true);

    assert(inventory_add_item(&p.inventory, &sword) == RESULT_OK);
    assert(inventory_add_item(&p.inventory, &greatSword) == RESULT_OK);
    assert(inventory_add_item(&p.inventory, &potion1) == RESULT_OK);
    assert(inventory_add_item(&p.inventory, &potion2) == RESULT_OK);
    assert(p.inventory.itemCount == 3);

    Item *foundPotion = inventory_find_item(&p.inventory, 10);
    assert(foundPotion != NULL);
    assert(foundPotion->quantity == 5);

    int baseStr = p.strength;
    assert(equipment_equip(&p, 1) == RESULT_OK);
    assert(p.strength == baseStr + 7);

    assert(equipment_equip(&p, 2) == RESULT_OK);
    assert(p.strength == baseStr + 15);
    assert(inventory_find_item(&p.inventory, 1) != NULL);

    assert(equipment_unequip(&p, SLOT_WEAPON) == RESULT_OK);
    assert(p.strength == baseStr);

    player_take_damage(&p, 40);
    assert(item_use(&p, 10) == RESULT_OK);
    assert(p.health == PLAYER_START_HP - 15);
    assert(inventory_find_item(&p.inventory, 10)->quantity == 4);

    printf("test_items passed!\n");
    return 0;
}
