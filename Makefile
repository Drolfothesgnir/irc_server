CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c99
DEPFLAGS = -MMD -MP
LDFLAGS = 

MODULE_SRCS :=
INC_DIRS := -Iinclude
TEST_BINS :=

# FIX 1: Updated the path to match your folder tree (removed "osr", added "stream_distributor")
include modules/tcp/modules/stream_distributor/modules/address_queue/module.mk

MODULE_OBJS := $(MODULE_SRCS:.c=.o)

app.out: src/main.o $(MODULE_OBJS)
	$(CC) $^ $(LDFLAGS) -o $@

test: $(TEST_BINS)
	@for t in $(TEST_BINS); do \
		echo "\n=== Running $$t ===\n"; \
		./$$t || exit 1; \
	done

# FIX 2: Fixed indentation here
%.o: %.c
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INC_DIRS) -c $< -o $@

# FIX 3: Changed .c to .d for dependency inclusion
-include $(MODULE_SRCS:.c=.d)
-include src/main.d

clean:
# FIX 4: Added TAB and fixed the find command (needs -o for "OR")
	rm -f app.out $(TEST_BINS) `find . -name "*.o" -o -name "*.d"`
