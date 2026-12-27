#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "block_arena.h"
#include "test_assert.h"
#include "test_allocator.h"
#include "test_bitset.h"

#define DEFAULT_MAX_BLOCKS 1024

/* UTILITIES */

static void check_chain_validity(
    const BlockArena *arena,
    size_t head_idx,
    size_t len
);

static void check_unique_next(
    const BlockArena *arena
);

static void check_arena_invariants(const BlockArena *arena);

static void check_zero_state(const BlockArena *arena);

static const ArenaBlock *get_block(
    const BlockArena *arena,
    size_t i
);

static void report_pass(const char *name);

// static const ArenaBlock dummy_block = {0};

/* UTILITIES */



/* INIT */

// typedef struct {
//     BlockArena start;
//     size_t initial_block_capacity;
//     size_t max_block;
//     BlockArenaResult expected_result;
//     // const char *name;
//     int forced_alloc_fail;
//     bool check_alloc;
// } InitTestCase;
// 
// static const InitTestCases init_test_cases[] = {
//     {
//         // cap > max_cap
//         .start = {0},
//         .initial_block_capacity = 20,
//         .max_block = 10,
//         .expected_result = BLOCK_ARENA_INVALID_BOUNDS,
//         .forced_alloc_fail = 0,
//         .check_alloc = true
//     },
//     {
//         // alloc failed
//         .start = {0},
//         .initial_block_capacity = 10,
//         .max_block = 10,
//         .expected_result = BLOCK_ARENA_INVALID_BOUNDS,
//         .forced_alloc_fail = 1,
//         .check_alloc = true
//     }
// }
        
static void test_init_zero_init_block_cap(void);

/* INIT END */

int main(void)
{
    test_init_zero_init_block_cap();

    printf("[block_arena]: all tests passed.\n");
    return 0;
} 

static void test_init_zero_init_block_cap(void)
{
    BlockArena arena = {0};

    alloc_stats_reset();

    block_arena_init(&arena, 0, DEFAULT_MAX_BLOCKS);

    check_no_alloc();
    /* JobStorage zero state check */
    CHECK(arena.storage.data == NULL);
    CHECK(arena.storage.capacity == 0);
    CHECK(arena.storage.max_capacity == DEFAULT_MAX_BLOCKS);

    /* BlockArena zero state check */
    CHECK(arena.free_head == 0);
    CHECK(arena.free_count == 0);

    report_pass(__func__);
}

static void check_arena_invariants(const BlockArena *arena)
{
    /* JobStorage invariants check */
    CHECK((arena->storage.data == NULL) ==
            (arena->storage.capacity == 0));
    CHECK(arena->storage.capacity <= arena->storage.max_capacity);
    CHECK(arena->storage.max_capacity <= SIZE_MAX / sizeof(ArenaBlock));
    
    /* Checking the free chain validity */
    CHECK(arena->free_count <= arena->storage.capacity);
    check_chain_validity(arena, arena->free_head, arena->free_count);

    /* Checking blocks consistency */
    check_unique_next(arena);
}

static void check_zero_state(const BlockArena *arena)
{
    /* JobStorage zero state check */
    CHECK(arena->storage.data == NULL);
    CHECK(arena->storage.capacity == 0);
    CHECK(arena->storage.max_capacity == 0);

    /* BlockArena zero state check */
    CHECK(arena->free_head == 0);
    CHECK(arena->free_count == 0);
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

static void check_chain_validity(
    const BlockArena *arena,
    size_t head_idx,
    size_t len
)
{
    CHECK(arena != NULL);

    if (len == 0)
        return;

    size_t len_counter = 0;
    size_t next = head_idx;

    while (next != NO_BLOCK) {
        const ArenaBlock *b = get_block(arena, next);
        next = b->next;
        len_counter++;
    }

    CHECK(len_counter == len);
}

static void check_unique_next(
    const BlockArena *arena
)
{
    CHECK(arena != NULL);

    Bitset set = {0};
    bitset_init(&set, DEFAULT_MAX_BLOCKS);

    for (size_t i = 0; i < arena->storage.capacity; i++) {
        CHECK(i < arena->storage.capacity);

        const ArenaBlock *b = get_block(arena, i);

        if (b->next == NO_BLOCK)
            continue;

        CHECK(bitset_test_and_set(&set, (uint64_t)b->next) == false);
    }
}

static void report_pass(const char *name)
{
    fprintf(stdout, "[block_arena]: %s passed.\n", name);
}
