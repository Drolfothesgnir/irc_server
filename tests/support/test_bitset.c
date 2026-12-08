#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "test_bitset.h"

void bitset_init(Bitset *set, size_t n_blocks)
{
    assert(set != NULL);
    assert(n_blocks <= SIZE_MAX / sizeof(uint64_t));
    assert(n_blocks <= SIZE_MAX / 64);

    uint64_t *data = calloc(n_blocks, sizeof(uint64_t));
    assert(data != NULL);

    set.data = data;
    set.n_blocks = n_blocks;
}

bool bitset_try(Bitset *set, uint64_t value)
{
    assert(set != NULL);
    assert(set->data != NULL);
    assert(value <= SIZE_MAX >> 6);
    assert(value < set->n_blocks << 6);

    uint64_t block_i = value >> 6;
    uint64_t pos_i = value & 63;

    bool has = (set->data[block_i] & pos_i) == 1;

    if (!has)
        set->data[block_i] |= pos_i;

    return has;
}

void bitset_clear(Bitset *set)
{
    assert(set != NULL);
    assert(set->data != NULL);
    assert(set->n_blocks <= SIZE_MAX / sizeof(uint64_t));

    memset(set->data, 0, set->n_blocks * sizeof(uint64_t));
}
