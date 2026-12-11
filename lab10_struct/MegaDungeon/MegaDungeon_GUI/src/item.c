#include "item.h"
#include "player.h"
#include <string.h>
#include <limits.h>

/**
 * @brief Создаёт предмет и заполняет его базовые поля.
 */
Item item_create(int id, const char *name, ItemType type, ItemRarity rarity,
                 int dmgBonus, int defBonus, int hpBonus, int quantity, bool isUsable) {
    Item item;
    memset(&item, 0, sizeof(Item));

    item.id = id;
    if (name != NULL) {
        strncpy(item.name, name, MAX_NAME_LENGTH - 1);
        item.name[MAX_NAME_LENGTH - 1] = '\0';
    }
    item.type = type;
    item.rarity = rarity;
    item.damageBonus = dmgBonus;
    item.defenseBonus = defBonus;
    item.healthBonus = hpBonus;
    item.quantity = (quantity > 0) ? quantity : 1;
    item.isUsable = isUsable;

    return item;
}

/* =========================
   ГЕНЕРАЦИЯ ДОБЫЧИ
   ========================= */

/**
 * @brief Продвигает состояние детерминированного генератора случайных чисел.
 */
unsigned int item_random_next(unsigned int *state) {
    if (state == NULL) {
        return 0;
    }

    unsigned int x = *state;
    if (x == 0) {
        x = 0x9E3779B9u;
    }

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;

    *state = x;
    return x;
}

/**
 * @brief Возвращает псевдослучайное целое число в заданном диапазоне.
 */
int item_random_range(unsigned int *state, int minValue, int maxValue) {
    if (minValue > maxValue) {
        int tmp = minValue;
        minValue = maxValue;
        maxValue = tmp;
    }

    uint64_t span = (uint64_t)((int64_t)maxValue - (int64_t)minValue) + 1u;
    if (state == NULL) {
        return minValue;
    }

    return (int)((int64_t)minValue +
                 (int64_t)((uint64_t)item_random_next(state) % span));
}

/**
 * @brief Проверяет вероятность с помощью переданного генератора.
 */
bool item_random_chance(unsigned int *state, float chance) {
    if (state == NULL || !(chance > 0.0f)) {
        return false;
    }
    if (chance >= 1.0f) {
        return true;
    }

    unsigned int threshold = (unsigned int)(chance * 10000.0f);
    return (item_random_next(state) % 10000u) < threshold;
}

/**
 * @brief Возвращает текстовое название редкости предмета.
 */
const char *item_rarity_name(ItemRarity rarity) {
    switch (rarity) {
        case RARITY_COMMON:    return "Common";
        case RARITY_UNCOMMON:  return "Uncommon";
        case RARITY_RARE:      return "Rare";
        case RARITY_EPIC:      return "Epic";
        case RARITY_LEGENDARY: return "Legendary";
        default:               return "Unknown";
    }
}

/**
 * @brief Возвращает текстовое название типа предмета.
 */
const char *item_type_name(ItemType type) {
    switch (type) {
        case ITEM_WEAPON:    return "Weapon";
        case ITEM_ARMOR:     return "Armor";
        case ITEM_HELMET:    return "Helmet";
        case ITEM_SHIELD:    return "Shield";
        case ITEM_ACCESSORY: return "Accessory";
        case ITEM_POTION:    return "Potion";
        default:             return "Item";
    }
}

/**
 * @brief Подбирает название предмета по типу и редкости.
 */
static const char *item_name_for(ItemType type, ItemRarity rarity) {
    static const char *const names[6][5] = {
        { "Rusty Dagger",  "Short Sword",   "Longsword",    "Warblade",     "Dragonfang" },
        { "Leather Armor", "Chainmail",     "Scale Armor",  "Plate Armor",  "Dragonscale Armor" },
        { "Cloth Cap",     "Leather Helm",  "Iron Helm",    "Knight Helm",  "Crown of Kings" },
        { "Wooden Shield", "Buckler",       "Iron Shield",  "Tower Shield", "Aegis" },
        { "Copper Ring",   "Silver Amulet", "Jade Charm",   "Ruby Talisman", "Star Pendant" },
        { "Minor Potion",  "Healing Potion", "Greater Potion", "Superior Potion", "Elixir of Life" }
    };

    int typeIndex = (int)type;
    int rarityIndex = (int)rarity;

    if (typeIndex < 0 || typeIndex > 5) {
        typeIndex = 0;
    }
    if (rarityIndex < 0 || rarityIndex > 4) {
        rarityIndex = 0;
    }

    return names[typeIndex][rarityIndex];
}

/**
 * @brief Возвращает базовый бюджет характеристик для редкости.
 */
static int item_rarity_power(ItemRarity rarity) {
    switch (rarity) {
        case RARITY_COMMON:    return 6;
        case RARITY_UNCOMMON:  return 10;
        case RARITY_RARE:      return 16;
        case RARITY_EPIC:      return 24;
        case RARITY_LEGENDARY: return 36;
        default:               return 6;
    }
}

/**
 * @brief Вычисляет бюджет характеристик с учётом глубины этажа.
 */
static int item_stat_budget(ItemRarity rarity, int floorLevel) {
    int depth = (floorLevel < 1) ? 1 : floorLevel;
    int power = item_rarity_power(rarity);
    int budget = power + (power * (depth - 1)) / 4;

    return (budget < 1) ? 1 : budget;
}

/**
 * @brief Выбирает редкость предмета с учётом номера этажа.
 */
ItemRarity item_roll_rarity(unsigned int *seed, int floorLevel) {
    int depth = (floorLevel < 1) ? 1 : floorLevel;

    int weights[5];
    weights[RARITY_COMMON] = 60 - depth;
    weights[RARITY_UNCOMMON] = 25 + depth / 2;
    weights[RARITY_RARE] = 10 + depth;
    weights[RARITY_EPIC] = 4 + depth * 3 / 4;
    weights[RARITY_LEGENDARY] = 1 + depth / 2;

    if (weights[RARITY_COMMON] < 15) {
        weights[RARITY_COMMON] = 15;
    }

    int total = 0;
    for (int i = 0; i < 5; ++i) {
        total += weights[i];
    }

    int roll = item_random_range(seed, 1, total);
    int cumulative = 0;

    for (int i = 0; i < 5; ++i) {
        cumulative += weights[i];
        if (roll <= cumulative) {
            return (ItemRarity)i;
        }
    }

    return RARITY_COMMON;
}

/**
 * @brief Выбирает тип предмета по весам генерации.
 */
static ItemType item_roll_type(unsigned int *seed) {
    static const int weights[6] = { 22, 18, 12, 12, 14, 22 };
    int total = 0;

    for (int i = 0; i < 6; ++i) {
        total += weights[i];
    }

    int roll = item_random_range(seed, 1, total);
    int cumulative = 0;

    for (int i = 0; i < 6; ++i) {
        cumulative += weights[i];
        if (roll <= cumulative) {
            return (ItemType)i;
        }
    }

    return ITEM_WEAPON;
}

/**
 * @brief Генерирует зелье с величиной восстановления здоровья.
 */
ActionResult item_generate_potion(Item *out, int id, ItemRarity rarity,
                                  int floorLevel, unsigned int *seed) {
    if (out == NULL || seed == NULL) {
        return RESULT_ERR_NULL;
    }
    if (rarity < RARITY_COMMON || rarity > RARITY_LEGENDARY) {
        return RESULT_ERR_INVALID_ARG;
    }
    if (floorLevel < 1) {
        floorLevel = 1;
    }

    int budget = item_stat_budget(rarity, floorLevel);
    int healing = budget * 4 + item_random_range(seed, 0, budget);

    Item item = item_create(id, item_name_for(ITEM_POTION, rarity), ITEM_POTION,
                            rarity, 0, 0, healing, 1, true);
    snprintf(item.description, MAX_DESC_LENGTH,
             "%s healing potion recovered on floor %d. Restores %d health.",
             item_rarity_name(rarity), floorLevel, healing);

    *out = item;
    return RESULT_OK;
}

/**
 * @brief Генерирует предмет заданного типа и редкости.
 */
ActionResult item_generate_typed(Item *out, int id, ItemType type, ItemRarity rarity,
                                 int floorLevel, unsigned int *seed) {
    if (out == NULL || seed == NULL) {
        return RESULT_ERR_NULL;
    }
    if (type < ITEM_WEAPON || type > ITEM_POTION) {
        return RESULT_ERR_INVALID_ARG;
    }
    if (rarity < RARITY_COMMON || rarity > RARITY_LEGENDARY) {
        return RESULT_ERR_INVALID_ARG;
    }
    if (floorLevel < 1) {
        floorLevel = 1;
    }

    if (type == ITEM_POTION) {
        return item_generate_potion(out, id, rarity, floorLevel, seed);
    }

    int budget = item_stat_budget(rarity, floorLevel);
    budget += item_random_range(seed, 0, budget / 3);

    int damageBonus = 0;
    int defenseBonus = 0;
    int healthBonus = 0;
    int agilityBonus = 0;
    float critBonus = 0.0f;

    switch (type) {
        case ITEM_WEAPON:
            damageBonus = budget;
            if (item_random_chance(seed, 0.35f)) {
                agilityBonus = budget / 4 + 1;
            }
            if (item_random_chance(seed, 0.25f)) {
                critBonus = 0.01f * (float)((int)rarity + 1);
            }
            break;

        case ITEM_ARMOR:
            defenseBonus = budget / 2 + 1;
            healthBonus = budget * 2;
            break;

        case ITEM_HELMET:
            defenseBonus = budget / 3 + 1;
            healthBonus = budget;
            agilityBonus = budget / 4;
            break;

        case ITEM_SHIELD:
            defenseBonus = budget / 2 + 1;
            healthBonus = budget;
            break;

        case ITEM_ACCESSORY: {
            int focus = item_random_range(seed, 0, 3);
            if (focus == 0) {
                agilityBonus = budget / 2 + 1;
                critBonus = 0.01f * (float)((int)rarity + 1);
            } else if (focus == 1) {
                healthBonus = budget * 2;
            } else if (focus == 2) {
                damageBonus = budget / 2 + 1;
                critBonus = 0.01f * (float)((int)rarity + 1) / 2.0f;
            } else {
                defenseBonus = budget / 2 + 1;
                healthBonus = budget;
            }
            break;
        }

        default:
            return RESULT_ERR_INVALID_ARG;
    }

    Item item = item_create(id, item_name_for(type, rarity), type, rarity,
                            damageBonus, defenseBonus, healthBonus, 1, false);
    item.agilityBonus = agilityBonus;
    item.critBonus = critBonus;

    snprintf(item.description, MAX_DESC_LENGTH,
             "%s %s from floor %d. DMG %d, DEF %d, HP %d, AGI %d, CRIT %.2f.",
             item_rarity_name(rarity), item_type_name(type), floorLevel,
             damageBonus, defenseBonus, healthBonus, agilityBonus,
             (double)critBonus);

    *out = item;
    return RESULT_OK;
}

/**
 * @brief Генерирует случайный предмет для указанного этажа.
 */
ActionResult item_generate(Item *out, int id, int floorLevel, unsigned int *seed) {
    if (out == NULL || seed == NULL) {
        return RESULT_ERR_NULL;
    }
    if (floorLevel < 1) {
        floorLevel = 1;
    }

    ItemType type = item_roll_type(seed);
    ItemRarity rarity = item_roll_rarity(seed, floorLevel);

    return item_generate_typed(out, id, type, rarity, floorLevel, seed);
}

/**
 * @brief Проверяет, можно ли надеть предмет.
 */
bool item_is_equippable(const Item *item) {
    EquipmentSlot slot;

    if (item == NULL) {
        return false;
    }

    return item_type_to_slot(item->type, &slot) == RESULT_OK;
}

/**
 * @brief Инициализирует инвентарь с заданной вместимостью.
 */
ActionResult inventory_init(Inventory *inv, int capacity) {
    if (inv == NULL) {
        return RESULT_ERR_NULL;
    }
    if (capacity <= 0 || capacity > DEFAULT_INVENTORY_CAPACITY) {
        return RESULT_ERR_INVALID_ARG;
    }

    memset(inv, 0, sizeof(Inventory));
    inv->itemCount = 0;
    inv->capacity = capacity;
    return RESULT_OK;
}

/**
 * @brief Проверяет, заполнен ли инвентарь.
 */
bool inventory_is_full(const Inventory *inv) {
    if (inv == NULL) {
        return true;
    }
    return inv->itemCount >= inv->capacity;
}

/**
 * @brief Находит предмет по идентификатору в изменяемом инвентаре.
 */
Item *inventory_find_item(Inventory *inv, int itemId) {
    if (inv == NULL) {
        return NULL;
    }
    for (int i = 0; i < inv->itemCount; ++i) {
        if (inv->items[i].id == itemId) {
            return &inv->items[i];
        }
    }
    return NULL;
}

/**
 * @brief Находит предмет по идентификатору в константном инвентаре.
 */
const Item *inventory_find_item_const(const Inventory *inv, int itemId) {
    if (inv == NULL) {
        return NULL;
    }
    for (int i = 0; i < inv->itemCount; ++i) {
        if (inv->items[i].id == itemId) {
            return &inv->items[i];
        }
    }
    return NULL;
}

/**
 * @brief Добавляет предмет в инвентарь атомарно, соблюдая лимит стека.
 */
ActionResult inventory_add_item(Inventory *inv, const Item *item) {
    if (inv == NULL || item == NULL) {
        return RESULT_ERR_NULL;
    }
    if (item->quantity <= 0) {
        return RESULT_ERR_INVALID_ARG;
    }

    if (inv->capacity <= 0 || inv->capacity > DEFAULT_INVENTORY_CAPACITY ||
        inv->itemCount < 0 || inv->itemCount > inv->capacity) {
        return RESULT_ERR_INVALID_ARG;
    }

    /* Расходуемые предметы одного ID складываются, но не превышают лимит. */
    Inventory updated = *inv;
    int remaining = item->quantity;

    if (item->isUsable) {
        for (int i = 0; i < updated.itemCount && remaining > 0; ++i) {
            Item *existing = &updated.items[i];
            if (existing->id != item->id || !existing->isUsable) continue;
            int room = MAX_ITEM_STACK - existing->quantity;
            int moved = (remaining < room) ? remaining : room;
            if (moved > 0) {
                existing->quantity += moved;
                remaining -= moved;
            }
        }
    } else if (remaining != 1) {
        return RESULT_ERR_INVALID_ARG;
    }

    while (remaining > 0) {
        if (updated.itemCount >= updated.capacity) {
            return RESULT_ERR_FULL;
        }
        updated.items[updated.itemCount] = *item;
        if (item->isUsable && remaining > MAX_ITEM_STACK) {
            updated.items[updated.itemCount].quantity = MAX_ITEM_STACK;
            remaining -= MAX_ITEM_STACK;
        } else {
            updated.items[updated.itemCount].quantity = remaining;
            remaining = 0;
        }
        updated.itemCount++;
    }

    *inv = updated;
    return RESULT_OK;
}

/**
 * @brief Удаляет заданное количество предмета по идентификатору.
 */
ActionResult inventory_remove_item(Inventory *inv, int itemId, int quantity) {
    if (inv == NULL) {
        return RESULT_ERR_NULL;
    }
    if (quantity <= 0) {
        return RESULT_ERR_INVALID_ARG;
    }

    int totalQuantity = 0;
    for (int i = 0; i < inv->itemCount; ++i) {
        if (inv->items[i].id == itemId) {
            if (inv->items[i].quantity > INT_MAX - totalQuantity) {
                totalQuantity = INT_MAX;
                break;
            }
            totalQuantity += inv->items[i].quantity;
        }
    }
    if (totalQuantity == 0) return RESULT_ERR_NOT_FOUND;
    if (totalQuantity < quantity) return RESULT_ERR_INVALID_ARG;

    int remaining = quantity;
    for (int i = 0; i < inv->itemCount && remaining > 0;) {
        if (inv->items[i].id != itemId) {
            ++i;
            continue;
        }

        if (inv->items[i].quantity > remaining) {
            inv->items[i].quantity -= remaining;
            remaining = 0;
        } else {
            remaining -= inv->items[i].quantity;
            for (int j = i; j < inv->itemCount - 1; ++j) {
                inv->items[j] = inv->items[j + 1];
            }
            --inv->itemCount;
            memset(&inv->items[inv->itemCount], 0, sizeof(Item));
        }
    }

    return RESULT_OK;
}

/**
 * @brief Использует расходуемый предмет и удаляет его из инвентаря.
 */
ActionResult item_use(Player *player, int itemId) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }
    if (!player_is_alive(player)) {
        return RESULT_ERR_DEAD;
    }

    Item *item = inventory_find_item(&player->inventory, itemId);
    if (item == NULL) {
        return RESULT_ERR_NOT_FOUND;
    }
    if (!item->isUsable) {
        return RESULT_ERR_NOT_USABLE;
    }

    if (item->type == ITEM_POTION && item->healthBonus > 0) {
        ActionResult healRes = player_heal(player, item->healthBonus);
        if (healRes != RESULT_OK) {
            return healRes;
        }
    }

    return inventory_remove_item(&player->inventory, itemId, 1);
}

/**
 * @brief Определяет слот экипировки для типа предмета.
 */
ActionResult item_type_to_slot(ItemType type, EquipmentSlot *outSlot) {
    if (outSlot == NULL) {
        return RESULT_ERR_NULL;
    }

    switch (type) {
        case ITEM_WEAPON:
            *outSlot = SLOT_WEAPON;
            return RESULT_OK;
        case ITEM_ARMOR:
            *outSlot = SLOT_ARMOR;
            return RESULT_OK;
        case ITEM_HELMET:
            *outSlot = SLOT_HELMET;
            return RESULT_OK;
        case ITEM_SHIELD:
            *outSlot = SLOT_SHIELD;
            return RESULT_OK;
        case ITEM_ACCESSORY:
            *outSlot = SLOT_ACCESSORY;
            return RESULT_OK;
        default:
            return RESULT_ERR_NOT_EQUIPPABLE;
    }
}

/**
 * @brief Надевает предмет и безопасно заменяет предмет в том же слоте.
 */
ActionResult equipment_equip(Player *player, int itemId) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }

    Item *invItem = inventory_find_item(&player->inventory, itemId);
    if (invItem == NULL) {
        return RESULT_ERR_NOT_FOUND;
    }

    EquipmentSlot slot;
    ActionResult slotRes = item_type_to_slot(invItem->type, &slot);
    if (slotRes != RESULT_OK) {
        return slotRes;
    }

    /* Снимок нужен для атомарной замены: при нехватке места состояние не меняется. */
    Player backup = *player;
    Item newEquip = *invItem;
    newEquip.quantity = 1;

    ActionResult remRes = inventory_remove_item(&player->inventory, itemId, 1);
    if (remRes != RESULT_OK) {
        return remRes;
    }

    if (player->equipment.hasItem[slot]) {
        Item oldEquip = player->equipment.slots[slot];
        ActionResult addRes = inventory_add_item(&player->inventory, &oldEquip);
        if (addRes != RESULT_OK) {
            *player = backup;
            return addRes;
        }
    }

    player->equipment.slots[slot] = newEquip;
    player->equipment.hasItem[slot] = true;
    player_recalculate_stats(player);
    return RESULT_OK;
}

/**
 * @brief Снимает предмет из выбранного слота и помещает его в инвентарь.
 */
ActionResult equipment_unequip(Player *player, EquipmentSlot slot) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }
    if (slot < SLOT_WEAPON || slot >= SLOT_COUNT) {
        return RESULT_ERR_INVALID_SLOT;
    }
    if (!player->equipment.hasItem[slot]) {
        return RESULT_ERR_NOT_FOUND;
    }

    Item unequipped = player->equipment.slots[slot];
    ActionResult addRes = inventory_add_item(&player->inventory, &unequipped);
    if (addRes != RESULT_OK) {
        return addRes;
    }

    memset(&player->equipment.slots[slot], 0, sizeof(Item));
    player->equipment.hasItem[slot] = false;

    player_recalculate_stats(player);
    return RESULT_OK;
}

/* =========================
   ГЕНЕРАЦИЯ СУНДУКОВ
   ========================= */

/**
 * @brief Проверяет, занята ли позиция другим сундуком.
 */
static bool chest_position_used(const Chest *chests, int count, Position pos) {
    for (int i = 0; i < count; ++i) {
        if (chests[i].pos.x == pos.x && chests[i].pos.y == pos.y) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Выбирает редкость сундука с учётом глубины.
 */
ItemRarity chest_roll_rarity(unsigned int *seed, int floorLevel) {
    int depth = (floorLevel < 1) ? 1 : floorLevel;

    int weights[5];
    weights[RARITY_COMMON] = 70 - depth * 2;
    weights[RARITY_UNCOMMON] = 20 + depth;
    weights[RARITY_RARE] = 7 + depth;
    weights[RARITY_EPIC] = 2 + depth / 2;
    weights[RARITY_LEGENDARY] = 1 + depth / 4;

    if (weights[RARITY_COMMON] < 20) {
        weights[RARITY_COMMON] = 20;
    }

    int total = 0;
    for (int i = 0; i < 5; ++i) {
        total += weights[i];
    }

    int roll = item_random_range(seed, 1, total);
    int cumulative = 0;

    for (int i = 0; i < 5; ++i) {
        cumulative += weights[i];
        if (roll <= cumulative) {
            return (ItemRarity)i;
        }
    }

    return RARITY_COMMON;
}

/**
 * @brief Определяет количество предметов в сундуке.
 */
int chest_roll_loot_count(ItemRarity rarity, unsigned int *seed) {
    int count = 1;

    switch (rarity) {
        case RARITY_COMMON:
            count = 1;
            break;
        case RARITY_UNCOMMON:
            count = item_random_range(seed, 1, 2);
            break;
        case RARITY_RARE:
            count = item_random_range(seed, 2, 3);
            break;
        case RARITY_EPIC:
            count = item_random_range(seed, 2, 3);
            break;
        case RARITY_LEGENDARY:
            count = item_random_range(seed, 3, 4);
            break;
        default:
            count = 1;
            break;
    }

    if (count > MAX_CHEST_LOOT) {
        count = MAX_CHEST_LOOT;
    }
    if (count < 0) {
        count = 0;
    }

    return count;
}

/**
 * @brief Генерирует содержимое сундука и уникальные идентификаторы предметов.
 */
ActionResult chest_generate_loot(Chest *chest, int floorLevel,
                                 int *nextItemId, unsigned int *seed) {
    if (chest == NULL || nextItemId == NULL || seed == NULL) {
        return RESULT_ERR_NULL;
    }
    if (floorLevel < 1) {
        floorLevel = 1;
    }

    if (chest->rarity < RARITY_COMMON || chest->rarity > RARITY_LEGENDARY) {
        chest->rarity = RARITY_COMMON;
    }

    memset(chest->loot, 0, sizeof(chest->loot));
    chest->lootCount = 0;

    int count = chest_roll_loot_count(chest->rarity, seed);
    int depthBonus = (floorLevel - 1) / 10;

    for (int i = 0; i < count; ++i) {
        int targetRarity = (int)chest->rarity + item_random_range(seed, -1, 1) + depthBonus;
        if (targetRarity < (int)RARITY_COMMON) {
            targetRarity = (int)RARITY_COMMON;
        }
        if (targetRarity > (int)RARITY_LEGENDARY) {
            targetRarity = (int)RARITY_LEGENDARY;
        }

        ItemType type = item_roll_type(seed);
        Item item;

        ActionResult res = item_generate_typed(&item, (*nextItemId)++, type,
                                                (ItemRarity)targetRarity,
                                                floorLevel, seed);
        if (res != RESULT_OK) {
            return res;
        }

        chest->loot[chest->lootCount] = item;
        chest->lootCount++;
    }

    return RESULT_OK;
}

/**
 * @brief Создаёт сундук в заданной позиции и генерирует его добычу.
 */
ActionResult chest_generate(Chest *chest, Position pos, int floorLevel,
                            int *nextItemId, unsigned int *seed) {
    if (chest == NULL || nextItemId == NULL || seed == NULL) {
        return RESULT_ERR_NULL;
    }
    if (floorLevel < 1) {
        floorLevel = 1;
    }

    memset(chest, 0, sizeof(Chest));
    chest->pos = pos;
    chest->rarity = chest_roll_rarity(seed, floorLevel);
    chest->isOpened = false;

    return chest_generate_loot(chest, floorLevel, nextItemId, seed);
}

/**
 * @brief Создаёт несколько сундуков на этаже в свободных позициях.
 */
int chest_generate_floor(Chest *chests, int maxChests,
                         const Position *positions, int positionCount,
                         int floorLevel, int *nextItemId, unsigned int *seed) {
    if (chests == NULL || positions == NULL || nextItemId == NULL || seed == NULL) {
        return 0;
    }
    if (maxChests <= 0 || positionCount <= 0) {
        return 0;
    }

    int available = (maxChests < positionCount) ? maxChests : positionCount;
    if (available > MAX_CHESTS_PER_FLOOR) {
        available = MAX_CHESTS_PER_FLOOR;
    }

    int count = item_random_range(seed, 1, available);
    int created = 0;

    while (created < count) {
        int chosen = -1;
        int attempts = positionCount * 2 + 4;

        for (int attempt = 0; attempt < attempts; ++attempt) {
            int index = item_random_range(seed, 0, positionCount - 1);
            if (!chest_position_used(chests, created, positions[index])) {
                chosen = index;
                break;
            }
        }

        if (chosen < 0) {
            for (int index = 0; index < positionCount; ++index) {
                if (!chest_position_used(chests, created, positions[index])) {
                    chosen = index;
                    break;
                }
            }
        }

        if (chosen < 0) {
            break;
        }

        ActionResult res = chest_generate(&chests[created], positions[chosen],
                                           floorLevel, nextItemId, seed);
        if (res != RESULT_OK) {
            break;
        }

        created++;
    }

    return created;
}

/**
 * @brief Атомарно переносит всю добычу сундука в инвентарь.
 */
ActionResult chest_open(Chest *chest, Player *player) {
    if (chest == NULL || player == NULL) {
        return RESULT_ERR_NULL;
    }
    if (!player_is_alive(player)) {
        return RESULT_ERR_DEAD;
    }
    if (chest->isOpened) {
        return RESULT_ERR_INVALID_ARG;
    }
    if (chest->lootCount < 0 || chest->lootCount > MAX_CHEST_LOOT) {
        return RESULT_ERR_INVALID_ARG;
    }

    if (player->inventory.capacity < 1 ||
        player->inventory.capacity > DEFAULT_INVENTORY_CAPACITY ||
        player->inventory.itemCount < 0 ||
        player->inventory.itemCount > player->inventory.capacity) {
        return RESULT_ERR_INVALID_ARG;
    }

    /* Сначала проверяем всю добычу на копии инвентаря: сундук не должен
       открываться частично, если один из предметов не помещается. */
    Inventory updatedInventory = player->inventory;
    for (int i = 0; i < chest->lootCount; ++i) {
        ActionResult res = inventory_add_item(&updatedInventory, &chest->loot[i]);
        if (res != RESULT_OK) {
            return res;
        }
    }

    player->inventory = updatedInventory;
    chest->lootCount = 0;
    chest->isOpened = true;
    memset(chest->loot, 0, sizeof(chest->loot));

    return RESULT_OK;
}
