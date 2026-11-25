#ifndef TYPED_LIST_H
#define TYPED_LIST_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>

#include "typed_storage.h"

typedef enum {
    LIST_OK = 0,
    LIST_INVALID_BOUNDS,
    LIST_ALLOC_FAILED,
    LIST_MAX_CAPACITY
} ListResult;

/*
 * TYPED LIST MODULE CONTRACT
 *
 * DEPENDENCIES:
 *  - The embedded storage object is governed by the
 *    typed_storage module contract.
 *
 *  - All list operations preserve the storage contract.
 *
 * STATE:
 *  - Every valid list object satisfies the invariants defined by
 *    its type.
 *
 * ZERO STATE:
 *  - storage is in its zero state as defined by typed_storage.
 *
 *  - len == 0.
 *
 * OPERATIONS:
 *  - All operations preserve the invariants of valid list objects.
 *
 *  - destroy() resets the list to its zero state.
 *
 * OWNERSHIP:
 *  - Each list exclusively owns its embedded storage object.
 *
 *  - The embedded storage exclusively owns its allocation according
 *    to the typed_storage module contract.
 *
 *  - A list object must not be copied by value, except to transfer
 *    ownership: after copying *src into a zero-state *dst, *src must
 *    immediately be reset to ZERO STATE (storage in zero state and
 *    len == 0). Pointers into the allocation remain valid.
 *
 * CLIENT RESPONSIBILITIES:
 *  - The client must:
 *      - not modify any field of storage directly.
 *
 *      - not call Name##Storage_init() or Name##Storage_destroy()
 *        on the embedded storage.
 *
 *      - not modify len directly and use clear() instead.
 *
 *  - Exception: ownership transfer, as described in OWNERSHIP,
 *    requires resetting the source fields directly.
 *
 *  - The client may read and write elements in [0, len).
 *
 * USAGE:
 *  - Put DECLARE_TYPED_LIST(Name, Type) in a header (with an
 *    include guard) and DEFINE_TYPED_LIST(Name, Type) in exactly
 *    one .c file. Note that there is no ';' after either macro call
 *    calls. Putting a semicolon at the end of the call will raise
 *    a compiler warning.
 *
 *  - DECLARE_TYPED_LIST(Name, Type) also declares the type
 *    Name##Storage and its functions. These names must not be used
 *    elsewhere, and DEFINE_TYPED_STORAGE(Name##Storage, Type) must not
 *    be written separately (DEFINE_TYPED_LIST already contains it).
 *
 *  - The rules for Type follow the typed_storage module.
 *
 *  - Type must be a single identifier. Use a typedef for pointer,
 *    function-pointer and array types.
 *
 *  - init(..., 0, 0) succeeds; the resulting list cannot grow.
 *
 *  - Example:
 *      Name list = {0};
 *      if (Name_init(&list, 16, 1024) != LIST_OK) { ... }
 *
 *      ListResult result = Name_ensure_available(&list, 42);
 *
 *      switch (result) { ... }
 *
 *      Type item = ...;
 *      Name_push_unchecked(&list, item);
 *
 *      Name_destroy(&list);
 */

#define DECLARE_TYPED_LIST(Name, Type)                                  \
DECLARE_TYPED_STORAGE(Name##Storage, Type)                              \
                                                                        \
/*                                                                      \
 * INVARIANT:                                                           \
 *  - storage satisfies the invariants defined by                       \
 *    the typed_storage module.                                         \
 *                                                                      \
 *  - len <= storage.capacity.                                          \
 *                                                                      \
 *  - Elements in [0, len) are initialized Type objects.                \
 */                                                                     \
typedef struct {                                                        \
    Name##Storage storage;                                              \
    size_t len;                                                         \
} Name;                                                                 \
                                                                        \
/*                                                                      \
 * PRE:                                                                 \
 *  - list must point to a readable, writable Name object.              \
 *                                                                      \
 *  - list is in zero state.                                            \
 *                                                                      \
 * POST (LIST_OK):                                                      \
 *  - list->len == 0.                                                   \
 *                                                                      \
 *  - list->storage satisfies the STORAGE_OK                            \
 *    postconditions of Name##Storage_init().                           \
 *                                                                      \
 * POST (LIST_INVALID_BOUNDS):                                          \
 * POST (LIST_ALLOC_FAILED):                                            \
 *  - list remains in zero state.                                       \
 *                                                                      \
 *  - No memory is allocated or freed.                                  \
 *                                                                      \
 * RESULT:                                                              \
 *  - STORAGE_OK             -> LIST_OK.                                \
 *  - STORAGE_INVALID_BOUNDS -> LIST_INVALID_BOUNDS.                    \
 *  - STORAGE_ALLOC_FAILED   -> LIST_ALLOC_FAILED.                      \
 */                                                                     \
ListResult Name##_init(                                                 \
    Name *list,                                                         \
    size_t capacity,                                                    \
    size_t max_capacity                                                 \
);                                                                      \
                                                                        \
/*                                                                      \
 * The operation is idempotent.                                         \
 *                                                                      \
 * PRE:                                                                 \
 *  - list is valid, readable, writable Name object, whose              \
 *    invariants hold.                                                  \
 *                                                                      \
 * POST:                                                                \
 *  - list is in ZERO STATE.                                            \
 *                                                                      \
 *  - If old(list->storage.data) != NULL:                               \
 *      - The allocation is freed.                                      \
 *                                                                      \
 *      - all previously obtained pointers into that allocation         \
 *        are invalidated.                                              \
 */                                                                     \
void Name##_destroy(Name *list);                                        \
                                                                        \
/*                                                                      \
 * The operation is idempotent.                                         \
 *                                                                      \
 * PRE:                                                                 \
 *  - list is valid, writable Name object, whose invariants hold.       \
 *                                                                      \
 * POST:                                                                \
 *  - list->len == 0.                                                   \
 *                                                                      \
 *  - All fields of list->storage remain unchanged.                     \
 *                                                                      \
 *  - No Type slots are written.                                        \
 *                                                                      \
 *  - No memory is allocated or freed.                                  \
 */                                                                     \
static inline void Name##_clear(Name *list)                             \
{                                                                       \
    assert(list != NULL);                                               \
                                                                        \
    list->len = 0;                                                      \
}                                                                       \
                                                                        \
/*                                                                      \
 * PRE:                                                                 \
 *  - list points to a valid, readable, writable Name object,           \
 *    whose invariants hold.                                            \
 *                                                                      \
 * POST (LIST_OK):                                                      \
 *  - list->len == old(list->len).                                      \
 *                                                                      \
 *  - list->storage.capacity - list->len >= additional.                 \
 *                                                                      \
 *  - Existing elements in [0, len) are preserved.                      \
 *                                                                      \
 *  - If old(storage.capacity) - old(len) >= additional:                \
 *      - The entire list remains unchanged.                            \
 *      - No memory is allocated or freed.                              \
 *                                                                      \
 *  - If storage growth was performed:                                  \
 *      - The STORAGE_OK postconditions of                              \
 *        Name##Storage_ensure_capacity() hold.                         \
 *                                                                      \
 *      - Any pointers into old(list->storage.data) become invalid.     \
 *                                                                      \
 * POST (LIST_MAX_CAPACITY):                                            \
 * POST (LIST_ALLOC_FAILED):                                            \
 *  - The entire list remains unchanged.                                \
 *                                                                      \
 *  - No memory is allocated or freed.                                  \
 *                                                                      \
 *  - All previously valid pointers into storage                        \
 *    remain valid.                                                     \
 *                                                                      \
 * RESULT (in priority order):                                          \
 *  - If sufficient unused capacity exists:                             \
 *      - returns LIST_OK.                                              \
 *                                                                      \
 *  - If additional > list->storage.max_capacity - list->len:           \
 *      - returns LIST_MAX_CAPACITY.                                    \
 *                                                                      \
 *  - Otherwise, the result corresponds to                              \
 *    Name##Storage_ensure_capacity():                                  \
 *      - STORAGE_ALLOC_FAILED -> LIST_ALLOC_FAILED.                    \
 *                                                                      \
 *      - STORAGE_OK -> LIST_OK.                                        \
 */                                                                     \
ListResult Name##_ensure_available(                                     \
    Name *list,                                                         \
    size_t additional                                                   \
);                                                                      \
                                                                        \
/*                                                                      \
 * PRE:                                                                 \
 *  - list points to a valid, readable, writable Name object,           \
 *    whose invariants hold.                                            \
 *                                                                      \
 *  - list->len < list->storage.capacity.                               \
 *                                                                      \
 * POST:                                                                \
 *  - list->len == old(list->len) + 1.                                  \
 *                                                                      \
 *  - list->storage.data[old(list->len)] has value of item.             \
 *                                                                      \
 *  - Elements in [0, old(list->len)) remain unchanged.                 \
 *                                                                      \
 *  - All storage fields remain unchanged.                              \
 *                                                                      \
 *  - No memory is allocated or freed.                                  \
 *                                                                      \
 *  - All previously valid pointers into storage                        \
 *    remain valid.                                                     \
 */                                                                     \
static inline void Name##_push_unchecked(                               \
    Name *list,                                                         \
    Type item                                                           \
)                                                                       \
{                                                                       \
    assert(list != NULL);                                               \
    assert(list->len < list->storage.capacity);                         \
                                                                        \
    Type *ptr = Name##Storage_get_unchecked(                            \
        &list->storage, list->len                                       \
    );                                                                  \
                                                                        \
    *ptr = item;                                                        \
    list->len++;                                                        \
}                                                                       \
                                                                        \
/*                                                                      \
 * PRE:                                                                 \
 *  - list is a valid, readable, writable Name object,                  \
 *    whose invariants hold.                                            \
 *                                                                      \
 *  - index < list->len.                                                \
 *                                                                      \
 * POST:                                                                \
 *  - list->len == old(list->len).                                      \
 *                                                                      \
 *  - The postconditions of                                             \
 *    Name##Storage_get_unchecked() hold.                               \
 *                                                                      \
 * RESULT:                                                              \
 *  - Returns a writable pointer to the initialized element at index.   \
 */                                                                     \
static inline Type *Name##_get_unchecked(                               \
    Name *list,                                                         \
    size_t index                                                        \
)                                                                       \
{                                                                       \
    assert(list != NULL);                                               \
    assert(index < list->len);                                          \
                                                                        \
    return Name##Storage_get_unchecked(                                 \
            &list->storage, index                                       \
    );                                                                  \
}                                                                       \
                                                                        \
/*                                                                      \
 * PRE:                                                                 \
 *  - list is a valid, readable Name object, whose invariants hold.     \
 *                                                                      \
 *  - index < list->len.                                                \
 *                                                                      \
 * POST:                                                                \
 *  - list->len == old(list->len).                                      \
 *                                                                      \
 *  - The postconditions of                                             \
 *    Name##Storage_get_const_unchecked() hold.                         \
 *                                                                      \
 * RESULT:                                                              \
 *  - Returns a read-only pointer to the initialized element at index.  \
 */                                                                     \
static inline const Type *Name##_get_const_unchecked(                   \
    const Name *list,                                                   \
    size_t index                                                        \
)                                                                       \
{                                                                       \
    assert(list != NULL);                                               \
    assert(index < list->len);                                          \
                                                                        \
    return Name##Storage_get_const_unchecked(                           \
            &list->storage, index                                       \
    );                                                                  \
}

#define DEFINE_TYPED_LIST(Name, Type)                                   \
DEFINE_TYPED_STORAGE(Name##Storage, Type)                               \
                                                                        \
ListResult Name##_init(                                                 \
    Name *list,                                                         \
    size_t capacity,                                                    \
    size_t max_capacity                                                 \
)                                                                       \
{                                                                       \
    assert(list != NULL);                                               \
    assert(list->len == 0);                                             \
                                                                        \
    StorageResult res = Name##Storage_init(                             \
        &list->storage,                                                 \
        capacity,                                                       \
        max_capacity                                                    \
    );                                                                  \
                                                                        \
    switch(res) {                                                       \
        case STORAGE_OK:                                                \
            break;                                                      \
                                                                        \
        case STORAGE_INVALID_BOUNDS:                                    \
            return LIST_INVALID_BOUNDS;                                 \
                                                                        \
        case STORAGE_ALLOC_FAILED:                                      \
            return LIST_ALLOC_FAILED;                                   \
                                                                        \
        default:                                                        \
            assert(0 && "init: invariant violation");                   \
            abort();                                                    \
    }                                                                   \
                                                                        \
    return LIST_OK;                                                     \
}                                                                       \
                                                                        \
void Name##_destroy(Name *list)                                         \
{                                                                       \
    assert(list != NULL);                                               \
                                                                        \
    Name##Storage_destroy(&list->storage);                              \
    list->len = 0;                                                      \
}                                                                       \
                                                                        \
ListResult Name##_ensure_available(                                     \
    Name *list,                                                         \
    size_t additional                                                   \
)                                                                       \
{                                                                       \
    assert(list != NULL);                                               \
    assert(list->len <= list->storage.capacity);                        \
    assert(list->storage.capacity <= list->storage.max_capacity);       \
                                                                        \
    if (additional <= list->storage.capacity - list->len)               \
        return LIST_OK;                                                 \
                                                                        \
    if (additional > list->storage.max_capacity - list->len)            \
        return LIST_MAX_CAPACITY;                                       \
                                                                        \
    size_t new_cap = additional + list->len;                            \
                                                                        \
    StorageResult res = Name##Storage_ensure_capacity(                  \
        &list->storage,                                                 \
        new_cap                                                         \
    );                                                                  \
                                                                        \
    switch (res) {                                                      \
        case STORAGE_OK:                                                \
            return LIST_OK;                                             \
                                                                        \
        case STORAGE_ALLOC_FAILED:                                      \
            return LIST_ALLOC_FAILED;                                   \
                                                                        \
        default:                                                        \
            assert(0 && "ensure_available: invariat vioaltion");        \
            abort();                                                    \
    }                                                                   \
}

#endif
