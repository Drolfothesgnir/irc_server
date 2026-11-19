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

void *__wrap_malloc(size_t size);
void *__wrap_realloc(void *ptr, size_t size);
void __wrap_free(void *ptr);

#endif
