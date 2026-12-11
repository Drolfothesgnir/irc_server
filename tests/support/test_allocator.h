#ifndef TEST_ALLOCATOR_H
#define TEST_ALLOCATOR_H

#include <stddef.h>

typedef struct {
    size_t malloc_calls;
    size_t calloc_calls;
    size_t realloc_calls;
    size_t free_calls;
} AllocStats;

extern int force_malloc_fail;
extern int force_calloc_fail;
extern int force_realloc_fail;
extern AllocStats alloc_stats;

void alloc_stats_reset(void);

/*
 * Makes every allocation fail, whichever function the implementation
 * uses (malloc/calloc for a fresh block, realloc for growth, or either one
 * when growing from NULL).
 */
void force_alloc_fail(int fail);

void check_alloc_at(
    const char *file,
    int line,
    size_t malloc_calls,
    size_t calloc_calls,
    size_t realloc_calls,
    size_t free_calls
);

/*
 * Checks allocator calls since the last alloc_stats_reset().
 * free_calls counts non-NULL frees only.
 */
#define check_alloc(malloc_calls, calloc_calls, realloc_calls, free_calls)  \
    check_alloc_at(                                                         \
        __FILE__,                                                           \
        __LINE__,                                                           \
        (malloc_calls),                                                     \
        (calloc_calls),                                                     \
        (realloc_calls),                                                    \
        (free_calls)                                                        \
    )

/*
 * POST: "No memory is allocated or freed."
 */
#define check_no_alloc() check_alloc(0, 0, 0, 0)

void *__wrap_malloc(size_t size);
void *__wrap_calloc(size_t num, size_t size);
void *__wrap_realloc(void *ptr, size_t size);
void __wrap_free(void *ptr);

#endif
