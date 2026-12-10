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
 *  - words == NULL.
 *
 *  - n_words == 0.
 *
 * INITIALIZED STATE:
 *  - words points to the beginning of a live, free compatible
 *    allocation of at
 *
 *  - n_words > 0.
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
 *      - not modify n_words directly.
 *
 *      - not free, realloc or reassign words directly.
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
 *      // this call violates the function's PRE;
 *      // debug build will be aborted with assertion failure.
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
 *  - The set object can be either in the ZERO state OR
 *    the INITIALIZED state.
 *
 *  - (words == NULL) == (n_words == 0).
 *
 *  - n_words <= SIZE_MAX / sizeof(uint64_t);
 *
 *  - if the set is in the INITIALIZED state:
 *      - words points to the beginning of a live, free compatible
 *        allocation of at least `n_words` uint64_t items.
 *
 *      - Items in words[0, n_words) are initialized and writable.
 */
typedef struct {
    uint64_t *words;
    size_t n_words;
} Bitset;

/*
 * PRE:
 *  - set must point to a readable, writable Bitset object,
 *    in ZERO state.
 *
 *  - 0 < n_words <= SIZE_MAX / sizeof(uint64_t).
 *
 * POST:
 *  - set is in the INITIALIZED state.
 *
 *  - set->n_words == n_words.
 *
 *  - set->words != NULL and is correct according to
 *    the invariant.
 *
 *  - for each i in [0, n_words):
 *      - set->words[i] == 0.
 *
 *  - If memory cannot be allocated, the program prints a message
 *    and exits with EXIT_FAILURE.
 */
void bitset_init(Bitset *set, size_t n_words);

/*
 * The operation is idempotent.
 *
 * PRE:
 *  - set is either:
 *      - == NULL.
 *
 *      - readable, writable Bitset object in either the INITIALIZED OR
 *        ZERO states whose invariants hold.
 *
 * POST:
 *  - If set == NULL OR set is in the ZERO state,
 *    this is a no-op.
 *
 *  - Otherwise:
 *      - set is in the ZERO state.
 *
 *      - Allocated memory is freed and all previously obtained
 *        pointers into that allocation are invalidated.
 */
void bitset_destroy(Bitset *set);

/*
 * NOTE:
 *  - This operation is idempotent.
 *
 * NOTATION:
 *  - word_idx == value / 64.
 *
 *  - pos_idx == value % 64.
 *
 * PRE:
 *  - set must point to a readable, writable Bitset object in the
 *    INITIALIZED state, whose invariants hold.
 *
 *  - value / 64 < set->n_words.
 *
 * POST:
 *  - set is in the INITIALIZED state.
 *
 *  - The bit at position pos_idx of set->words[word_idx] is 1.
 *
 *  - The rest bits of the word remain unchanged.
 *
 *  - All other words remain unmodified.
 *
 *  - No memory is allocated or freed.
 */
void bitset_add(Bitset *set, uint64_t value);

/*
 * NOTE:
 *  - This operation is idempotent.
 *
 * NOTATION:
 *  - word_idx == value / 64.
 *
 *  - pos_idx == value % 64.
 *
 * PRE:
 *  - set must point to a readable, writable Bitset object in the
 *    INITIALIZED state, whose invariants hold.
 *
 *  - value / 64 < set->n_words.
 *
 * POST:
 *  - set is in the INITIALIZED state.
 *
 *  - The bit at position pos_idx of set->words[word_idx] is 0.
 *
 *  - The rest bits of the word remain unchanged.
 *
 *  - All other words remain unmodified.
 *
 *  - No memory is allocated or freed.
 */
void bitset_delete(Bitset *set, uint64_t value);

/*
 * NOTATION:
 *  - word_idx == value / 64.
 *
 *  - pos_idx == value % 64.
 *
 * PRE:
 *  - set must point to a readable Bitset object in the
 *    INITIALIZED state, whose invariants hold.
 *
 *  - value / 64 < set->n_words.
 *
 * POST:
 *  - set remains unmodified.
 *
 *  - No memory is allocated or freed.
 *
 * RESULT:
 *  - If the bit at position pos_idx of set->words[word_idx] is 1:
 *      - Returns true.
 *
 *  - Otherwise:
 *      - Returns false.
 */
bool bitset_has(const Bitset *set, uint64_t value);

/*
 * NOTATION:
 *  - word_idx == value / 64.
 *
 *  - pos_idx == value % 64.
 *
 * PRE:
 *  - set must point to a readable, writable Bitset object in the
 *    INITIALIZED state, whose invariants hold.
 *
 *  - value / 64 < set->n_words.
 *
 * POST:
 *  - set is in the INITIALIZED state.
 *
 *  - Bit pos_idx of set->words[word_idx] is 1.
 *
 *  - All other words remain unmodified.
 *
 *  - No memory is allocated or freed.
 *
 * RESULT:
 *  - Returns the old value of bit pos_idx of set->words[word_idx]:
 *    true if it was 1, false if it was 0.
 */
bool bitset_try(Bitset *set, uint64_t value);

/*
 * NOTE:
 *  - This operation is idempotent.
 *
 * PRE:
 *  - set is either:
 *      - == NULL.
 *
 *      - readable, writable Bitset object in either the INITIALIZED OR
 *        ZERO states whose invariants hold.
 *
 * POST:
 *  - No memory is allocated or freed.
 *
 *  - If set == NULL OR set is in the ZERO state:
 *      - set remains unmodified.
 *
 *  - Otherwise:
 *      - For each i in [0, n_words):
 *          - set->words[i] == 0.
 */
void bitset_clear(Bitset *set);

#endif
