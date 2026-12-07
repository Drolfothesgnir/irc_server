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
    BLOCK_ARENA_OK = 0,
    BLOCK_ARENA_MAX_CAPACITY,
    BLOCK_ARENA_ALLOC_FAILED,
    BLOCK_ARENA_INVALID_BOUNDS
} BlockArenaResult;

/*
 * DESIGN NOTES:
 *  - Each chain is owned by exactly one stream; blocks are never shared.
 *  - Block size is a compile-time constant (BLOCK_ARENA_BLOCK_SIZE).
 *  - Streams store head and tail; discard is O(1) (debug builds verify).
 *  - FREE blocks' used is meaningless; write sets used on every block.
 */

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
 *        exactly once, by passing its HEAD block, TAIL block and
 *        number of blocks.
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

/*
 * INVARIANT:
 *  - 0 < len <= BLOCK_ARENA_BLOCK_SIZE.
 *
 *  - data points to at len readable bytes inside
 *    the arena's storage.
 *
 *  - next_block is either:
 *      - NO_BLOCK, if the data is from the TAIL block.
 *
 *      - index of the next block in the same chain.
 *
 *  - data is valid only unitil the arena grows, the chain
 *    is discarded, or the arena is destroyed.
 */
typedef struct {
    const unsigned char *data;
    size_t len;
    size_t next_block;
} OutputBlock;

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
 * The operation is idempotent.
 *
 * PRE:
 *  - arena is valid, readable, writable BlockArena object, whose
 *    invariants hold.
 *
 * POST:
 *  - arena is in ZERO STATE.
 *
 *  - If old(arena->storage.data) != NULL:
 *      - The allocation is freed.
 *
 *      - all previously obtained pointers into that allocation
 *        become invalid.
 */
void block_arena_destroy(
    BlockArena *queue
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
 *              + (additional_bytes % block_size != 0).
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
 *  - If needed <= old(free_count):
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
 *  - blocks == arena->storage.data.
 *
 *  - needed == block_arena_len_to_block_count(len).
 *
 *  - next_n(b, n) == index of the block reached 
 *                              from b by following next n times;
 *                              next_n(b, 0) == b.
 *
 * PRE:
 *  - arena points to a valid, readable, writable BlockArena object,
 *    whose invariants hold.
 *
 *  - arena->free_count >= needed.
 *
 *  - len > 0.
 *
 *  - data points to at least len readable bytes.
 *
 *  - head_block and tail_block point to writable size_t objects.
 *
 * POST:
 *  - arena->free_count == old(arena->free_count) - needed.
 *
 *  - *head_block is the HEAD and *tail_block is the TAIL of a new
 *    chain of exactly needed blocks, all of which were FREE before
 *    the call and are OWNED now.
 *
 *  - next_n(*head_block, needed - 1) == *tail_block.
 *
 *  // NOTE: Remember len = 128 and len = 256 as test cases.
 *  - For each n in [0, needed):
 *      - b == next_n(*head_block, n).
 *      - blocks[b].used == min(block_size, len - n * block_size).
 *      - blocks[b].data[0, used) == data[n * block_size,
 *                                        n * block_size + used).
 *
 *  - Every other block remains unchanged.
 *
 *  - No memory is allocated or freed.
 *
 *  - storage fields remain unchanged.
 *
 *  - Previously obtained pointers remain valid.
 */
void block_arena_write_unchecked(
    BlockArena *arena,
    const unsigned char *data,
    size_t len,
    size_t *head_block,
    size_t *tail_block
);

/* NOTATION:
 *  - blocks == arena->storage.data.
 *
 *  - next_n(b, n) == index of the block reached 
 *                              from b by following next n times;
 *                              next_n(b, 0) == b.
 *
 * NOTE:
 *  - Debug builds (NDEBUG not defined) verify the PRE by walking
 *    the chain, which costs O(block_count).
 *
 * PRE:
 *  - arena points to a valid, readable, writable BlockArena object,
 *    whose invariants hold.
 *
 *  - block_count > 0.
 *
 *  - blocks[head_block] is a HEAD block.
 *
 *  - blocks[tail_block].next == NO_BLOCK.
 *
 *  - next_n(head_block, block_count - 1) == tail_block.
 *
 *  - The CHAIN which starts with head_block must consist of
 *    OWNED blocks only.
 *
 * POST:
 *  - arena->free_count == old(arena->free_count) + block_count.
 *
 *  - For each n in [0, block_count):
 *      - blocks[next_n(head_block, n)] is a FREE block.
 *
 *  - No memory is allocated or freed.
 *
 *  - The blocks, which are not part of the CHAIN which starts
 *    with head_block, remain unchanged.
 *
 *  - storage fields remain unchanged.
 *
 *  - Previously obtained pointers remain valid.
 *
 * EXAMPLE USAGE:
 *  - OutputStream *stream = ...;
 *
 *  - block_arena_discard_unchecked(
 *      arena,
 *      stream->head_block,
 *      stream->tail_block,
 *      block_arena_len_to_block_count(stream->len)
 *    );
 */
void block_arena_discard_unchecked(
    BlockArena *arena,
    size_t head_block,
    size_t tail_block,
    size_t block_count
);

/*
 * NOTE:
 *  - This function is used to get new starting block index
 *    and byte offset after processing delta_bytes bytes
 *    starting from blocks[old(*start_block)].data[old(*byte_offset)].
 *
 * NOTE:
 *  - Debug builds (NDEBUG not defined) verify the PRE by walking
 *    the chain, which costs O(length of the chain).
 *
 * NOTATION:
 *  - blocks == arena->storage.data.
 *
 *  - block_size == BLOCK_ARENA_BLOCK_SIZE.
 *
 *  - delta_blocks == (delta_bytes + old(*byte_offset)) / block_size.
 *
 *  - next_n(b, n) == index of the block reached 
 *                              from b by following next n times;
 *                              next_n(b, 0) == b.
 *
 *  // This will be checked via loop in the debug mode.
 *  // Essentially total number of bytes in the sub-chain starting
 *  // with block index == old(*start_block).
 *  - bytes_remaining == (sum of used over the chain starting at
 *                       old(*start_block)) - old(*byte_offset).
 *
 * PRE:
 *  - arena points to a valid, readable BlockArena object,
 *    whose invariants hold.
 *
 *  - start_block and byte_offset points to readable, writable
 *    size_t objects.
 *
 *  - blocks[*start_block] must be an OWNED block.
 *
 *  - *byte_offset < blocks[*start_block].used.
 *
 *  // If delta_bytes cover all the remaining bytes, the caller
 *  // won't need a new starting position.
 *  - 0 < delta_bytes < bytes_remaining.
 *
 * POST:
 *  - *start_block == next_n(old(*start_block), delta_blocks).
 *
 *  - *byte_offset == (old(*byte_offset) + delta_bytes) % block_size.
 *
 *  - arena remains unmodified.
 *
 *  - blocks[*start_block] is OWNED and
 *    *byte_offset < blocks[*start_block].used.
 */
void block_arena_advance_position_unchecked(
    const BlockArena *arena,
    size_t *start_block,
    size_t *byte_offset,
    size_t delta_bytes
);

/*
 * NOTATION:
 *  - blocks == arena->storage.data.
 *
 * PRE:
 *  - arena points to a valid, readable BlockArena object,
 *    whose invariants hold.
 *
 *  - blocks[block_idx] is an OWNED block.
 *
 *  - byte_offset < blocks[block_idx].used.
 *
 * POST:
 *  - arena remains unmodified.
 *
 * RESULT:
 *  - Returns an OutputBlock with:
 *      - data       == blocks[block_idx].data + byte_offset.
 *      - len        == blocks[block_idx].used - byte_offset.
 *      - next_block == blocks[block_idx].next.
 *
 *  - The OutputBlock invariants hold; in particular, data is valid
 *    only until the arena grows, the chain is discarded, or the
 *    arena is destroyed.
 */
OutputBlock block_arena_get_output_block_unchecked(
    const BlockArena *arena,
    size_t block_idx,
    size_t byte_offset
);

/*
 * NOTATION:
 *  - block_size == BLOCK_ARENA_BLOCK_SIZE.
 *
 * RESULT:
 *  - Returns len / block_size + (len % block_size != 0).
 */
static inline size_t block_arena_len_to_block_count(size_t len)
{
    return len / BLOCK_ARENA_BLOCK_SIZE + 
           (len % BLOCK_ARENA_BLOCK_SIZE != 0);
}

#endif
