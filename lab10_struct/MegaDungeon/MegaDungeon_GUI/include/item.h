#ifndef ITEM_H
#define ITEM_H

#include "common.h"

struct Player;

/* =========================
   ГЕНЕРАЦИЯ ДОБЫЧИ И СУНДУКОВ
   ========================= */

#define MAX_CHEST_LOOT 4
#define MAX_CHESTS_PER_FLOOR 8

typedef struct {
    int id;
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESC_LENGTH];
    ItemType type;
    ItemRarity rarity;
    int damageBonus;
    int defenseBonus;
    int healthBonus;
    int agilityBonus;
    float critBonus;
    int quantity;
    bool isUsable;
} Item;

typedef struct {
    Item items[DEFAULT_INVENTORY_CAPACITY];
    int itemCount;
    int capacity;
} Inventory;

typedef struct {
    Item slots[SLOT_COUNT];
    bool hasItem[SLOT_COUNT];
} Equipment;

typedef struct {
    Position pos;
    ItemRarity rarity;
    Item loot[MAX_CHEST_LOOT];
    int lootCount;
    bool isOpened;
} Chest;

Item item_create(int id, const char *name, ItemType type, ItemRarity rarity,
                 int dmgBonus, int defBonus, int hpBonus, int quantity, bool isUsable);

/* Генерация предметов и добычи.
   seed — состояние детерминированного генератора (передаётся вызывающим кодом,
   глобальные переменные не используются). floorLevel — номер этажа, начиная с 1. */
unsigned int item_random_next(unsigned int *state);
int item_random_range(unsigned int *state, int minValue, int maxValue);
bool item_random_chance(unsigned int *state, float chance);

ItemRarity item_roll_rarity(unsigned int *seed, int floorLevel);
const char *item_rarity_name(ItemRarity rarity);
const char *item_type_name(ItemType type);

ActionResult item_generate(Item *out, int id, int floorLevel, unsigned int *seed);
ActionResult item_generate_typed(Item *out, int id, ItemType type, ItemRarity rarity,
                                 int floorLevel, unsigned int *seed);
ActionResult item_generate_potion(Item *out, int id, ItemRarity rarity,
                                  int floorLevel, unsigned int *seed);
bool item_is_equippable(const Item *item);

/* Генерация сундуков и их содержимого.
   nextItemId — счётчик идентификаторов, принадлежащий вызывающему коду; каждая
   сгенерированная вещь получает уникальный id и счётчик увеличивается. */
ItemRarity chest_roll_rarity(unsigned int *seed, int floorLevel);
int chest_roll_loot_count(ItemRarity rarity, unsigned int *seed);

ActionResult chest_generate(Chest *chest, Position pos, int floorLevel,
                            int *nextItemId, unsigned int *seed);
ActionResult chest_generate_loot(Chest *chest, int floorLevel,
                                 int *nextItemId, unsigned int *seed);
int chest_generate_floor(Chest *chests, int maxChests,
                         const Position *positions, int positionCount,
                         int floorLevel, int *nextItemId, unsigned int *seed);
ActionResult chest_open(Chest *chest, struct Player *player);

ActionResult inventory_init(Inventory *inv, int capacity);
ActionResult inventory_add_item(Inventory *inv, const Item *item);
ActionResult inventory_remove_item(Inventory *inv, int itemId, int quantity);
Item *inventory_find_item(Inventory *inv, int itemId);
const Item *inventory_find_item_const(const Inventory *inv, int itemId);
bool inventory_is_full(const Inventory *inv);

ActionResult item_use(struct Player *player, int itemId);
ActionResult equipment_equip(struct Player *player, int itemId);
ActionResult equipment_unequip(struct Player *player, EquipmentSlot slot);
ActionResult item_type_to_slot(ItemType type, EquipmentSlot *outSlot);

#endif // ITEM_H
