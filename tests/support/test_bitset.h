#ifndef TEST_BITSET_H
#define TEST_BITSET_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    uint64_t *data;
    size_t n_blocks;
} Bitset;

void bitset_init(Bitset *set, size_t n_blocks);

// Checks if set contains a value and adds it if it doesn't.
bool bitset_try(Bitset *set, uint64_t value);

void bitset_clear(Bitset *set);

#endif
