#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "block_arena.h"
#include "test_assert.h"
#include "test_allocator.h"
#include "test_bitset.h"
#include "test_typed_storage_checks.h"
#include "test_utils.h"

DEFINE_TYPED_STORAGE_CHECKS(BlockStorage, ArenaBlock)

#define DEFAULT_MAX_BLOCKS 1024
#define DEFAULT_N_BLOCKS 16
#define DEFAULT_DATA_LEN 256

/* UTILITIES */


const unsigned char dummy_data[] =
    "The quick brown fox jumps over the lazy dog while testing a C buffer of exact size. "
    "Every single byte counts when checking string lengths, null terminators, and memory boundaries "
    "inside fixed-size arrays during routine software debugging tasks.";

static ArenaBlock blocks_copy[DEFAULT_MAX_BLOCKS];

typedef struct {
    size_t free_count;
    size_t free_head;
    size_t capacity;
    size_t max_capacity;
    ArenaBlock *blocks;
} ArenaSnapshot;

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

static size_t next_n(
    BlockArena *arena,
    size_t start_block,
    size_t n
);

static const ArenaBlock *get_block(
    const BlockArena *arena,
    size_t i
);

static void arena_snapshot_save(
    ArenaSnapshot *snapshot,
    const BlockArena *arena
);

static void arena_snapshot_check_unchanged(
    const ArenaSnapshot *snapshot,
    const BlockArena *arena
);

static void arena_snapshot_check_partly_unchanged(
    const ArenaSnapshot *snapshot,
    const BlockArena *arena
);

static void destroy_and_check(BlockArena *arena);

static void init_and_check(
    BlockArena *arena,
    size_t cap,
    size_t max_cap
);

static void report_pass(const char *name);

/* UTILITIES END */



/* INIT */

static void test_init_zero_init_block_cap(void);
static void test_init_zero_cap_zero_max_cap(void);
static void test_init_cap_greater_than_max_cap(void);
static void test_init_max_cap_too_big(void);
static void test_init_alloc_failed(void);
static void test_init_ok(void);

/* INIT END */



/* ENSURE AVAILABLE BYTES */

static void test_ensure_available_bytes_max_capacity_reached_arena_empty(void); // arena empty, arena filled
static void test_ensure_available_bytes_alloc_failed(void); // arena empty, arena filled
static void test_ensure_available_bytes_ok(void); // needed == 0, needed < free_count, needed == free_count, needed > free_count

/* ENSURE AVAILABLE BYTES END */



/* WRITE UNCHECKED */

// write into empty:
//  - part of block used
//  - whole block used
//  - whole block and a part of the next one used
//  - all blocks used

// write into non-empty:
//  - part of block used
//  - whole block used
//  - whole block and a part of the next one used
//  - all blocks used

// sequential writes

typedef struct {
    size_t data_start_idx;
    size_t data_len;
    bool is_tail;
} BlockTestProps;

typedef struct {
    BlockTestProps blocks[DEFAULT_N_BLOCKS];
    const unsigned char *data;
    size_t len;
    size_t needed;
} WriteTestCase;

static const WriteTestCase write_test_cases[] = {
    {
        .blocks = {
            {
                .data_start_idx = 0,
                .data_len = 1,
                .is_tail = true
            }
        },
        .data = dummy_data,
        .len = 1,
        .needed = 1
    }
};

static void test_write_unchecked_ok_empty_arena(void);

/* WRITE UNCHECKED END */

static Bitset set;

int main(void)
{
    bitset_init(&set, (DEFAULT_MAX_BLOCKS + 63) / 64);

    test_init_zero_init_block_cap();
    test_init_zero_cap_zero_max_cap();
    test_init_cap_greater_than_max_cap();
    test_init_max_cap_too_big();
    test_init_alloc_failed();
    test_init_ok();

    test_ensure_available_bytes_max_capacity_reached_arena_empty();

    bitset_destroy(&set);

    printf("[block_arena]: all tests passed.\n");
    return 0;
} 

/* INIT */

static void test_init_zero_init_block_cap(void)
{
    BlockArena arena = {0};

    alloc_stats_reset();

    BlockArenaResult result = block_arena_init(
        &arena,
        0,
        DEFAULT_MAX_BLOCKS
    );
    CHECK(result == BLOCK_ARENA_OK);

    check_no_alloc();

    CHECK(arena.storage.data == NULL);
    CHECK(arena.storage.capacity == 0);
    CHECK(arena.storage.max_capacity == DEFAULT_MAX_BLOCKS);

    /* BlockArena zero state check */
    CHECK(arena.free_head == 0);
    CHECK(arena.free_count == 0);

    report_pass(__func__);
}

static void test_init_zero_cap_zero_max_cap(void)
{
    BlockArena arena = {0};

    alloc_stats_reset();

    BlockArenaResult result = block_arena_init(&arena, 0, 0);
    CHECK(result == BLOCK_ARENA_OK);

    check_no_alloc();
    check_zero_state(&arena);

    report_pass(__func__);
}

static void test_init_cap_greater_than_max_cap(void)
{
    BlockArena arena = {0};

    alloc_stats_reset();

    // failing allocation to verify that
    // the invalid bounds are checked and reported first.
    force_alloc_fail(1);

    BlockArenaResult result = block_arena_init(
        &arena,
        DEFAULT_MAX_BLOCKS + 1,
        DEFAULT_MAX_BLOCKS
    );
    force_alloc_fail(0);
    CHECK(result == BLOCK_ARENA_INVALID_BOUNDS);

    check_no_alloc();
    check_zero_state(&arena);

    report_pass(__func__);
}

static void test_init_max_cap_too_big(void)
{
    BlockArena arena = {0};

    alloc_stats_reset();

    // failing allocation to verify that
    // the invalid bounds are checked and reported first.
    force_alloc_fail(1);

    BlockArenaResult result = block_arena_init(
        &arena,
        DEFAULT_MAX_BLOCKS,
        SIZE_MAX / sizeof(ArenaBlock) + 1
    );
    force_alloc_fail(0);
    CHECK(result == BLOCK_ARENA_INVALID_BOUNDS);

    check_no_alloc();
    check_zero_state(&arena);

    report_pass(__func__);
}

static void test_init_alloc_failed(void)
{
    BlockArena arena = {0};

    alloc_stats_reset();

    force_alloc_fail(1);

    BlockArenaResult result = block_arena_init(
        &arena,
        16,
        DEFAULT_MAX_BLOCKS
    );
    force_alloc_fail(0);
    CHECK(result == BLOCK_ARENA_ALLOC_FAILED);

    check_zero_state(&arena);

    report_pass(__func__);
}

static void check_init_ok(size_t initial_blocks, size_t max_blocks)
{
    BlockArena arena = {0};

    BlockArenaResult result = block_arena_init(
        &arena,
        initial_blocks,
        max_blocks
    );
    CHECK(result == BLOCK_ARENA_OK);

    CHECK(arena.free_count == initial_blocks);
    CHECK(arena.storage.capacity == initial_blocks);
    CHECK(arena.storage.max_capacity == max_blocks);

    check_arena_invariants(&arena);

    destroy_and_check(&arena);
}

static void test_init_ok(void)
{
    check_init_ok(16, DEFAULT_MAX_BLOCKS);
    check_init_ok(1, DEFAULT_MAX_BLOCKS);
    check_init_ok(DEFAULT_MAX_BLOCKS, DEFAULT_MAX_BLOCKS);
    check_init_ok(0, SIZE_MAX / sizeof(ArenaBlock));
    
    report_pass(__func__);
}
/* INIT END */



/* ENSURE AVAILABLE BYTES */

static void test_ensure_available_bytes_max_capacity_reached_arena_empty(void)
{
    BlockArena arena = {0};
    ArenaSnapshot snapshot = {0};

    init_and_check(&arena, 16, DEFAULT_MAX_BLOCKS);

    arena_snapshot_save(&snapshot, &arena);

    size_t needed = DEFAULT_MAX_BLOCKS * BLOCK_ARENA_BLOCK_SIZE + 1;

    alloc_stats_reset();

    // failing allocation to verify that
    // the max capacity is checked and reported first.
    force_alloc_fail(1);
    BlockArenaResult result =
        block_arena_ensure_available_bytes(&arena, needed);
    force_alloc_fail(0);

    CHECK(result == BLOCK_ARENA_MAX_CAPACITY);
    check_no_alloc();
    check_arena_invariants(&arena);
    arena_snapshot_check_unchanged(&snapshot, &arena);

    destroy_and_check(&arena);

    report_pass(__func__);
}

// TODO: finish the tests

/* ENSURE AVAILABLE BYTES END */



/* WRITE UNCHECKED */

static void check_write_unchecked_empty_arena(WriteTestCase tc)
{
    BlockArena arena = {0};
    ArenaSnapshot snapshot = {0};

    init_and_check(&arena, DEFAULT_N_BLOCKS, DEFAULT_MAX_BLOCKS);
    arena_snapshot_save(&snapshot, &arena);

    alloc_stats_reset();

    size_t head_block, tail_block;

    block_arena_write_unchecked(
        &arena,
        tc.data,
        tc.len,
        &head_block,
        &tail_block
    );

    CHECK(arena.free_count == snapshot.free_count - tc.needed);
    check_chain_validity(&arena, head_block, tc.needed);
    // does it duplicate the check above?
    CHECK(next_n(&arena, head_block, tc.needed - 1) == tail_block);

    bitset_clear(&set);

    // TODO: fix compile errors
    for (size_t i = 0; i < tc.needed; i++) {
        size_t b = next_n(&arena, head_block, i);
        BlockTestProps props = tc.blocks[i];
        CHECK(arena.storage.data[b].used == props.data_len);
        CHECK(props.is_tail == (arena.storage.data[b].next == NO_BLOCK));
        CHECK(
            strcmp(
                arena.storage.data[b].data,
                dummy_data + props.data_start_idx,
                props.data_len
            ) == 0
        );

        bitset_add(&set, (uint64_t)b);
    }

    arena_snapshot_check_partly_unchanged(&snapshot, &arena);

    check_no_alloc();

    destroy_and_check(&arena);
}

static void test_write_unchecked_ok_empty_arena(void)
{
    size_t n_cases = sizeof(write_test_cases) / sizeof(write_test_cases[0]);

    for (size_t i = 0; i < n_cases; i++)
        check_write_unchecked_empty_arena(write_test_cases[i]);
}

/* WRITE UNCHECKED END */



/* UTILITIES */

static void check_arena_invariants(const BlockArena *arena)
{
    check_BlockStorage_invariants(&arena->storage);
    
    /* Checking the free chain validity */
    CHECK(arena->free_count <= arena->storage.capacity);
    check_chain_validity(arena, arena->free_head, arena->free_count);

    /* Checking blocks consistency */
    check_unique_next(arena);

    for (size_t i = 0; i < arena->storage.capacity; i++) {
        const ArenaBlock *b = get_block(arena, i);
        CHECK(b->used <= BLOCK_ARENA_BLOCK_SIZE);
    }
}

static void check_zero_state(const BlockArena *arena)
{
    check_BlockStorage_zero_state(&arena->storage);

    /* BlockArena zero state check */
    CHECK(arena->free_head == 0);
    CHECK(arena->free_count == 0);
}

static size_t next_n(
    BlockArena *arena,
    size_t start_block,
    size_t n
)
{
    CHECK(arena != NULL);
    CHECK(n < arena->storage.capacity);

    size_t block_idx = start_block;

    for (size_t i = 0; i < n; i++)
        block_idx = arena->storage.data[block_idx].next;

    return block_idx;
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
        CHECK(len_counter < len);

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

    bitset_clear(&set);

    for (size_t i = 0; i < arena->storage.capacity; i++) {
        CHECK(i < arena->storage.capacity);

        const ArenaBlock *b = get_block(arena, i);

        if (b->next == NO_BLOCK)
            continue;

        CHECK(bitset_test_and_set(&set, (uint64_t)b->next) == false);
    }
}

static void arena_snapshot_save(
    ArenaSnapshot *snapshot,
    const BlockArena *arena
)
{
    snapshot->free_count = arena->free_count;
    snapshot->free_head = arena->free_head;
    snapshot->capacity = arena->storage.capacity;
    snapshot->max_capacity = arena->storage.max_capacity;
    snapshot->blocks = arena->storage.data;

    for (size_t i = 0; i < arena->storage.capacity; i++)
        blocks_copy[i] = arena->storage.data[i];
}

static void arena_snapshot_check_unchanged(
    const ArenaSnapshot *snapshot,
    const BlockArena *arena
)
{
    CHECK(snapshot != NULL);
    CHECK(arena != NULL);

    CHECK(arena->free_count == snapshot->free_count);
    CHECK(arena->free_head == snapshot->free_head);
    CHECK(arena->storage.capacity == snapshot->capacity);
    CHECK(arena->storage.max_capacity == snapshot->max_capacity);
    CHECK(arena->storage.data == snapshot->blocks);

    CHECK(memcmp(
            arena->storage.data,
            blocks_copy,
            arena->storage.capacity * sizeof(ArenaBlock)
        ) == 0);
}

// Depends on correct bitset state
static void arena_snapshot_check_partly_unchanged(
    const ArenaSnapshot *snapshot,
    const BlockArena *arena
)
{
    CHECK(snapshot != NULL);
    CHECK(arena != NULL);

    CHECK(arena->free_count == snapshot->free_count);
    CHECK(arena->free_head == snapshot->free_head);
    CHECK(arena->storage.capacity == snapshot->capacity);
    CHECK(arena->storage.max_capacity == snapshot->max_capacity);
    CHECK(arena->storage.data == snapshot->blocks);

    for (size_t i = 0; i < arena->storage.capacity; i++) {
        if (bitset_has(&set, (uint64_t)i))
            continue;

        CHECK(
            memcmp(
                arena->storage.data + i,
                blocks_copy + i,
                arena->storage.capacity * sizeof(ArenaBlock)
            ) == 0);
    }
}

static void destroy_and_check(BlockArena *arena)
{
    block_arena_destroy(arena);
    check_zero_state(arena);
}

static void init_and_check(
    BlockArena *arena,
    size_t cap,
    size_t max_cap
)
{
    CHECK(arena != NULL);

    BlockArenaResult result = block_arena_init(arena, cap, max_cap);

    CHECK(result == BLOCK_ARENA_OK);
    check_arena_invariants(arena);
}

static void report_pass(const char *name)
{
    fprintf(stdout, "[block_arena]: %s passed.\n", name);
}
