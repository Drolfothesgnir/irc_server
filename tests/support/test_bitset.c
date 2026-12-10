#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "test_bitset.h"

void bitset_init(Bitset *set, size_t n_words)
{
    // checking ZERO state
    assert(set != NULL);
    assert(set->data == NULL);
    assert(set->n_words == 0);

    // checking bounds
    assert(n_words > 0);
    assert(n_words <= SIZE_MAX / sizeof(uint64_t));

    uint64_t *words = calloc(n_words, sizeof(uint64_t));
    if (words == NULL) {
        fprintf(
            stderr,
            "[bitset]: Failed to allocate memory (calloc).\n"
        );
        abort();
    }

    set->words = words;
    set->n_words = n_words;
}

void bitset_destroy(Bitset *set)
{
    if (set == NULL)
        return;

    assert((set->words == NULL) == (set->n_words == 0));

    if (set->words == NULL)
        return;

    free(set->words);

    set->words = NULL;
    set->n_words = 0;
}

void bitset_add(Bitset *set, uint64_t value)
{
    // checking INITIALIZED state
    assert(set != NULL);
    assert(set->words != NULL);
    assert(set->n_words > 0);
    assert(set->n_words <= SIZE_MAX / sizeof(uint64_t));

    assert(value / 64 < set->n_words);

    uint64_t word_idx = (value >> 6);
    uint64_t pos_idx = (value & 63);

    set->words[word_idx] |= (1 << pos_idx);
}

void bitset_delete(Bitset *set, uint64_t value)
{
    // checking INITIALIZED state
    assert(set != NULL);
    assert(set->words != NULL);
    assert(set->n_words > 0);
    assert(set->n_words <= SIZE_MAX / sizeof(uint64_t));

    assert(value / 64 < set->n_words);

    uint64_t word_idx = (value >> 6);
    uint64_t pos_idx = (value & 63);
    uint64_t mask = ~(1 << pos_idx);

    set->words[word_idx] &= mask;
}

bool bitset_has(const Bitset *set, uint64_t value)
{
    // checking INITIALIZED state
    assert(set != NULL);
    assert(set->words != NULL);
    assert(set->n_words > 0);
    assert(set->n_words <= SIZE_MAX / sizeof(uint64_t));

    assert(value / 64 < set->n_words);

    uint64_t word_idx = (value >> 6);
    uint64_t pos_idx = (value & 63);

    return ((set->words[word_idx] >> pos_idx) & 1) == 1;
}

bool bitset_try(Bitset *set, uint64_t value)
{
    bool has = bitset_has(set, value);
    bitset_add(set, value);
    return has;
}

void bitset_clear(Bitset *set)
{
    if (set == NULL)
        return;

    assert((set->words == NULL) == (set->n_words == 0));

    if (set->words == NULL)
        return;

    assert(set->n_words <= SIZE_MAX / sizeof(uint64_t));

    memset(set->words, 0, set->n_words * sizeof(uint64_t));
}
