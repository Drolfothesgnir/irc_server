#include <stddef.h>
#include <stdio.h>

#include "typed_storage.h"
#include "test_assert.h"
#include "test_allocator.h"

DECLARE_TYPED_STORAGE(IntStorage, int)
DEFINE_TYPED_STORAGE(IntStorage, int)

static void check_storage_invariants(
    const IntStorage *storage
);

static void check_storage_zero_state(
    const IntStorage *storage
);

void test_init_valid(void);
void test_init_invalid_bounds(void);
void test_init_zero_capacity(void);
void test_ensure_capacity_from_zero(void);
void test_ensure_capacity_already_sufficient(void);
void test_ensure_capacity_equal_capacity(void);
void test_ensure_capacity_exceeds_max(void);
void test_ensure_capacity_preserves_elements(void);
void test_destroy_idempotent(void);
void test_init_alloc_failed(void);
void test_ensure_capacity_alloc_failed_preserves_elements(void);
void test_ensure_capacity_from_zero_alloc_failed(void);
void test_get_unchecked_valid(void);
void test_get_const_unchecked_valid(void);

int main(void)
{
    test_init_valid();
    test_init_invalid_bounds();
    test_init_zero_capacity();
    test_ensure_capacity_from_zero();
    test_ensure_capacity_already_sufficient();
    test_ensure_capacity_equal_capacity();
    test_ensure_capacity_exceeds_max();
    test_ensure_capacity_preserves_elements();
    test_destroy_idempotent();
    test_init_alloc_failed();
    test_ensure_capacity_alloc_failed_preserves_elements();
    test_ensure_capacity_from_zero_alloc_failed();
    test_get_unchecked_valid();
    test_get_const_unchecked_valid();

    return 0;
}

void test_init_valid(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 2, 10);
    check_storage_invariants(&storage);

    CHECK(result == STORAGE_OK);
    CHECK(storage.capacity == 2);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data != NULL);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_init_valid passed.\n");
}

void test_init_invalid_bounds(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 11, 10);

    CHECK(result == STORAGE_INVALID_BOUNDS);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    /*
     * No destroy needed
     */
    printf("[typed_storage]: test_init_invalid_bounds passed.\n");
}

void test_init_zero_capacity(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 0, 10);

    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);
    CHECK(storage.capacity == 0);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data == NULL);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_init_zero_capacity passed.\n");
}

void test_ensure_capacity_from_zero(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 0, 10);
    
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    result = IntStorage_ensure_capacity(&storage, 5);

    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    CHECK(storage.capacity >= 5);
    CHECK(storage.capacity <= 10);
    CHECK(storage.data != NULL);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_ensure_capacity_from_zero passed.\n");
}

void test_ensure_capacity_already_sufficient(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);
    
    int *original_data = storage.data;
    CHECK(original_data != NULL);

    result = IntStorage_ensure_capacity(&storage, 3);
    CHECK(result == STORAGE_OK);

    check_storage_invariants(&storage);
    CHECK(storage.capacity == 5);
    CHECK(storage.data != NULL);
    CHECK(storage.data == original_data);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_ensure_capacity_already_sufficient passed.\n");
}

void test_ensure_capacity_equal_capacity(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);
    
    int *original_data = storage.data;
    CHECK(original_data != NULL);

    result = IntStorage_ensure_capacity(&storage, 5);
    CHECK(result == STORAGE_OK);

    check_storage_invariants(&storage);
    CHECK(storage.capacity == 5);
    CHECK(storage.data != NULL);
    CHECK(storage.data == original_data);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_ensure_capacity_equal_capacity passed.\n");
}

void test_ensure_capacity_exceeds_max(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);
    
    int *original_data = storage.data;
    CHECK(original_data != NULL);

    for (int i = 0; i < 5; i++)
        storage.data[i] = i;

    result = IntStorage_ensure_capacity(&storage, 11);
    CHECK(result == STORAGE_MAX_CAPACITY);
    check_storage_invariants(&storage);

    CHECK(storage.capacity == 5);
    CHECK(storage.data != NULL);
    CHECK(storage.data == original_data);
    CHECK(storage.max_capacity == 10);

    for (int i = 0; i < 5; i++)
        CHECK(storage.data[i] == i);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_ensure_capacity_exceeds_max passed.\n");
}

void test_ensure_capacity_preserves_elements(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 2, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    storage.data[0] = 0;
    storage.data[1] = 1;
    size_t old_cap = storage.capacity;

    result = IntStorage_ensure_capacity(&storage, 5);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    CHECK(storage.data[0] == 0);
    CHECK(storage.data[1] == 1);
    CHECK(storage.capacity >= old_cap);
    CHECK(storage.capacity >= 5);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_ensure_capacity_preserves_elements passed.\n");
}

void test_destroy_idempotent(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 2, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_destroy_idempotent passed.\n");
}

void test_init_alloc_failed(void)
{
    IntStorage storage = {0};

    force_malloc_fail = 1;
    StorageResult result = IntStorage_init(&storage, 2, 10);
    force_malloc_fail = 0;

    CHECK(result == STORAGE_ALLOC_FAILED);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_init_alloc_failed passed.\n");
}
    
void test_ensure_capacity_alloc_failed_preserves_elements(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 10);

    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);
    
    int *old_data = storage.data;

    for (int i = 0; i < 5; i++)
        storage.data[i] = i;

    int *old_data_2 = &storage.data[2];
    int *old_data_4 = &storage.data[4];

    force_realloc_fail = 1;
    result = IntStorage_ensure_capacity(&storage, 10);
    force_realloc_fail = 0;

    CHECK(result == STORAGE_ALLOC_FAILED);
    check_storage_invariants(&storage);
    CHECK(storage.capacity == 5);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data == old_data);
    CHECK(&storage.data[2] == old_data_2);
    CHECK(&storage.data[4] == old_data_4);

    for (int i = 0; i < 5; i++)
        CHECK(storage.data[i] == i);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    printf(
        "[typed_storage]: \
test_ensure_capacity_alloc_failed_preserves_elements \
passed.\n"
    );
}

void test_ensure_capacity_from_zero_alloc_failed(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 0, 10);
    CHECK(result == STORAGE_OK);

    force_realloc_fail = 1;
    result = IntStorage_ensure_capacity(&storage, 5);
    force_realloc_fail = 0;

    CHECK(result == STORAGE_ALLOC_FAILED);
    check_storage_invariants(&storage);

    CHECK(storage.data == NULL);
    CHECK(storage.capacity == 0);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_ensure_capacity_from_zero_alloc_failed passed.\n");
}

void test_get_unchecked_valid(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 2, 10);
    CHECK(result == STORAGE_OK);

    storage.data[0] = 0;
    storage.data[1] = 1;

    int *old_data = storage.data;
    int *old_data_0 = &storage.data[0];
    int *old_data_1 = &storage.data[1];

    int *got = IntStorage_get_unchecked(&storage, 0);

    CHECK(*got == 0);
    CHECK(got == old_data_0);
    CHECK(storage.data == old_data);
    CHECK(&storage.data[0] == old_data_0);
    CHECK(&storage.data[1] == old_data_1);
    CHECK(storage.capacity == 2);
    CHECK(storage.max_capacity == 10);
    
    *got = 42;
    CHECK(storage.data[0] == 42);

    // maybe there should be a method to check if memory was allocated
    // or freed.
    // probably mocked functions with counters.

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_get_unchecked_valid passed.\n");
}

void test_get_const_unchecked_valid(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 2, 10);
    CHECK(result == STORAGE_OK);

    storage.data[0] = 42;
    storage.data[1] = 84;

    const IntStorage *const_storage = &storage;
    const int *got = IntStorage_get_const_unchecked(
        const_storage, 1
    );

    CHECK(got == &storage.data[1]);
    CHECK(*got == 84);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    printf("[typed_storage]: test_get_const_unchecked_valid passed.\n");
}

static void check_storage_invariants(
    const IntStorage *storage
)
{
    CHECK(storage != NULL);
    CHECK(storage->capacity <= storage->max_capacity);
    CHECK(storage->max_capacity <= SIZE_MAX / sizeof(int));
    CHECK((storage->data == NULL) == (storage->capacity == 0));
}

static void check_storage_zero_state(
    const IntStorage *storage
)
{
    CHECK(storage != NULL);
    CHECK(storage->capacity == 0);
    CHECK(storage->max_capacity == 0);
    CHECK(storage->data == NULL);
}
