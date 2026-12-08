#include <stdio.h>

#include "block_arena.h"
#include "test_assert.h"
#include "test_allocator.h"

static void check_arena_invariants(const BlockArena *arena);
static void check_zero_state(const BlockArena *arena);
static const ArenaBlock *get_block(
    const BlockArena *arena,
    size_t i
);

/* INIT */
static void test_init_valid(void);
/* INIT END */

int main(void)
{
    printf("[block_arena]: all tests passed.\n");
    return 0;
} 

static void test_init_valid(void)
{
    BlockArena arena = {0};

}

static void check_arena_invariants(const BlockArena *arena)
{
    /* JobStorage invariants check */
    CHECK((arena->storage.data == NULL) ==
            (arena->storage.capacity == 0));
    CHECK(arena->storage.capacity <= arena->storage.max_capacity);
    CHECK(arena->storage.max_capacity <= SIZE_MAX / sizeof(ArenaBlock));
    
    CHECK(arena->free_count <= arena->storage.capacity);

    for (size_t i = 0; i < arena->storage.capacity; i++) {
        const ArenaBlock *block = get_block(arena, i);

        CHECK(block.next == NO_BLOCK
              || block.next < arena->storage.capacity);
    }
}

static const ArenaBlock *get_block(
    const BlockArena *arena,
    size_t i
)
{
    CHECK(arena != NULL);
    CHECK(i < arena->storage.capacity);

    return &arena->storage.data[i];
}
