CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinclude

SRC = main.c $(wildcard src/*.c)
TARGET = dungeon_descent

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all run clean