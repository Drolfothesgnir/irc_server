#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "block_arena.h"

DEFINE_TYPED_STORAGE(BlockStorage, ArenaBlock)

static void link_new_blocks(
    BlockArena *arena,
    size_t from,
    size_t to,
    size_t tail_next
);
    
BlockArenaResult block_arena_init(
    BlockArena *arena,
    size_t initial_block_capacity,
    size_t max_blocks
)
{
    assert(arena != NULL);
    assert(arena->free_head == 0);
    assert(arena->free_count == 0);

    StorageResult result = BlockStorage_init(
        &arena->storage,
        initial_block_capacity,
        max_blocks 
    );

    switch (result) {
        case STORAGE_OK:
            break;

        case STORAGE_INVALID_BOUNDS:
            return BLOCK_ARENA_INVALID_BOUNDS;

        case STORAGE_ALLOC_FAILED:
            return BLOCK_ARENA_ALLOC_FAILED;

        default:
            assert(0 && "block_arena_init: invariant violation");
            abort();
    }

    if (initial_block_capacity == 0)
        return BLOCK_ARENA_OK;

    link_new_blocks(arena, 0, initial_block_capacity, NO_BLOCK);
        
    arena->free_head = 0;
    arena->free_count = initial_block_capacity;

    return BLOCK_ARENA_OK;
}

void block_arena_destroy(BlockArena *arena)
{
    assert(arena != NULL);

    BlockStorage_destroy(&arena->storage);
    arena->free_head = 0;
    arena->free_count = 0;
}

BlockArenaResult block_arena_ensure_available_bytes(
    BlockArena *arena,
    size_t additional_bytes
)
{
    assert(arena != NULL);
    assert(arena->free_count <= arena->storage.capacity);
    assert(arena->storage.capacity <= arena->storage.max_capacity);
    assert(arena->free_count > 0 
           ? arena->free_head < arena->storage.capacity
           : 1
    );

    size_t needed = block_arena_len_to_block_count(additional_bytes);
    size_t old_cap = arena->storage.capacity;

    if (arena->free_count >= needed)
        return BLOCK_ARENA_OK;

    size_t missing = needed - arena->free_count;

    if (missing > arena->storage.max_capacity - old_cap)
        return BLOCK_ARENA_MAX_CAPACITY;

    StorageResult result = BlockStorage_ensure_capacity(
        &arena->storage,
        missing + old_cap
    );

    switch (result) {
        case STORAGE_OK:
            break;

        case STORAGE_ALLOC_FAILED:
            return BLOCK_ARENA_ALLOC_FAILED;

        default:
            assert(0 && "block_arena_ensure_available_bytes: invariant violation");
            abort();
    }

    size_t tail_next = (arena->free-count > 0)
                       ? arena->free_head
                       : NO_BLOCK;

    link_new_blocks(arena, old_cap, arena->storage.capacity, tail_next);

    arena->free_head = old_cap;
    arena->free_count += arena->storage.capacity - old_cap;
    
    return BLOCK_ARENA_OK;
}

void block_arena_write_unchecked(
    BlockArena *arena,
    const unsigned char *data,
    size_t len,
    size_t *head_block,
    size_t *tail_block
)
{
    assert(arena != NULL);
    assert(arena->free_count <= arena->storage.capacity);
    assert(arena->storage.capacity <= arena->storage.max_capacity);

    assert(data != NULL);
    assert(len > 0);

    assert(head_block != NULL);
    assert(tail_block != NULL);

    size_t needed = block_arena_len_to_block_count(len);
    assert(arena->free_count >= needed);
    assert(arena->free_head < arena->storage.capacity);

    size_t cur_block = arena->free_head;

    for (size_t i = 0; i < needed - 1; i++) {
        memcpy(
            &arena->storage.data[cur_block].data,
            data + (i * BLOCK_ARENA_BLOCK_SIZE),
            BLOCK_ARENA_BLOCK_SIZE
        );

        arena->storage.data[cur_block].used = BLOCK_ARENA_BLOCK_SIZE;
        cur_block = arena->storage.data[cur_block].next;
    }

    size_t remaining = len - (needed - 1) * BLOCK_ARENA_BLOCK_SIZE;
    size_t to_copy = remaining < BLOCK_ARENA_BLOCK_SIZE
                     ? remaining
                     : BLOCK_ARENA_BLOCK_SIZE;

    memcpy(
        &arena->storage.data[cur_block].data,
        data + (needed - 1) * BLOCK_ARENA_BLOCK_SIZE,
        to_copy
    );

    *head_block = arena->free_head;
    *tail_block = cur_block;

    arena->free_count -= needed;
    arena->free_head = arena->storage.data[cur_block].next;
}

static void link_new_blocks(
    BlockArena *arena,
    size_t from,
    size_t to,
    size_t tail_next
)
{
    for (size_t i = from; i < to; i++) {
        arena->storage.data[i].used = 0;
        arena->storage.data[i].next = i + 1;
    }

    arena->storage.data[to - 1].next = tail_next;
}
