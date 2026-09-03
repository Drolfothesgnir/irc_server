CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c99
DEPFLAGS = -MMD -MP
LDFLAGS = 

MODULE_SRCS :=
INC_DIRS := -Iinclude
TEST_BINS :=

include modules/tcp/modules/osr/modules/address_queue/module.mk

MODULE_OBJS := $(MODULE_SRCS:.c=.o)

app.out: src/main.o $(MODULE_OBJS)
	$(CC) $^ $(LDFLAGS) -o $@

test: $(TEST_BINS)
    @for t in $(TEST_BINS); do \
	echo "\n=== Running $$t ===\n"; \
	./$$t || exit 1; \
    done

%.o: %.c
    $(CC) $(CFLAGS) $(DEPFLAGS) $(INC_DIRS) -c $< -o $@

-include $(MODULE_SRCS:.c=.c)
-include src/main.d

clean:
	rm -f app.out $(TEST_BINS) `find . -name "*.o" -name "*.d"`
