#ifndef TYPED_LIST_H
#define TYPED_LIST_H

#include <stddef.h>
#include <stdint.h>

#include "typed_storage.h"

typedef enum {
    LIST_OK = 0,
    LIST_INVALID_BOUNDS,
    LIST_ALLOC_FAILED,
    LIST_MAX_CAPACITY,
    LIST_UNEXPECTED
} ListResult;

#define DECLARE_TYPED_LIST(Name, Type)                                      \
DECLARE_TYPED_STORAGE(Name##Storage, Type)                                  \
                                                                            \
typedef struct {                                                            \
    Name##Storage storage;                                                  \
    size_t len;                                                             \
} Name;                                                                     \
                                                                            \
ListResult Name##_init(                                                     \
    Name *list,                                                             \
    size_t capacity,                                                        \
    size_t max_capacity                                                     \
);                                                                          \
                                                                            \
void Name##_destroy(Name *list);                                            \
                                                                            \
static inline void Name##_clear(Name *list)                                 \
{                                                                           \
    assert(list != NULL);                                                   \
                                                                            \
    list->len = 0;                                                          \
}                                                                           \
                                                                            \
ListResult Name##_ensure_available(                                         \
    Name *list,                                                             \
    size_t additional                                                       \
);                                                                          \
                                                                            \
static inline void Name##_push_unchecked(                                   \
    Name *list,                                                             \
    Type item                                                               \
)                                                                           \
{                                                                           \
    assert(list != NULL);                                                   \
    assert(list->len < list->storage.capacity);                             \
                                                                            \
    list->storage.data[list->len++] = item;                                 \
}                                                                           \
                                                                            \
static inline Type *Name##_get_unchecked(                                   \
    Name *list,                                                             \
    size_t index                                                            \
)                                                                           \
{                                                                           \
    assert(list != NULL);                                                   \
    assert(index < list->len);                                              \
                                                                            \
    return &list->storage.data[index];                                      \
}                                                                           \
                                                                            \
static inline const Type *Name##_get_const_unchecked(                       \
    const Name *list,                                                       \
    size_t index                                                            \
)                                                                           \
{                                                                           \
    assert(list != NULL);                                                   \
    assert(index < list->len);                                              \
                                                                            \
    return &list->storage.data[index];                                      \
}

#define DEFINE_TYPED_LIST(Name, Type)                                       \
DEFINE_TYPED_STORAGE(Name##Storage, Type)                                   \
                                                                            \
ListResult Name##_init(                                                     \
    Name *list,                                                             \
    size_t capacity,                                                        \
    size_t max_capacity                                                     \
)                                                                           \
{                                                                           \
    assert(list != NULL);                                                   \
                                                                            \
    list->len = 0;                                                          \
                                                                            \
    StorageResult res = Name##Storage_init(                                 \
        &list->storage,                                                     \
        capacity,                                                           \
        max_capacity                                                        \
    );                                                                      \
                                                                            \
    switch(res) {                                                           \
        case STORAGE_OK:                                                    \
            break;                                                          \
                                                                            \
        case STORAGE_INVALID_BOUNDS:                                        \
            return LIST_INVALID_BOUNDS;                                     \
                                                                            \
        case STORAGE_ALLOC_FAILED:                                          \
            return LIST_ALLOC_FAILED;                                       \
                                                                            \
        default:                                                            \
            return LIST_UNEXPECTED;                                         \
    }                                                                       \
                                                                            \
    return LIST_OK;                                                         \
}                                                                           \
                                                                            \
void Name##_destroy(Name *list)                                             \
{                                                                           \
    assert(list != NULL);                                                   \
                                                                            \
    Name##Storage_destroy(&list->storage);                                  \
    list->len = 0;                                                          \
}                                                                           \
                                                                            \
ListResult Name##_ensure_available(                                         \
    Name *list,                                                             \
    size_t additional                                                       \
)                                                                           \
{                                                                           \
    assert(list != NULL);                                                   \
    assert(list->len <= list->storage.capacity);                            \
    assert(list->storage.capacity <= list->storage.max_capacity);           \
                                                                            \
    if (additional <= list->storage.capacity - list->len)                   \
        return LIST_OK;                                                     \
                                                                            \
    if (additional > list->storage.max_capacity - list->len)                \
        return LIST_MAX_CAPACITY;                                           \
                                                                            \
    size_t new_cap = additional + list->len;                                \
                                                                            \
    StorageResult res = Name##Storage_ensure_capacity(                      \
        &list->storage,                                                     \
        new_cap                                                             \
    );                                                                      \
                                                                            \
    switch (res) {                                                          \
        case STORAGE_OK:                                                    \
            return LIST_OK;                                                 \
                                                                            \
        case STORAGE_MAX_CAPACITY:                                          \
            return LIST_MAX_CAPACITY;                                       \
                                                                            \
        case STORAGE_ALLOC_FAILED:                                          \
            return LIST_ALLOC_FAILED;                                       \
                                                                            \
        default:                                                            \
            return LIST_UNEXPECTED;                                         \
    }                                                                       \
}                                                                           \
                                                                            \
#endif
