#include <stddef.h>
#include <stdio.h>

#include "typed_list.h"
#include "test_assert.h"
#include "test_allocator.h"

DECLARE_TYPED_LIST(IntList, int)
DEFINE_TYPED_LIST(IntList, int)

void test_init_valid(void);
void test_init_invalid_bounds(void);
void test_init_alloc_failed(void);
void test_init_zero_capacity(void);
void test_init_invalid_max_capacity(void);
void test_destroy_valid(void);
// void test_clear_valid(void);

static void check_list_invariants(const IntList *list);
static void check_list_zero_state(const IntList *list);

int main(void)
{
    test_init_valid();
    test_init_invalid_bounds();
    test_init_alloc_failed();
    test_init_zero_capacity();
    test_init_invalid_max_capacity();
    test_destroy_valid();
    // test_clear_valid();

    return 0;
}

void test_init_valid(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 2, 10);

    CHECK(result == LIST_OK);
    CHECK(list.len == 0);

    CHECK(list.storage.capacity == 2);
    CHECK(list.storage.max_capacity == 10);
    CHECK(list.storage.data != NULL);

    check_list_invariants(&list);

    IntList_destroy(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_init_valid passed.\n");
}

void test_init_invalid_bounds(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 20, 10);

    CHECK(result == LIST_INVALID_BOUNDS);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_init_invalid_bounds passed.\n");
}

void test_init_alloc_failed(void)
{
    IntList list = {0};

    force_malloc_fail = 1;
    ListResult result = IntList_init(&list, 2, 10);
    force_malloc_fail = 0;

    CHECK(result == LIST_ALLOC_FAILED);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_init_alloc_failed passed.\n");
}

void test_init_zero_capacity(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 0, 10);

    CHECK(result == LIST_OK);
    CHECK(list.len == 0);

    CHECK(list.storage.capacity == 0);
    CHECK(list.storage.max_capacity == 10);
    CHECK(list.storage.data == NULL);

    check_list_invariants(&list);

    IntList_destroy(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_init_zero_capacity passed.\n");
}

void test_init_invalid_max_capacity(void)
{
    IntList list = {0};

    size_t invalid_max = SIZE_MAX / sizeof(int) + 1;

    ListResult result = IntList_init(
        &list, 0, invalid_max
    );

    CHECK(result == LIST_INVALID_BOUNDS);

    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_init_invalid_max_capacity passed.\n");
}

void test_destroy_valid(void)
{
    IntList list = {0};

    /*
     * Destroying zero state.
     */
    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    /*
     * Valid destroy.
     */
    ListResult result = IntList_init(&list, 2, 10);
    CHECK(result == LIST_OK);
    check_list_invariants(&list);

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    /*
     * Idempotent destroy.
     */
    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_destroy_valid passed.\n");
}

// void test_clear_valid(void)
// {
//     IntList list = {0};
// 
//     ListResult result = IntList_init(&list, 2, 10);
//     CHECK(result == LIST_OK);
// 
    
static void check_list_invariants(const IntList *list)
{
    CHECK(list != NULL);

    // Embedded storage invariants
    CHECK(list->storage.capacity <= list->storage.max_capacity);
    CHECK(list->storage.max_capacity <= SIZE_MAX / sizeof(int));
    CHECK(
        (list->storage.data == NULL) ==
        (list->storage.capacity == 0)
    );

    // List-specific invariants
    CHECK(list->len <= list->storage.capacity);
}

static void check_list_zero_state(const IntList *list)
{
    CHECK(list != NULL);

    CHECK(list->len == 0);
    CHECK(list->storage.data == NULL);
    CHECK(list->storage.capacity == 0);
    CHECK(list->storage.max_capacity == 0);
}
