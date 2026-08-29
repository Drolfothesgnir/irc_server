CC = gcc
CFLAGS = -Wall -Wpedantic -Wextra -std=c99
TEST_TARGET = test_tcp
SRCS = $(wildcard ./src/*.c)
TEST_SRCS = $(SRCS) $(wildcard ./tests/*.c)
OBJ_DEPS = $(SRCS:.c=.o)
TEST_OBJ_DEPS = $(TEST_SRCS:.c=.o)

$(TEST_TARGET): $(TEST_OBJ_DEPS)
	$(CC) -c $^ -o $@

$(TEST_OBJ_DEPS): $(TEST_SRCS)
	$(CC) -c $(CFLAGS) $^ -o $@
