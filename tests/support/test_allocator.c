#include <stdlib.h>
#include <stdio.h>

#include "test_allocator.h"


// Linker provides these due to --wrap
void *__real_malloc(size_t size);
void *__real_calloc(size_t num, size_t size);
void *__real_realloc(void* ptr, size_t size);
void __real_free(void *ptr);

// Global flags you can control from inside your tests
int force_malloc_fail = 0;
int force_calloc_fail = 0;
int force_realloc_fail = 0;
AllocStats alloc_stats = {0};

void alloc_stats_reset(void) { alloc_stats = (AllocStats) {0}; }

void force_alloc_fail(int fail)
{
    force_malloc_fail = fail;
    force_calloc_fail = fail;
    force_realloc_fail = fail;
}

void check_alloc_at(
    const char *file,
    int line,
    size_t malloc_calls,
    size_t calloc_calls,
    size_t realloc_calls,
    size_t free_calls
)
{
    if (alloc_stats.malloc_calls == malloc_calls &&
        alloc_stats.calloc_calls == calloc_calls &&
        alloc_stats.realloc_calls == realloc_calls &&
        alloc_stats.free_calls == free_calls)
        return;

    fprintf(
        stderr,
        "CHECK FAILED: %s:%d: allocator calls "
        "(malloc, calloc, realloc, free): expected (%zu, %zu, %zu, %zu), "
        "got: (%zu, %zu, %zu, %zu)\n",
        file, line,
        malloc_calls, calloc_calls, realloc_calls, free_calls,
        alloc_stats.malloc_calls,
        alloc_stats.calloc_calls,
        alloc_stats.realloc_calls,
        alloc_stats.free_calls
    );

    exit(EXIT_FAILURE);
}

void *__wrap_malloc(size_t size)
{
    alloc_stats.malloc_calls++;
    return force_malloc_fail ? NULL : __real_malloc(size);
}

void *__wrap_calloc(size_t num, size_t size)
{
    alloc_stats.calloc_calls++;
    return force_calloc_fail ? NULL : __real_calloc(num, size);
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
