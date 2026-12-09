#ifndef TEST_BITSET_H
#define TEST_BITSET_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/*
 * BITSET MODULE CONTRACT:
 *
 * STATE:
 *  - Every valid set object satisfies the invariants defined by
 *    its type.
 *
 * ZERO STATE:
 *  - data == NULL.
 *
 *  - n_blocks == 0.
 *
 * OPERATIONS:
 *  - All operations preserve the invariants of valid set objects.
 *
 *  - bitset_destroy() resets the set to its zero state.
 *
 * OWNERSHIP:
 *  - Each set exclusively owns its allocated memory.
 *
 *  - bitset_destroy() releases the owned allocation.
 *
 *  - A set object must not be copied by value, except to
 *    transfer ownership: after copying *src into a zero-state *dst,
 *    *src must immediately be reset to ZERO STATE. Pointers into
 *    the allocation remain valid across the transfer.
 *
 * CLIENT RESPONSIBILITIES:
 *  - To ensure correct usage of the set, the client must:
 *      - not modify n_blocks directly.
 *
 *      - not free, realloc or reassign data directly.
 *
 *  - Exception: ownership transfer, as described in OWNERSHIP,
 *    requires resetting the source fields directly.
 *
 * USAGE:
 *  - Example:
 *      Bitset set = {0};
 *
 *      bitset_init(&set, 16);
 *
 *      bitset_add(&set, 31);
 *
 *      bool has = bitset_try(&set, 63); // has == false
 *      assert(!has);
 *
 *      // the last bitset_try() added 63 to the set.
 *      has = bitset_try(&set, 63); // has == true
 *      assert(has);
 *
 *      has = bitset_has(&set, 31); // has == true
 *      assert(has);
 *
 *      bitset_delete(&set, 31);
 *
 *      has = bitset_has(&set, 31); // has == false
 *      assert(!has);
 *
 *      // the next bitset_try() will cause an error
 *      // because this set can hold only values in range [0, 1023].
 *      has = bitset_try(&set, 1024); 
 *
 *      ...
 *
 *      // resets all values to 0.
 *      bitset_clear(&set);
 *
 *      bitset_destroy(&set);
 */

/*
 * INVARIANT:
 *  - (data == NULL) == (n_blocks == 0).
 *
 *  - n_blocks <= SIZE_MAX / sizeof(uint64_t);
 *
 *  - if n_blocks > 0:
 *      - data points to the beginning of a live, free compatible
 *        allocation of at least `n_blocks` uint64_t items.
 *
 *      - Items in data[0, n_blocks) are initialized and writable.
 */
typedef struct {
    uint64_t *data;
    size_t n_blocks;
} Bitset;

/*
 * PRE:
 *  - set must point to a readable, writable Bitset object,
 *    in ZERO state.
 *
 *  - n_blocks <= SIZE_MAX / sizeof(uint64_t).
 *
 * POST:
 *  - set->n_blocks == n_blocks.
 *
 *  - If n_blocks == 0:
 *      - set->data == NULL.
 *
 *  - If n_blocks > 0:
 *      - set->data != NULL and is correct according to
 *        the invariant.
 *
 *      - for each i in [0, n_blocks):
 *          - set->data[i] == 0.
 */
void bitset_init(Bitset *set, size_t n_blocks);

/*                                                                     
 * The operation is idempotent.
 *
 * PRE:
 *  - set is readable, writable Bitset object, whose invariants
 *    hold.
 *
 * POST:
 *  - set->n_blocks == 0.
 *
 *  - set->data == NULL.
 *
 *  - If old(set->data) != NULL:
 *      - all previously obtained pointers into that allocation
 *        are invalidated.
 */
void bitset_destroy(Bitset *set);

/*
 * NOTE:
 *  - This operation is idempotent.
 *
 * NOTATION:
 *  - block_idx == value / 64.
 *
 *  - pos_idx == value % 64.
 *
 * PRE:
 *  - set must point to a readable, writable Bitset object,
 *    whose invariants hold.
 *
 *  - value / 64 < set->n_blocks.
 *
 * POST:
 *  // - set->data[block_idx] |= (1 << pos_idx).
 *  - The bit at position pos_idx of set->data[block_idx] is 1.
 *
 *  - The rest bits of the block remain unchanged.
 *
 *  - All other blocks remain unmodified.
 *
 *  - No memory is allocated or freed.
 */
void bitset_add(Bitset *set, uint64_t value);

/*
 * NOTE:
 *  - This operation is idempotent.
 *
 * NOTATION:
 *  - block_idx == value / 64.
 *
 *  - pos_idx == value % 64.
 *
 * PRE:
 *  - set must point to a readable, writable Bitset object,
 *    whose invariants hold.
 *
 *  - value / 64 < set->n_blocks.
 *
 * POST:
 *  - The bit at position pos_idx of set->data[block_idx] is 0.
 *
 *  - The rest bits of the block remain unchanged.
 *
 *  - All other blocks remain unmodified.
 *
 *  - No memory is allocated or freed.
 */
void bitset_delete(Bitset *set, uint64_t value);

/*
 * NOTATION:
 *  - block_idx == value / 64.
 *
 *  - pos_idx == value % 64.
 *
 * PRE:
 *  - set must point to a readable Bitset object,
 *    whose invariants hold.
 *
 *  - value / 64 < set->n_blocks.
 *
 * POST:
 *  - set remains unmodified.
 *
 *  - No memory is allocated or freed.
 *
 * RESULT:
 *  - If the bit at position pos_idx of set->data[block_idx] is 1:
 *      - Returns true.
 *
 *  - Otherwise:
 *      - Returns false.
 */
bool bitset_has(const Bitset *set, uint64_t value);

/*
 * NOTATION:
 *  - block_idx == value / 64.
 *
 *  - pos_idx == value % 64.
 *
 * PRE:
 *  - set must point to a readable, writable Bitset object,
 *    whose invariants hold.
 *
 *  - value / 64 < set->n_blocks.
 *
 * POST:
 *  - If (old(set->data[block_idx]) >> pos_idx) & 1 == 0:
 *      - set->data[block_idx] |= (1 << pos_idx).
 *
 *      - All other blocks remain unmodified.
 *
 *  - Otherwise:
 *      - set remains unmodified.
 *
 *      - No memory is allocated or freed.
 *
 * RESULT:
 *  - If (old(set->data[block_idx]) >> pos_idx) & 1 == 0:
 *      - Returns false.
 *
 *  - Otherwise:
 *      - Returns true.
 */
bool bitset_try(Bitset *set, uint64_t value);

/*
 * NOTE:
 *  - This operation is idempotent.
 *
 * PRE:
 *  - set must point to a readable, writable Bitset object,
 *    whose invariants hold.
 *
 * POST:
 *  - No memory is allocated or freed.
 *
 *  - If n_blocks > 0:
 *      - For each i in [0, n_blocks):
 *          - set->data[i] == 0.
 *
 *  - Otherwise:
 *      - set remains unmodified.
 */
void bitset_clear(Bitset *set);

#endif
