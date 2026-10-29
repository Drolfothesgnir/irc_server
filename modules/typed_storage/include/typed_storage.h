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
typedef struct {                                                        \
    Type *data;                                                         \
    size_t capacity;                                                    \
    size_t max_capacity;                                                \
} Name;                                                                 \
                                                                        \
/*                                                                      \
 * Name##_init allocates memory for the storage and sets its capacity   \
 * and max capacity.                                                    \
 * If the function was called with proper arguments but                 \
 * initial_capacity equal to 0, the storage's data will not be          \
 * allocated initially and can be allocated lazily, using               \
 * Name##_ensure_capacity.                                              \
 *                                                                      \
 * Preconditions:                                                       \
 *  - storage points to a valid, writable Name object.                  \
 *                                                                      \
 *  - storage must not currently be in an initialized state.            \
 *    It must either:                                                   \
 *      - never have been initialized.                                  \
 *      - have been destroyed after initialization.                     \
 *      - have been left reset after a failed init.                     \
 *                                                                      \
 * Returns (in descending priority):                                    \
 *  - If initial_capacity is greater than max_capacity,                 \
 *    STORAGE_INVALID_BOUNDS will be returned.                          \
 *                                                                      \
 *  - If max_capacity is greater than SIZE_MAX / sizeof(Type)           \
 *    STORAGE_INVALID_BOUNDS will be returned.                          \
 *                                                                      \
 *  - If initial_capacity is 0, STORAGE_OK will be returned.            \
 *                                                                      \
 *  - If memory allocation fails, STORAGE_ALLOC_FAILED will be          \
 *    returned.                                                         \
 *                                                                      \
 *  - If memory allocation succeeds, STORAGE_OK will be returned.       \
 *                                                                      \
 * Postconditions:                                                      \
 *  - If STORAGE_INVALID_BOUNDS or STORAGE_ALLOC_FAILED were returned   \
 *    storage.data will be NULL and both storage.capacity and           \
 *    storage.max_capacity will equal 0.                                \
 *                                                                      \
 *  - If STORAGE_OK was returned and initial_capacity is 0,             \
 *    storage.data will be NULL, storage.capacity will equal 0 and      \
 *    storage.max_capacity will equal max_capacity.                     \
 *                                                                      \
 *  - If STORAGE_OK was returned and initial_capacity is greater than   \
 *    0, storage.data will be a valid pointer pointing to an array of   \
 *    uninitialized Type##s. The size of the array will be equal to     \
 *    initial_capacity. storage.capacity will be equal to               \
 *    initial_capacity and storage.max_capacity will be equal to        \
 *    max_capacity.                                                     \
 */                                                                     \
StorageResult Name##_init(                                              \
    Name *storage,                                                      \
    size_t initial_capacity,                                            \
    size_t max_capacity                                                 \
);                                                                      \
                                                                        \
/*                                                                      \
 * Name##_destroy frees memory allocated for storage and sets its       \
 * fields to zero values.                                               \
 * The operation is idempotent.                                         \
 *                                                                      \
 * Preconditions:                                                       \
 *  - storage must point to either:                                     \
 *      - writable Name object with storage.data pointing to a valid    \
 *        allocated memory.                                             \
 *                                                                      \
 *      - writable Name object with storage.data equal to NULL.         \
 *                                                                      \
 * Postconditions:                                                      \
 *  - If storage.data points to a valid allocated memory, the memory    \
 *    will be freed and storage.data will be set to NULL.               \
 *                                                                      \
 *  - If storage.data is equal NULL it will remain like this.           \
 *                                                                      \
 *  - If storage.data is not a result of the malloc/calloc/realloc,     \
 *    that is, is not a pointer to an allocated memory the behavior     \
 *    will be undefined.                                                \
 *                                                                      \
 *  - Both storage.capacity and storage.max_capacity will be set to 0   \
 */                                                                     \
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
