#include "test_allocator.h"
#include "test_assert.h"

#include <stdlib.h>

// Linker provides these due to --wrap
void *__real_malloc(size_t size);
void *__real_realloc(void* ptr, size_t size);
void __real_free(void *ptr);

// Global flags you can control from inside your tests
int force_malloc_fail = 0;
int force_realloc_fail = 0;
AllocStats alloc_stats = {0};

void alloc_stats_reset(void) { alloc_stats = (AllocStats) {0}; }

void force_alloc_fail(int fail)
{
    force_malloc_fail = fail;
    force_realloc_fail = fail;
}

void check_alloc(
    size_t malloc_count,
    size_t realloc_count,
    size_t free_count
)
{
    CHECK(alloc_stats.malloc_calls == malloc_count);
    CHECK(alloc_stats.realloc_calls == realloc_count);
    CHECK(alloc_stats.free_calls == free_count);
}

void check_no_alloc(void)
{
    check_alloc(0, 0, 0);
}

void *__wrap_malloc(size_t size)
{
    alloc_stats.malloc_calls++;
    return force_malloc_fail ? NULL : __real_malloc(size);
}

void *__wrap_realloc(void* ptr, size_t size)
{
    alloc_stats.realloc_calls++;
    return force_realloc_fail ? NULL : __real_realloc(ptr, size);
}

void __wrap_free(void *ptr)
{
    if (ptr != NULL) {
        alloc_stats.free_calls++;
        __real_free(ptr);
    }
}
