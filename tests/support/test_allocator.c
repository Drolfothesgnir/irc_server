#include <stdlib.h>

// Linker provides these due to --wrap
void* __real_malloc(size_t size);
void* __real_realloc(void* ptr, size_t size);

// Global flags you can control from inside your tests
int force_malloc_fail = 0;
int force_realloc_fail = 0;

void* __wrap_malloc(size_t size) {
    if (force_malloc_fail) {
        return NULL;
    }
    return __real_malloc(size);
}

void* __wrap_realloc(void* ptr, size_t size) {
    if (force_realloc_fail) {
        return NULL;
    }
    return __real_realloc(ptr, size);
}
