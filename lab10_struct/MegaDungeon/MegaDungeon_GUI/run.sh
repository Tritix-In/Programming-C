#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
gcc -shared -fPIC -O2 -std=c11 -Iinclude bridge.c src/combat.c src/dungeon.c src/item.c src/map.c src/monster.c src/player.c -o libmegadungeon.so
python3 main.py
