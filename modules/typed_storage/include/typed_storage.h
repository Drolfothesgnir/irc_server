#define TYPED_STORAGE_H

#include <stddef.h>
#include <assert.h>
#include <stdint.h>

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
    if (storage == NULL)                                                \
        return STORAGE_INVALID_BOUNDS;                                  \
                                                                        \
    if (initial_capacity > max_capacity)                                \
        return STORAGE_INVALID_BOUNDS;                                  \
                                                                        \
    storage->data = NULL;                                               \
    storage->capacity = 0;                                              \
    storage->max_capacity = max_capacity;                               \
                                                                        \
    if (initial_capacity == 0)                                          \
        return STORAGE_OK;                                              \
                                                                        \
    if (initial_capacity > SIZE_MAX / sizeof(Type))                     \
        return STORAGE_INVALID_BOUND;                                   \
                                                                        \
    storage->data = malloc(initial_capacity * sizeof(Type));            \
    if (storage->data == NULL)                                          \
        return STORAGE_ALLOC_FAILED;                                    \
                                                                        \
    storage->capacity = initial_capacity;                               \
                                                                        \
    return STORAGE_OK;                                                  \
}                                                                       \
                                                                        \
void Name##_destroy(Name *storage)                                      \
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
    if (required_capacity <= storage_capacity)                          \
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
    if (new_capacity > SIZE_MAX / sizeof(Type))                         \
        return STORAGE_MAX_CAPACITY;                                    \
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
