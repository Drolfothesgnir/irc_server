CC = gcc
CFLAGS = -Wall -Wpedantic -Wextra -std=c99 -MMD -MP
TEST_TARGET = test_tcp.out
SRCS = $(wildcard ./src/*.c)
TEST_SRCS = $(SRCS) $(wildcard ./tests/*.c)
# OBJS = $(SRCS:.c=.o)
# DEPS = $(OBJS:.o=.d)
TEST_OBJS = $(TEST_SRCS:.c=.o)
TEST_DEPS = $(TEST_OBJS:.o=.d)

.PHONY: all test clean

all: $(TEST_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_OBJS)
	$(CC) $^ -o $@

%.o: %.c
	$(CC) -c $(CFLAGS) $< -o $@

clean:
	rm -rf $(TEST_OBJS) $(TEST_DEPS) $(TEST_TARGET)

-include $(TEST_DEPS)
