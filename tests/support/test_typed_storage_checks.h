#include "test_assert.h"

#define DEFINE_TYPED_STORAGE_CHECKS(Name, Type)                         \
static inline void check_##Name##_invariants(const Name *s)             \
{                                                                       \
    CHECK(s != NULL);                                                   \
    CHECK(s->capacity <= s->max_capacity);                              \
    CHECK(s->max_capacity <= SIZE_MAX / sizeof(Type));                  \
    CHECK((s->data == NULL) == (s->capacity == 0));                     \
}                                                                       \
                                                                        \
static inline void check_##Name##_zero_state(const Name *s)             \
{                                                                       \
    CHECK(s != NULL);                                                   \
    CHECK(s->data == NULL);                                             \
    CHECK(s->capacity == 0);                                            \
    CHECK(s->max_capacity == 0);                                        \
}
