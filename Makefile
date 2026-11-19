CC = gcc 
CFLAGS = -Wall -Wextra -Wpedantic -std=c99 
CFLAGS += -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer

DEPFLAGS = -MMD -MP
LDFLAGS = -fsanitize=address,undefined
WRAP_LDFLAGS = -Wl,--wrap=malloc -fno-builtin-malloc
WRAP_LDFLAGS += -Wl,--wrap=realloc -fno-builtin-realloc
WRAP_LDFLAGS += -Wl,--wrap=free -fno-builtin-free

MODULE_SRCS :=
INC_DIRS := -Iinclude
TEST_SRCS :=
TEST_SUPPORT_SRCS :=

INC_DIRS += -Imodules/typed_storage/include
INC_DIRS += -Imodules/typed_list/include
INC_DIRS += -Itests/support

TEST_SRCS += modules/typed_storage/tests/test_typed_storage.c
TEST_SRCS += modules/typed_list/tests/test_typed_list.c

TEST_SUPPORT_SRCS += tests/support/test_allocator.c

TEST_BINS := $(TEST_SRCS:.c=.out)

MODULE_OBJS := $(MODULE_SRCS:.c=.o)

app.out: src/main.o $(MODULE_OBJS)
	$(CC) $^ $(LDFLAGS) -o $@

test: $(TEST_BINS)
	@for t in $(TEST_BINS); do \
		printf '\n=== Running $t ===\n' "$$t"; \
		./$$t || exit 1; \
	done

%.o: %.c
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INC_DIRS) -c $< -o $@

-include $(MODULE_SRCS:.c=.d)
-include $(TEST_SRCS:.c=.d)
-include $(TEST_SUPPORT_SRCS:.c=.d)
-include src/main.d

clean:
	rm -f app.out $(TEST_BINS) `find . -name "*.o" -o -name "*.d"`

$(TEST_BINS): %.out: %.o $(TEST_SUPPORT_SRCS:.c=.o)
	$(CC) $^ $(LDFLAGS) $(WRAP_LDFLAGS) -o $@
	
.PHONY: test clean
