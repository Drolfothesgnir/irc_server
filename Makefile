CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c99
DEPFLAGS = -MMD -MP
LDFLAGS = 

MODULE_SRCS :=
INC_DIRS := -Iinclude
TEST_BINS :=

# should i use this syntax evverywhere
include modules/tcp/modules/stream_distributor/modules/address_queue/module.mk

INC_DIRS += -Imodules/typed_storage/include
INC_DIRS += -Itests/support

TEST_BINS += modules/typed_storage/tests/test_typed_storage.out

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

-include $(MODULE_SRCS:.c=.d)
-include src/main.d

clean:
	rm -f app.out $(TEST_BINS) `find . -name "*.o" -o -name "*.d"`

modules/typed_storage/tests/test_typed_storage.out: modules/typed_storage/tests/test_typed_storage.o
	$(CC) $^ $(LDFLAGS) -o $@

.PHONY: test clean
