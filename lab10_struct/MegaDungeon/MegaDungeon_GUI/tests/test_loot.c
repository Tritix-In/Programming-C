#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "player.h"
#include "item.h"

/**
 * @brief Выполняет проверку item_stats_valid для автоматического тестирования проекта.
 */
static bool item_stats_valid(const Item *item) {
    if (item == NULL) {
        return false;
    }
    if (item->rarity < RARITY_COMMON || item->rarity > RARITY_LEGENDARY) {
        return false;
    }
    if (item->type < ITEM_WEAPON || item->type > ITEM_POTION) {
        return false;
    }
    if (item->quantity < 1) {
        return false;
    }
    if (item->damageBonus < 0 || item->defenseBonus < 0 ||
        item->healthBonus < 0 || item->agilityBonus < 0) {
        return false;
    }
    if (item->critBonus < 0.0f) {
        return false;
    }
    if (item->type == ITEM_POTION) {
        return item->isUsable && item->healthBonus > 0;
    }
    return !item->isUsable;
}

/**
 * @brief Выполняет проверку main для автоматического тестирования проекта.
 */
int main(void) {
    /* Одинаковый seed и этаж должны давать одинаковую добычу. */
    unsigned int seedA = 12345u;
    unsigned int seedB = 12345u;
    Item first;
    Item second;

    assert(item_generate(&first, 1, 5, &seedA) == RESULT_OK);
    assert(item_generate(&second, 2, 5, &seedB) == RESULT_OK);
    assert(first.type == second.type);
    assert(first.rarity == second.rarity);
    assert(first.damageBonus == second.damageBonus);
    assert(first.defenseBonus == second.defenseBonus);
    assert(first.healthBonus == second.healthBonus);
    assert(first.agilityBonus == second.agilityBonus);
    assert(item_stats_valid(&first));

    /* Каждый тип экипировки должен попадать в свой слот. */
    ItemType types[] = { ITEM_WEAPON, ITEM_ARMOR, ITEM_HELMET, ITEM_SHIELD, ITEM_ACCESSORY };
    EquipmentSlot expected[] = { SLOT_WEAPON, SLOT_ARMOR, SLOT_HELMET, SLOT_SHIELD, SLOT_ACCESSORY };

    unsigned int slotSeed = 555u;
    for (int i = 0; i < 5; ++i) {
        Item item;
        EquipmentSlot slot;

        assert(item_generate_typed(&item, 100 + i, types[i], RARITY_RARE, 6, &slotSeed) == RESULT_OK);
        assert(item_stats_valid(&item));
        assert(item_is_equippable(&item));
        assert(item_type_to_slot(item.type, &slot) == RESULT_OK);
        assert(slot == expected[i]);
    }

    /* Зелье должно быть расходуемым и восстанавливать здоровье. */
    Item potion;
    unsigned int potionSeed = 42u;
    assert(item_generate_typed(&potion, 200, ITEM_POTION, RARITY_UNCOMMON, 4, &potionSeed) == RESULT_OK);
    assert(potion.isUsable);
    assert(potion.healthBonus > 0);
    assert(!item_is_equippable(&potion));

    /* Бонусы экипировки должны попадать в итоговые характеристики. */
    Player fighter;
    assert(player_init(&fighter, "Looter", 1, 1) == RESULT_OK);

    Item weapon;
    assert(item_generate_typed(&weapon, 300, ITEM_WEAPON, RARITY_EPIC, 8, &potionSeed) == RESULT_OK);
    assert(inventory_add_item(&fighter.inventory, &weapon) == RESULT_OK);
    assert(equipment_equip(&fighter, weapon.id) == RESULT_OK);
    assert(fighter.strength == fighter.baseStrength + weapon.damageBonus);

    Item charm = item_create(301, "Test Charm", ITEM_ACCESSORY, RARITY_RARE, 0, 0, 0, 1, false);
    charm.agilityBonus = 3;
    charm.critBonus = 0.10f;
    assert(inventory_add_item(&fighter.inventory, &charm) == RESULT_OK);
    assert(equipment_equip(&fighter, charm.id) == RESULT_OK);
    assert(fighter.agility == fighter.baseAgility + charm.agilityBonus);
    assert(fighter.critChance > fighter.baseCritChance + 0.10f);

    assert(equipment_unequip(&fighter, SLOT_ACCESSORY) == RESULT_OK);
    assert(fighter.agility == fighter.baseAgility);

    /* Сундук генерирует лут, открывается и перекладывает вещи в инвентарь. */
    Player looter;
    assert(player_init(&looter, "Chest Opener", 2, 2) == RESULT_OK);

    int nextItemId = 500;
    unsigned int chestSeed = 777u;
    Chest chest;
    Position chestPos = { 10, 7 };

    assert(chest_generate(&chest, chestPos, 3, &nextItemId, &chestSeed) == RESULT_OK);
    assert(chest.pos.x == chestPos.x && chest.pos.y == chestPos.y);
    assert(chest.isOpened == false);
    assert(chest.lootCount >= 1 && chest.lootCount <= MAX_CHEST_LOOT);
    assert(nextItemId == 500 + chest.lootCount);

    for (int i = 0; i < chest.lootCount; ++i) {
        assert(item_stats_valid(&chest.loot[i]));
        for (int j = 0; j < i; ++j) {
            assert(chest.loot[i].id != chest.loot[j].id);
        }
    }

    int lootCount = chest.lootCount;
    assert(chest_open(&chest, &looter) == RESULT_OK);
    assert(chest.isOpened == true);
    assert(chest.lootCount == 0);
    assert(looter.inventory.itemCount == lootCount);
    assert(chest_open(&chest, &looter) == RESULT_ERR_INVALID_ARG);

    /* При переполненном инвентаре сундук не должен открываться частично. */
    Chest blockedChest;
    memset(&blockedChest, 0, sizeof(blockedChest));
    blockedChest.lootCount = 1;
    blockedChest.loot[0] = item_create(9000, "Blocked loot", ITEM_POTION,
                                      RARITY_COMMON, 0, 0, 5, 1, true);
    for (int i = looter.inventory.itemCount; i < looter.inventory.capacity; ++i) {
        Item filler = item_create(9100 + i, "Filler", ITEM_POTION,
                                  RARITY_COMMON, 0, 0, 1, 1, true);
        assert(inventory_add_item(&looter.inventory, &filler) == RESULT_OK);
    }
    assert(chest_open(&blockedChest, &looter) == RESULT_ERR_FULL);
    assert(!blockedChest.isOpened);
    assert(blockedChest.lootCount == 1);

    /* Генерация нескольких сундуков на этаже не повторяет координаты. */
    Position freePositions[10];
    for (int i = 0; i < 10; ++i) {
        freePositions[i].x = i * 2;
        freePositions[i].y = i * 3;
    }

    Chest chests[4];
    unsigned int floorSeed = 2024u;
    int idBefore = nextItemId;
    int created = chest_generate_floor(chests, 4, freePositions, 10, 2, &nextItemId, &floorSeed);

    assert(created >= 1 && created <= 4);
    assert(nextItemId > idBefore);

    for (int i = 0; i < created; ++i) {
        assert(chests[i].lootCount >= 1 && chests[i].lootCount <= MAX_CHEST_LOOT);
        for (int j = 0; j < i; ++j) {
            assert(chests[i].pos.x != chests[j].pos.x ||
                   chests[i].pos.y != chests[j].pos.y);
        }
    }

    printf("test_loot passed!\n");
    return 0;
}
