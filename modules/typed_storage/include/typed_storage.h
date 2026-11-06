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


/*
 * TYPED STORAGE MODULE CONTRACT
 *
 * STATE:
 *  - Every valid storage object satisfies the invariants defined by
 *    its type.
 *
 * ZERO STATE:
 *  - data == NULL.
 *
 *  - capacity == 0.
 *
 *  - max_capacity == 0.
 *
 * OPERATIONS:
 *  - All operations preserve the invariants of valid storage objects.
 *
 *  - Only init() and destroy() may change max_capacity.
 *      - init() established the configured maximum capacity 
 *        on success.
 *
 *      - destroy() resets the storage to its zero state.
 *
 * OWNERSHIP:
 *  - Each storage exclusively owns its allocated memory.
 *
 *  - destroy() releases the owned allocation.
 */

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
 *      - data points to the beginning of a live, free-compatible       \
 *        lallocation of at east `capacity` Type items.                 \
 *                                                                      \
 *      - Items in [0, capacity) are not neccessarily initialized.      \
 *                                                                      \
 *      - Items in [0, capacity) are writable.                          \
 */                                                                     \
typedef struct {                                                        \
    Type *data;                                                         \
    size_t capacity;                                                    \
    size_t max_capacity;                                                \
} Name;                                                                 \
                                                                        \
/*                                                                      \
 * PRE:                                                                 \
 *  - storage must point to a readable, writable Name object.           \
 *                                                                      \
 *  - storage->data == NULL.                                            \
 *                                                                      \
 *  - storage->capacity == 0.                                           \
 *                                                                      \
 *  - storage->max_capacity == 0.                                       \
 *                                                                      \
 * POST (STORAGE_OK):                                                   \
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
 * POST (STORAGE_INVALID_BOUNDS):                                       \
 *  - storage remain unchanged.                                         \
 *                                                                      \
 * RESULT (in priority order):                                          \
 *  - If initial_capacity > max_capacity:                               \
 *      returns STORAGE_INVALID_BOUNDS.                                 \
 *                                                                      \
 *  - If max_capacity > SIZE_MAX / sizeof(Type):                        \
 *      returns STORAGE_INVALID_BOUNDS.                                 \
 *                                                                      \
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
/*                                                                      \
 * The operation is idempotent.                                         \
 *                                                                      \
 * PRE:                                                                 \
 *  - storage is readable, writable Name object, whose invariants       \
 *    hold.                                                             \
 *                                                                      \
 * POST:                                                                \
 *  - storage->capacity == 0.                                           \
 *                                                                      \
 *  - storage->max_capacity == 0.                                       \
 *                                                                      \
 *  - If old(storage->data) != NULL:                                    \
 *      - all previosly obtained pointers into that allocation          \
 *        are invalidated.                                              \
 */                                                                     \
void Name##_destroy(Name *storage);                                     \
                                                                        \
/*                                                                      \
 * PRE:                                                                 \
 *  - storage is readable, writable Name object, whose invariants       \
 *    hold.                                                             \
 *                                                                      \
 * POST (STORAGE_OK):                                                   \
 *  - storage->capacity >= required_capacity.                           \
 *                                                                      \
 *  - storage->capacity >= old(storage->capacity).                      \
 *                                                                      \
 *  - For each slot i in [0, old(storage->capacity):                    \
 *      - The object representations of all existing slots in           \
 *        [0, old(storage->capacity) are preserved.                     \
 *                                                                      \
 *  - If memory reallocation was performed, any pointers into           \
 *    old(storage->data) become invalid.                                \
 *                                                                      \
 * POST (STORAGE_MAX_CAPACITY):                                         \
 * POST (STORAGE_ALLOC_FAILED):                                         \
 *  - All storage fields remain unchanged.                              \
 *                                                                      \
 *  - No memory is allocated or freed.                                  \
 *                                                                      \
 *  - No elements are modified.                                         \
 *                                                                      \
 *  - All previously valid pointers into the allocation remain valid.   \
 *                                                                      \
 * RESULT (in priority order):                                          \
 *  - If required_capacity <= old(storage->capacity):                   \
 *      returns STORAGE_OK.                                             \
 *                                                                      \
 *  - If required_capacity > storage->max_capacity:                     \
 *      returns STORAGE_MAX_CAPACITY.                                   \
 *                                                                      \
 *  - If memory reallocation failed:                                    \
 *      returns STORAGE_ALLOC_FAILED.                                   \
 *                                                                      \
 *  - Otherwise:                                                        \
 *      returns STORAGE_OK.                                             \
 */                                                                     \
StorageResult Name##_ensure_capacity(                                   \
    Name *storage,                                                      \
    size_t required_capacity                                            \
);                                                                      \
                                                                        \
/*                                                                      \
 * PRE:                                                                 \
 *  - storage is readable, writable Name object, whose invariants       \
 *    hold.                                                             \
 *                                                                      \
 *  - index < storage->capacity.                                        \
 *                                                                      \
 * POST:                                                                \
 *  - All storage fields remain unchanged.                              \
 *                                                                      \
 *  - No memory is allocated or freed.                                  \
 *                                                                      \
 *  - No elements are modified.                                         \
 *                                                                      \
 *  - All previously valid pointers into the allocation remain valid.   \
 *                                                                      \
 * RESULT:                                                              \
 *  - Returns &storage->data[index].                                    \
 *                                                                      \
 *  - The returned pointer refers to a writable Type slot.              \
 *                                                                      \
 *  - The slot is not neccesserily initialized.                         \
 */                                                                     \
static inline Type *                                                    \
Name##_get_unchecked(Name *storage, size_t index)                       \
{                                                                       \
    assert(storage != NULL);                                            \
    assert(storage->data != NULL);                                      \
    assert(index < storage->capacity);                                  \
    return &storage->data[index];                                       \
}                                                                       \
                                                                        \
/*                                                                      \
 * PRE:                                                                 \
 *  - storage is readable Name object, whose invariants                 \
 *    hold.                                                             \
 *                                                                      \
 *  - index < storage->capacity.                                        \
 *                                                                      \
 * POST:                                                                \
 *  - All storage fields remain unchanged.                              \
 *                                                                      \
 *  - No memory is allocated or freed.                                  \
 *                                                                      \
 *  - No elements are modified.                                         \
 *                                                                      \
 *  - All previously valid pointers into the allocation remain valid.   \
 *                                                                      \
 * RESULT:                                                              \
 *  - Returns &storage->data[index].                                    \
 *                                                                      \
 *  - The returned pointer provides read-only access to the slot.       \
 *                                                                      \
 *  - The slot is not neccesserily initialized.                         \
 */                                                                     \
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
    assert(storage->data == NULL);                                      \
    assert(storage->capacity == 0);                                     \
    assert(storage->max_capacity == 0);                                 \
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
    Type *new_data = malloc(initial_capacity * sizeof(Type));           \
    if (new_data == NULL)                                               \
        return STORAGE_ALLOC_FAILED;                                    \
                                                                        \
    storage->data = new_data;                                           \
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
