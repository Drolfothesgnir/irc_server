#include <stddef.h>
#include <stdio.h>

#include "typed_storage.h"
#include "test_assert.h"

DECLARE_TYPED_STORAGE(IntStorage, int)
DEFINE_TYPED_STORAGE(IntStorage, int)

static void check_storage_invariants(
    const IntStorage *storage
);

void test_init_valid(void);
void test_init_invalid_bounds(void);
void test_init_zero_capacity(void);
void test_ensure_capacity_from_zero(void);
void test_ensure_capacity_already_sufficient(void);
void test_ensure_capacity_exceeds_max(void);

int main(void)
{
    test_init_valid();
    test_init_invalid_bounds();
    test_init_zero_capacity();
    test_ensure_capacity_from_zero();
    test_ensure_capacity_already_sufficient();
    test_ensure_capacity_exceeds_max();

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

    printf("[typed_storage]: test_init_valid passed.\n");
}

void test_init_invalid_bounds(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 11, 10);
    check_storage_invariants(&storage);

    CHECK(result == STORAGE_INVALID_BOUNDS);
    CHECK(storage.capacity == 0);
    CHECK(storage.max_capacity == 0);
    CHECK(storage.data == NULL);

    /*
     * No destroy needed
     */
    printf("[typed_storage]: test_init_invalid_bounds passed.\n");
}

void test_init_zero_capacity(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 0, 10);
    check_storage_invariants(&storage);

    CHECK(result == STORAGE_OK);
    CHECK(storage.capacity == 0);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data == NULL);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);

    printf("[typed_storage]: test_init_zero_capacity passed.\n");
}

void test_ensure_capacity_from_zero(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 0, 10);
    check_storage_invariants(&storage);
    CHECK(result == STORAGE_OK);
    
    result = IntStorage_ensure_capacity(&storage, 5);
    check_storage_invariants(&storage);

    CHECK(result == STORAGE_OK);
    CHECK(storage.capacity >= 5);
    CHECK(storage.capacity <= 10);
    CHECK(storage.data != NULL);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);

    printf("[typed_storage]: test_ensure_capacity_from_zero passed.\n");
}

void test_ensure_capacity_already_sufficient(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 10);
    check_storage_invariants(&storage);
    CHECK(result == STORAGE_OK);
    
    int *original_data = storage.data;
    CHECK(original_data != NULL);

    result = IntStorage_ensure_capacity(&storage, 3);
    check_storage_invariants(&storage);

    CHECK(result == STORAGE_OK);
    CHECK(storage.capacity == 5);
    CHECK(storage.data != NULL);
    CHECK(storage.data == original_data);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);

    printf("[typed_storage]: test_ensure_capacity_already_sufficient passed.\n");
}

void test_ensure_capacity_exceeds_max(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 10);
    check_storage_invariants(&storage);
    CHECK(result == STORAGE_OK);
    
    int *original_data = storage.data;
    CHECK(original_data != NULL);

    result = IntStorage_ensure_capacity(&storage, 11);
    check_storage_invariants(&storage);

    CHECK(result == STORAGE_MAX_CAPACITY);
    CHECK(storage.capacity == 5);
    CHECK(storage.data != NULL);
    CHECK(storage.data == original_data);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);

    printf("[typed_storage]: test_ensure_capacity_exceeds_max passed.\n");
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
