#ifndef BLOCK_ARENA_H
#define BLOCK_ARENA_H

#include <stdint.h>
#include <stddef.h>

#include "typed_storage.h"

#define NO_BLOCK SIZE_MAX

#ifndef BLOCK_ARENA_BLOCK_SIZE
#define BLOCK_ARENA_BLOCK_SIZE 128
#endif

typedef enum {
    BLOCK_ARENA_OK,
    BLOCK_ARENA_MAX_CAPACITY,
    BLOCK_ARENA_ALLOC_FAILED,
    BLOCK_ARENA_INVALID_BOUNDS
} BlockArenaResult;

/*
 * BLOCK ARENA MODULE CONTRACT
 *
 * NOTATION:
 *  - blocks   == storage.data.
 *  - capacity == storage.capacity.
 *
 * DEPENDENCIES:
 *  - The embedded storage object is governed by the
 *    typed_storage module contract.
 *
 *  - All arena operations preserve the invariants of
 *    the embedded storage object.
 *
 * BLOCK ARENA ZERO STATE:
 *  - storage is in its zero state as defined by typed_storage.
 *
 *  - free_head == 0.
 *
 *  - free_count == 0.
 *
 * BLOCK STATES:
 *  - The FREE LIST is the chain that starts at free_head and
 *    contains free_count blocks (empty if free_count == 0).
 *
 *  - A block is FREE if it is in the free list.
 *
 *  - Otherwise, the block is OWNED: it is part of a chain that
 *    was returned by block_arena_write_unchecked() and has not
 *    been discarded yet.
 *
 *  - free_head is meaningful ONLY when free_count > 0.
 *
 * CHAINS:
 *  - The CHAIN starting at block i is
 *    blocks[i] -> blocks[blocks[i].next] -> ... up to (excluding) NO_BLOCK.
 *
 *  - A block to whom no other block refers through next is a HEAD block.
 *
 *  - A block with next == NO_BLOCK is a TAIL block.
 *
 *  - The arena can have only one chain of FREE blocks.
 *
 * OPERATIONS:
 *  - All operations preserve the invariants of valid arena objects.
 *
 *  - block_arena_destroy() resets the arena to its zero state.
 *
 *  - Growth never changes the index of an existing block; it only
 *    adds new blocks at higher indices.
 *
 *  - After block_arena_destroy(), all chains cease to exist; stored
 *    HEAD/TAIL indices must not be used anymore.
 *
 * OWNERSHIP:
 *  - Each arena exclusively owns its embedded storage object.
 *
 *  - The embedded storage exclusively owns its allocation according
 *    to the typed_storage module contract.
 *
 *  - An arena object must not be copied by value, except to transfer
 *    ownership: after copying *src into a zero-state *dst, *src must
 *    immediately be reset to ZERO STATE (storage in zero state,
 *    free_head == 0 and free_count == 0).
 *    Pointers into the allocation remain valid.
 *
 * CLIENT RESPONSIBILITIES:
 *  - The client must:
 *      - not call any BlockStorage_* methods on the embedded storage;
 *        use the block_arena_* functions.
 *
 *      - not modify free_head, free_count, or next/used fields of
 *        any block directly.
 *
 *      - discard every chain returned by block_arena_write_unchecked()
 *        exactly once, by passing its HEAD block.
 *
 *      - refer to blocks by index. Pointers obtained from the
 *        arena become invalid after any operation that
 *        may grow it.
 *
 *  - Exception: ownership transfer, as described in OWNERSHIP,
 *    requires resetting the source fields directly.
 */

/*
 * INVARIANT:
 *  - used <= BLOCK_ARENA_BLOCK_SIZE.
 *
 *  - Bytes in data[0, used) are initialized and readable.
 *
 *  - Constraints on next, depending on whether the
 *    block is FREE or OWNED, are part of the
 *    BlockArena invariant.
 */
typedef struct {
    size_t next;
    size_t used;
    unsigned char data[BLOCK_ARENA_BLOCK_SIZE];
} ArenaBlock;

DECLARE_TYPED_STORAGE(BlockStorage, ArenaBlock)

/*
 * INVARIANT:
 *  - storage satisfies the invariants defined by 
 *    the typed_storage module.
 *
 *  - free_count <= storage.capacity.
 *
 *  - For each block:
 *      - next == NO_BLOCK OR next < storage.capacity.
 *
 *  - No two different blocks with next != NO_BLOCK have the same
 *    next value.
 *    // Every block has at most one predecessor.
 *
 *  - Following next from any block reaches NO_BLOCK in at most
 *    capacity steps.
 *    // No cycles.
 *
 *  - If free_count > 0:
 *      - free_head < storage.capacity.
 *
 *      - free_head is a HEAD block.
 *
 *      - The chain starting at free_head has exactly free_count
 *        blocks (its last block is a TAIL).
 *
 *  - For each OWNED block:
 *      - If it is a TAIL: 0 < used <= BLOCK_ARENA_BLOCK_SIZE.
 *
 *      - Otherwise: used == BLOCK_ARENA_BLOCK_SIZE.
 */
typedef struct {
    BlockStorage storage;
    size_t free_head;
    size_t free_count;
} BlockArena;

/*
 * PRE:
 *  - arena must point to a readable, writable BlockArena object
 *    in zero state.
 *
 * POST (BLOCK_ARENA_OK):
 *  - arena->free_count == initial_block_capacity.
 *
 *  - arena->storage satisfies the STORAGE_OK
 *    postconditions of BlockStorage_init().
 *
 * POST (BLOCK_ARENA_INVALID_BOUNDS):
 * POST (BLOCK_ARENA_ALLOC_FAILED):
 *  - arena remains in zero state.
 *
 *  - No memory is allocated or freed.
 *
 * RESULT (in priority order):
 *  - If initial_block_capacity > max_blocks:
 *      returns BLOCK_ARENA_INVALID_BOUNDS.
 *
 *  - If max_blocks > SIZE_MAX / sizeof(ArenaBlock):
 *      returns BLOCK_ARENA_INVALID_BOUNDS.
 *
 *  - If memory allocation fails:
 *      returns BLOCK_ARENA_ALLOC_FAILED.
 *
 *  - Otherwise:
 *      returns BLOCK_ARENA_OK.
 */
BlockArenaResult block_arena_init(
    BlockArena *arena,
    size_t initial_block_capacity,
    size_t max_blocks
);

/*
 * NOTATION:
 *  - block_size == BLOCK_ARENA_BLOCK_SIZE.
 *
 *  - free_count == arena->free_count.
 *
 *  - capacity == arena->storage.capacity.
 *
 *  - max_capacity == arena->storage.max_capacity.
 *
 *  - delta_blocks == capacity - old(capacity).
 *
 *  - needed == additional_bytes / block_size
 *              + (additionaL_bytes % block_size != 0).
 *
 * PRE:
 *  - arena points to a valid, readable, writable BlockArena object,
 *    whose invariants hold.
 *
 * POST (BLOCK_ARENA_OK):
 *  - free_count >= needed.
 *
 *  - max_capacity == old(max_capacity).
 *
 *  - If needed <= old(free_count):
 *      - The entire arena remains unchanged.
 *
 *      - No memory is allocated or freed.
 *
 *  - Otherwise (growth):
 *      - capacity > old(capacity).
 *
 *      - Any pointers into old(arena->storage.data) become invalid.
 *
 *      - free_count == old(free_count) + delta_blocks.
 *
 *      - OWNED blocks fields and indexes in arena->storage.data
 *        remain unchanged.
 *
 *      - arena->free_head == old(capacity).
 *
 *      - Every block in [old(capacity), capacity) is FREE.
 *
 *      - Every block in [0, old(capacity)) keeps its state
 *        (FREE or OWNED); OWNED blocks keep their next, used
 *        and data.
 *
 * POST (BLOCK_ARENA_MAX_CAPACITY):
 * POST (BLOCK_ARENA_ALLOC_FAILED):
 *  - The entire arena remains unchanged.
 *
 *  - No memory is allocated or freed.
 *
 * RESULT (in priority order):
 *  - If additional_bytes / block_size <= old(free_count):
 *      - returns BLOCK_ARENA_OK.
 *
 *  - If needed > max_capacity - (old(capacity) - old(free_count)):
 *      - returns BLOCK_ARENA_MAX_CAPACITY.
 *
 *  - Otherwise, the result corresponds to BlockStorage_ensure_capacity():
 *      - STORAGE_ALLOC_FAILED -> BLOCK_ARENA_ALLOC_FAILED.
 *
 *      - STORAGE_OK -> BLOCK_ARENA_OK.
 */
BlockArenaResult block_arena_ensure_available_bytes(
    BlockArena *arena,
    size_t additional_bytes
);

/*
 * NOTATION:
 *  - block_size == BLOCK_ARENA_BLOCK_SIZE.
 *
 *  - storage_data == arena->storage.data.
 *
 *  - needed == len / block_size + (len % block_size != 0).
 *
 *  - next_n(start_block, n) == index of a block which is n steps
 *                              away from start_block.
 * PRE:
 *  - arena points to a valid, readable, writable BlockArena object,
 *    whose invariants hold.
 *
 *  - arena->free_count >= needed.
 *
 *  - If len > 0:
 *      - data[0, len) must be readable bytes.
 *
 *  - head_block != NULL.
 *
 *  - tail_block != NULL.
 *
 * POST:
 *  - No memory allocated or freed.
 *
 *  - If len == 0:
 *      - The entire arena remain unchanged.
 *
 *      - *head_block == old(*head_block).
 *
 *      - *tail_block == old(*tail_block).
 *
 *  - Otherwise:
 *      - arena->free_count == old(arena->free_count) - needed.
 *
 *      - *head_block == index of the HEAD block of the CHAIN
 *        of OWNED blocks which contain copy of data.
 *
 *      - *tail_block == index of the TAIL block of the CHAIN
 *        of OWNED blocks which contain copy of data.
 *
 *      - If len <= block_size:
 *          - storage_data[*head_block].data contains a copy
 *            of data in slots [0, len).
 *
 *          - *head_block == *tail_block.
 *
 *          - storage_data[*head_block] is TAIL block.
 *
 *          - storage_data[*head_block].used == len.
 *
 *      - Otherwise:
 *          - For n in [0, needed - 1):
 *              - storage_data[next_n(*head_block, n)].data contains
 *                bytes in range [block_size * n, block_size * (n + 1))
 *                of data in slots [0, block_size).
 *
 *              - storage_data[next_n(*head_block, n)].used == block_size.
 *
 *          - storage_data[*tail_block].data contains bytes in
 *            range [block_size(needed - 1), len) of data in slots
 *            [0, len % block_size).
 *
 *          // NOTE: Remember len = 128 and len = 256 as test cases.
 *          - storage_data[*tail_block].used == len - block_size
 *                                              * (needed - 1).
 */
void block_arena_write_unchecked(
    BlockArena *arena,
    const unsigned char *data,
    size_t len,
    size_t *head_block,
    size_t *tail_block
);

#endif
