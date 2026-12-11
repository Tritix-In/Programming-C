CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -Iinclude
SRC = main.c $(wildcard src/*.c)
LIB_SRC = $(wildcard src/*.c)
TARGET = dungeon_descent
TEST_SOURCES = $(wildcard tests/*.c)
TEST_BINS = $(patsubst tests/%.c,build/tests/%,$(TEST_SOURCES))

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

build/tests:
	mkdir -p $@

build/tests/%: tests/%.c $(LIB_SRC) | build/tests
	$(CC) $(CFLAGS) $< $(LIB_SRC) -o $@

test: $(TEST_BINS)
	@set -e; for test_bin in $(TEST_BINS); do ./$$test_bin; done

clean:
	rm -f $(TARGET)
	rm -rf build

.PHONY: all run test clean
