#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "test_bitset.h"

#define BITSET_REQUIRE_VALID(set, value)                                    \
    do {                                                                    \
        BITSET_REQUIRE((set) != NULL);                                      \
        BITSET_REQUIRE((set)->words != NULL);                               \
        BITSET_REQUIRE((set)->n_words > 0);                                 \
        BITSET_REQUIRE((set)->n_words <= SIZE_MAX / sizeof(uint64_t));      \
        BITSET_REQUIRE((value) / 64 < (set)->n_words);                      \
    } while (0)

#define BITSET_REQUIRE(cond) \
    ((cond) ? (void)0 : bitset_violation(__FILE__, __LINE__, #cond))

static void bitset_violation(
    const char *file,
    int line,
    const char *cond
);

void bitset_init(Bitset *set, size_t n_words)
{
    // checking ZERO state
    BITSET_REQUIRE(set != NULL);
    BITSET_REQUIRE(set->words == NULL);
    BITSET_REQUIRE(set->n_words == 0);

    // checking bounds
    BITSET_REQUIRE(n_words > 0);
    BITSET_REQUIRE(n_words <= SIZE_MAX / sizeof(uint64_t));

    uint64_t *words = calloc(n_words, sizeof(uint64_t));
    if (words == NULL) {
        fprintf(
            stderr,
            "[test_bitset]: Failed to allocate memory (calloc).\n"
        );
        exit(EXIT_FAILURE);
    }

    set->words = words;
    set->n_words = n_words;
}

void bitset_destroy(Bitset *set)
{
    if (set == NULL)
        return;

    BITSET_REQUIRE((set->words == NULL) == (set->n_words == 0));

    if (set->words == NULL)
        return;

    free(set->words);

    set->words = NULL;
    set->n_words = 0;
}

void bitset_add(Bitset *set, uint64_t value)
{
    BITSET_REQUIRE_VALID(set, value);

    uint64_t word_idx = (value >> 6);
    uint64_t bit_idx = (value & 63);

    set->words[word_idx] |= (UINT64_C(1) << bit_idx);
}

void bitset_delete(Bitset *set, uint64_t value)
{
    BITSET_REQUIRE_VALID(set, value);

    uint64_t word_idx = (value >> 6);
    uint64_t bit_idx = (value & 63);
    uint64_t mask = ~(UINT64_C(1) << bit_idx);

    set->words[word_idx] &= mask;
}

bool bitset_has(const Bitset *set, uint64_t value)
{
    BITSET_REQUIRE_VALID(set, value);

    uint64_t word_idx = (value >> 6);
    uint64_t bit_idx = (value & 63);

    return ((set->words[word_idx] >> bit_idx) & 1) == 1;
}

bool bitset_test_and_set(Bitset *set, uint64_t value)
{
    bool has = bitset_has(set, value);
    bitset_add(set, value);
    return has;
}

void bitset_clear(Bitset *set)
{
    if (set == NULL)
        return;

    BITSET_REQUIRE((set->words == NULL) == (set->n_words == 0));

    if (set->words == NULL)
        return;

    BITSET_REQUIRE(set->n_words <= SIZE_MAX / sizeof(uint64_t));

    memset(set->words, 0, set->n_words * sizeof(uint64_t));
}

static void bitset_violation(
    const char *file,
    int line,
    const char *cond
)
{
    fprintf(
        stderr,
        "[test_bitset]: contract violation %s:%d: '%s'.\n",
        file,
        line,
        cond
    );
    abort();
}
