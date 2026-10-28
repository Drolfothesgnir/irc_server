#include <stddef.h>
#include <stdio.h>

#include "typed_storage.h"
#include "test_assert.h"

DECLARE_TYPED_STORAGE(IntStorage, int)
DEFINE_TYPED_STORAGE(IntStorage, int)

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
    IntStorage storage;

    StorageResult result = IntStorage_init(&storage, 2, 10);

    CHECK(result == STORAGE_OK);
    CHECK(storage.capacity == 2);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data != NULL);

    IntStorage_destroy(&storage);

    printf("[typed_storage]: test_init_valid passed.\n");
}

void test_init_invalid_bounds(void)
{
    IntStorage storage;

    StorageResult result = IntStorage_init(&storage, 11, 10);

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
    IntStorage storage;

    StorageResult result = IntStorage_init(&storage, 0, 10);

    CHECK(result == STORAGE_OK);
    CHECK(storage.capacity == 0);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data == NULL);

    IntStorage_destroy(&storage);

    printf("[typed_storage]: test_init_zero_capacity passed.\n");
}

void test_ensure_capacity_from_zero(void)
{
    IntStorage storage;

    StorageResult result = IntStorage_init(&storage, 0, 10);
    CHECK(result == STORAGE_OK);
    
    result = IntStorage_ensure_capacity(&storage, 5);

    CHECK(result == STORAGE_OK);
    CHECK(storage.capacity >= 5);
    CHECK(storage.capacity <= 10);
    CHECK(storage.data != NULL);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);

    printf("[typed_storage]: test_ensure_capacity_from_zero passed.\n");
}

void test_ensure_capacity_already_sufficient(void)
{
    IntStorage storage;

    StorageResult result = IntStorage_init(&storage, 5, 10);
    CHECK(result == STORAGE_OK);
    
    int *original_data = storage.data;
    CHECK(original_data != NULL);

    result = IntStorage_ensure_capacity(&storage, 3);

    CHECK(result == STORAGE_OK);
    CHECK(storage.capacity == 5);
    CHECK(storage.data != NULL);
    CHECK(storage.data == original_data);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);

    printf("[typed_storage]: test_ensure_capacity_already_sufficient passed.\n");
}

void test_ensure_capacity_exceeds_max(void)
{
    IntStorage storage;

    StorageResult result = IntStorage_init(&storage, 5, 10);
    CHECK(result == STORAGE_OK);
    
    int *original_data = storage.data;
    CHECK(original_data != NULL);

    result = IntStorage_ensure_capacity(&storage, 11);

    CHECK(result == STORAGE_MAX_CAPACITY);
    CHECK(storage.capacity == 5);
    CHECK(storage.data != NULL);
    CHECK(storage.data == original_data);
    CHECK(storage.max_capacity == 10);

    IntStorage_destroy(&storage);

    printf("[typed_storage]: test_ensure_capacity_exceeds_max passed.\n");
}
