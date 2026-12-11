@echo off
cd /d "%~dp0"
gcc -shared -O2 -std=c11 -Iinclude bridge.c src/combat.c src/dungeon.c src/item.c src/map.c src/monster.c src/player.c -o libmegadungeon.dll
if errorlevel 1 pause & exit /b 1
py main.py
