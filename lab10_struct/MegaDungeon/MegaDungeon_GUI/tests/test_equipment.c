#include <assert.h>
#include <stdio.h>
#include "player.h"
#include "item.h"

/**
 * @brief Выполняет проверку main для автоматического тестирования проекта.
 */
int main(void)
{
    Player player;
    Item oldWeapon;
    Item newWeapon;

    assert(player_init(&player, "Test Knight", 1, 1) == RESULT_OK);

    oldWeapon = item_create(1, "Old sword", ITEM_WEAPON, RARITY_COMMON,
                            2, 0, 0, 1, false);
    newWeapon = item_create(2, "New sword", ITEM_WEAPON, RARITY_RARE,
                            7, 0, 0, 1, false);

    assert(inventory_add_item(&player.inventory, &oldWeapon) == RESULT_OK);
    assert(equipment_equip(&player, oldWeapon.id) == RESULT_OK);
    assert(player.strength == player.baseStrength + 2);

    /* Полный инвентарь плюс предмет-замена в стеке: экипировка не должна
       потерять ни старое, ни новое оружие при невозможности обмена. */
    for (int i = 0; i < player.inventory.capacity - 1; ++i) {
        Item potion = item_create(100 + i, "Potion", ITEM_POTION,
                                  RARITY_COMMON, 0, 0, 10, 1, true);
        assert(inventory_add_item(&player.inventory, &potion) == RESULT_OK);
    }
    assert(player.inventory.itemCount == player.inventory.capacity - 1);
    /* Добавляем новое оружие в последний слот, после чего заполняем инвентарь. */
    assert(inventory_add_item(&player.inventory, &newWeapon) == RESULT_OK);
    assert(player.inventory.itemCount == player.inventory.capacity);

    Item extra = item_create(999, "Extra potion", ITEM_POTION,
                             RARITY_COMMON, 0, 0, 5, 1, true);
    assert(inventory_add_item(&player.inventory, &extra) == RESULT_ERR_FULL);

    /* Замена должна завершиться успешно: удаление нового оружия освобождает слот
       для старого. */
    assert(equipment_equip(&player, newWeapon.id) == RESULT_OK);
    assert(player.equipment.slots[SLOT_WEAPON].id == newWeapon.id);
    assert(player.strength == player.baseStrength + 7);
    assert(inventory_find_item(&player.inventory, oldWeapon.id) != NULL);

    assert(inventory_remove_item(&player.inventory, 100, 1) == RESULT_OK);
    assert(equipment_unequip(&player, SLOT_WEAPON) == RESULT_OK);
    assert(!player.equipment.hasItem[SLOT_WEAPON]);
    assert(player.strength == player.baseStrength);
    puts("test_equipment passed!");
    return 0;
}
