#ifndef TEST_ALLOCATOR_H
#define TEST_ALLOCATOR_H

#include <stddef.h>

typedef struct {
    size_t malloc_calls;
    size_t realloc_calls;
    size_t free_calls;
} AllocStats;

extern int force_malloc_fail;
extern int force_realloc_fail;
extern AllocStats alloc_stats;

void alloc_stats_reset(void);

/*
 * Makes every allocation fail, whichever function the implementation
 * uses (malloc for a fresh block, realloc for growth, or either one
 * when growing from NULL).
 */
void force_alloc_fail(int fail);

/*
 * Checks allocator calls since the last alloc_stats_reset().
 * free_count counts non-NULL frees only.
 */
void check_alloc(
    size_t malloc_count,
    size_t realloc_count,
    size_t free_count
);

/*
 * POST: "No memory is allocated or freed."
 */
void check_no_alloc(void);

void *__wrap_malloc(size_t size);
void *__wrap_realloc(void *ptr, size_t size);
void __wrap_free(void *ptr);

#endif
