#include <assert.h>
#include <stddef.h>
#include <stdio.h>

#include "typed_storage.h"

DECLARE_TYPED_STORAGE(IntStorage, int)
DEFINE_TYPED_STORAGE(IntStorage, int)

void test_init_valid(void);
void test_init_invalid_bounds(void);

int main(void)
{
    test_init_valid();
    test_init_invalid_bounds();

    return 0;
}

void test_init_valid(void)
{
    IntStorage storage;

    StorageResult result = IntStorage_init(&storage, 2, 10);

    assert(result == STORAGE_OK);
    assert(storage.capacity == 2);
    assert(storage.max_capacity == 10);
    assert(storage.data != NULL);

    IntStorage_destroy(&storage);

    printf("[typed_storage]: test_init_valid passed.\n");
}

void test_init_invalid_bounds(void)
{
    IntStorage storage;

    StorageResult result = IntStorage_init(&storage, 11, 10);

    assert(result == STORAGE_INVALID_BOUNDS);
    assert(storage.capacity == 0);
    assert(storage.max_capacity == 0);
    assert(storage.data == NULL);

    /*
     * No destroy needed
     */
    printf("[typed_storage]: test_init_invalid_bounds passed.\n");
}
