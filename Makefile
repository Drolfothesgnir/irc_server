CC = gcc 
CFLAGS = -Wall -Wextra -Wpedantic -std=c99 
CFLAGS += -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer
CFLAGS += -fno-sanitize-recover=all
CFLAGS += -Werror=incompatible-pointer-types

TEST_CFLAGS = -fno-builtin-malloc -fno-builtin-realloc -fno-builtin-free -fno-builtin-calloc

DEPFLAGS = -MMD -MP

LDFLAGS = -fsanitize=address,undefined

WRAP_LDFLAGS = -Wl,--wrap=malloc -Wl,--wrap=realloc -Wl,--wrap=free -Wl,--wrap=calloc

MODULE_SRCS :=
INC_DIRS := -Iinclude
TEST_SRCS :=
TEST_SUPPORT_SRCS :=

MODULE_SRCS += modules/tcp/modules/io_queue/src/io_queue.c
MODULE_SRCS += modules/tcp/modules/block_arena/src/block_arena.c

INC_DIRS += -Imodules/typed_storage/include
INC_DIRS += -Imodules/typed_list/include
INC_DIRS += -Imodules/tcp/modules/io_queue/include
INC_DIRS += -Imodules/tcp/modules/block_arena/include
INC_DIRS += -Itests/support

TEST_SRCS += tests/support/test_test_bitset.c
TEST_SRCS += modules/typed_storage/tests/test_typed_storage.c
TEST_SRCS += modules/typed_list/tests/test_typed_list.c
TEST_SRCS += modules/tcp/modules/io_queue/tests/test_io_queue.c
TEST_SRCS += modules/tcp/modules/block_arena/tests/test_block_arena.c

TEST_SUPPORT_SRCS += tests/support/test_allocator.c
TEST_SUPPORT_SRCS += tests/support/test_bitset.c
TEST_SUPPORT_SRCS += tests/support/test_utils.c

TEST_BINS := $(TEST_SRCS:.c=.out)

TEST_SUPPORT_OBJS := $(TEST_SUPPORT_SRCS:.c=.o)

TEST_OBJS := $(TEST_SRCS:.c=.o) $(TEST_SUPPORT_OBJS)

MODULE_OBJS := $(MODULE_SRCS:.c=.o)

app.out: src/main.o $(MODULE_OBJS)
	$(CC) $^ $(LDFLAGS) -o $@

test: $(TEST_BINS)
	@for t in $(TEST_BINS); do \
		printf '\n=== Running %s ===\n' "$$t"; \
		./$$t || exit 1; \
	done

%.o: %.c Makefile
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INC_DIRS) -c $< -o $@

-include $(MODULE_SRCS:.c=.d)
-include $(TEST_SRCS:.c=.d)
-include $(TEST_SUPPORT_SRCS:.c=.d)
-include src/main.d

clean:
	rm -f app.out $(TEST_BINS) `find . -name "*.o" -o -name "*.d"`

$(TEST_OBJS) $(MODULE_OBJS): CFLAGS += $(TEST_CFLAGS)

$(TEST_BINS): %.out: %.o $(TEST_SUPPORT_OBJS) $(MODULE_OBJS)
	$(CC) $^ $(LDFLAGS) $(WRAP_LDFLAGS) -o $@
	
.PHONY: test clean
