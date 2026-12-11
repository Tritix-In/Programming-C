
#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/* =========================
   ОБЩИЕ КОНСТАНТЫ
   ========================= */

#define MAP_WIDTH 50
#define MAP_HEIGHT 30

#define MAX_ROOMS 10
#define MIN_ROOMS 5

#define VIEW_RADIUS 5

#define MAX_NAME_LENGTH 32

/* =========================
   ТИПЫ КЛЕТОК КАРТЫ
   ========================= */

typedef enum {
    TILE_WALL,
    TILE_FLOOR,
    TILE_DOOR,
    TILE_STAIRS_DOWN
} TileType;

/* =========================
   ТИПЫ ПРЕДМЕТОВ
   ========================= */

typedef enum {
    ITEM_WEAPON,
    ITEM_ARMOR,
    ITEM_HELMET,
    ITEM_SHIELD,
    ITEM_ACCESSORY,
    ITEM_POTION
} ItemType;

/* =========================
   РЕДКОСТЬ ПРЕДМЕТОВ
   ========================= */

typedef enum {
    RARITY_COMMON,
    RARITY_UNCOMMON,
    RARITY_RARE,
    RARITY_EPIC,
    RARITY_LEGENDARY
} ItemRarity;

/* =========================
   ТИПЫ МОНСТРОВ
   ========================= */

typedef enum {
    MONSTER_SKELETON,
    MONSTER_GOBLIN,
    MONSTER_ORC,
    MONSTER_SLIME,
    MONSTER_BOSS
} MonsterType;

/* =========================
   СОСТОЯНИЯ ИГРЫ
   ========================= */

typedef enum {
    GAME_MENU,
    GAME_PLAYING,
    GAME_DUNGEON_MAP,
    GAME_INVENTORY,
    GAME_GAME_OVER,
    GAME_EXIT
} GameState;

/* =========================
   НАПРАВЛЕНИЯ ДВИЖЕНИЯ
   ========================= */

typedef enum {
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

/* =========================
   СЛОТЫ ЭКИПИРОВКИ
   ========================= */

typedef enum {
    SLOT_WEAPON,
    SLOT_ARMOR,
    SLOT_HELMET,
    SLOT_SHIELD,
    SLOT_ACCESSORY,
    SLOT_COUNT
} EquipmentSlot;

/* =========================
   КООРДИНАТЫ
   ========================= */

typedef struct {
    int x;
    int y;
} Position;

/* =========================
   ЦВЕТА ДЛЯ КОНСОЛИ
   ========================= */

typedef enum {
    COLOR_DEFAULT,
    COLOR_RED,
    COLOR_GREEN,
    COLOR_YELLOW,
    COLOR_BLUE,
    COLOR_MAGENTA,
    COLOR_CYAN,
    COLOR_WHITE
} ConsoleColor;

#endif // COMMON_H
