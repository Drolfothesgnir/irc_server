#include <assert.h>
#include <stdlib.h>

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
