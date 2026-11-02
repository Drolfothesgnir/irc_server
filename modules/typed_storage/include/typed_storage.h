#ifndef TYPED_STORAGE_H
#define TYPED_STORAGE_H

#include <stddef.h>
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

typedef enum {
    STORAGE_OK = 0,
    STORAGE_MAX_CAPACITY,
    STORAGE_ALLOC_FAILED,
    STORAGE_INVALID_BOUNDS
} StorageResult;


#define DECLARE_TYPED_STORAGE(Name, Type)                               \
/*                                                                      \
 * INVARIANT:                                                           \
 *  - capacity <= max_capacity.                                         \
 *                                                                      \
 *  - (data == NULL) == (capacity == 0).                                \
 *                                                                      \
 *  - max_capacity <= SIZE_MAX / sizeof(Type).                          \
 *                                                                      \
 *  - If capacity > 0:                                                  \
 *      - data points to the beginning of a live allocation of at       \
 *        least `capacity` Type items.                                  \
 *                                                                      \
 *      - Items in [0, capacity) are not neccessarily initialized.      \
 *                                                                      \
 *      - Items in [0, capacity) are writable.                          \
 *                                                                      \
 *      - This Name exclusively owns the allocation.                    \
 */                                                                     \
typedef struct {                                                        \
    Type *data;                                                         \
    size_t capacity;                                                    \
    size_t max_capacity;                                                \
} Name;                                                                 \
                                                                        \
/*                                                                      \
 * PRE:                                                                 \
 *  - storage must point to a writable Name object.                     \
 *                                                                      \
 *  - storage->data == NULL.                                            \
 *                                                                      \
 *  - storage->capacity == 0.                                           \
 *                                                                      \
 *  - storage->max_capacity == 0.                                       \
 *                                                                      \
 *  - initial_capacity < max_capacity.                                  \
 *                                                                      \
 *  - max_capacity <= SIZE_MAX / sizeof(Type).                          \
 *                                                                      \
 * POST (STORAGE_OK):                                                   \
 *  - Name invariants hold.                                             \
 *                                                                      \
 *  - storage->max_capacity == max_capacity.                            \
 *                                                                      \
 *  - storage->capacity == initial_capacity.                            \
 *                                                                      \
 *  - If initial_capacity == 0:                                         \
 *      - storage->data == NULL.                                        \
 *                                                                      \
 *  - If initial_capacity > 0:                                          \
 *      - storage->data != NULL and is correct according to the         \
 *        invariant.                                                    \
 *                                                                      \
 * POST (STORAGE_ALLOC_FAILED):                                         \
 *  - storage remain completely unchanged.                              \
 *                                                                      \
 * RESULT:                                                              \
 *  - If memory allocation fails:                                       \
 *      returns STORAGE_ALLOC_FAILED.                                   \
 *                                                                      \
 *  - Otherwise:                                                        \
 *      returns STORAGE_OK.                                             \
 */                                                                     \
StorageResult Name##_init(                                              \
    Name *storage,                                                      \
    size_t initial_capacity,                                            \
    size_t max_capacity                                                 \
);                                                                      \
                                                                        \
void Name##_destroy(Name *storage);                                     \
                                                                        \
StorageResult Name##_ensure_capacity(                                   \
    Name *storage,                                                      \
    size_t required_capacity                                            \
);                                                                      \
                                                                        \
static inline Type *                                                    \
Name##_get_unchecked(Name *storage, size_t index)                       \
{                                                                       \
    assert(storage != NULL);                                            \
    assert(index < storage->capacity);                                  \
    return &storage->data[index];                                       \
}                                                                       \
                                                                        \
                                                                        \
static inline const Type *                                              \
Name##_get_const_unchecked(                                             \
    const Name *storage,                                                \
    size_t index                                                        \
)                                                                       \
{                                                                       \
    assert(storage != NULL);                                            \
    assert(index < storage->capacity);                                  \
    return &storage->data[index];                                       \
}                                                           

#define DEFINE_TYPED_STORAGE(Name, Type)                                \
StorageResult                                                           \
Name##_init(                                                            \
    Name *storage,                                                      \
    size_t initial_capacity,                                            \
    size_t max_capacity                                                 \
)                                                                       \
{                                                                       \
    assert(storage != NULL);                                            \
                                                                        \
    storage->data = NULL;                                               \
    storage->capacity = 0;                                              \
    storage->max_capacity = 0;                                          \
                                                                        \
    if (initial_capacity > max_capacity)                                \
        return STORAGE_INVALID_BOUNDS;                                  \
                                                                        \
    if (max_capacity > SIZE_MAX / sizeof(Type))                         \
        return STORAGE_INVALID_BOUNDS;                                  \
                                                                        \
    if (initial_capacity == 0) {                                        \
        storage->max_capacity = max_capacity;                           \
        return STORAGE_OK;                                              \
    }                                                                   \
                                                                        \
    storage->data = malloc(initial_capacity * sizeof(Type));            \
    if (storage->data == NULL)                                          \
        return STORAGE_ALLOC_FAILED;                                    \
                                                                        \
    storage->capacity = initial_capacity;                               \
    storage->max_capacity = max_capacity;                               \
                                                                        \
    return STORAGE_OK;                                                  \
}                                                                       \
                                                                        \
void Name##_destroy(Name *storage)                                      \
{                                                                       \
    assert(storage != NULL);                                            \
                                                                        \
    free(storage->data);                                                \
    storage->data = NULL;                                               \
    storage->capacity = 0;                                              \
    storage->max_capacity = 0;                                          \
}                                                                       \
                                                                        \
StorageResult Name##_ensure_capacity(                                   \
    Name *storage,                                                      \
    size_t required_capacity                                            \
)                                                                       \
{                                                                       \
    assert(storage != NULL);                                            \
                                                                        \
    if (required_capacity <= storage->capacity)                         \
        return STORAGE_OK;                                              \
                                                                        \
    if (required_capacity > storage->max_capacity)                      \
        return STORAGE_MAX_CAPACITY;                                    \
                                                                        \
    size_t new_capacity =                                               \
        storage->capacity == 0 ? 1 : storage->capacity;                 \
                                                                        \
    while (new_capacity < required_capacity) {                          \
        if (new_capacity > storage->max_capacity / 2) {                 \
            new_capacity = storage->max_capacity;                       \
            break;                                                      \
        }                                                               \
                                                                        \
        new_capacity *= 2;                                              \
    }                                                                   \
                                                                        \
    void *new_data = realloc(                                           \
        storage->data,                                                  \
        new_capacity * sizeof(Type)                                     \
    );                                                                  \
                                                                        \
    if (new_data == NULL)                                               \
        return STORAGE_ALLOC_FAILED;                                    \
                                                                        \
    storage->data = new_data;                                           \
    storage->capacity = new_capacity;                                   \
                                                                        \
    return STORAGE_OK;                                                  \
}                                                                       

#endif
