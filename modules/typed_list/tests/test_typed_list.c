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
void test_ensure_available_enough_capacity(void);
void test_ensure_available_from_zero_valid(void);
void test_ensure_available_resize_valid(void);
void test_ensure_available_max_capacity(void);
void test_ensure_available_alloc_failed(void);
void test_ensure_available_zero_additional(void);
void test_ensure_available_from_zero_alloc_failed(void);
void test_ensure_available_exact_max_cap(void);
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
    test_ensure_available_enough_capacity();
    test_ensure_available_from_zero_valid();
    test_ensure_available_resize_valid();
    test_ensure_available_max_capacity();
    test_ensure_available_alloc_failed();
    test_ensure_available_zero_additional();
    test_ensure_available_from_zero_alloc_failed();
    test_ensure_available_exact_max_cap();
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

    IntList_push_unchecked(&list, 42);
    IntList_push_unchecked(&list, 84);

    CHECK(list.len == 2);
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

void test_ensure_available_enough_capacity(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 5, 10);
    CHECK(result == LIST_OK);

    IntList_push_unchecked(&list, 0);
    IntList_push_unchecked(&list, 1);

    int *old_data = list.storage.data;
    size_t old_len = list.len;
    size_t old_cap = list.storage.capacity;
    size_t old_max_cap = list.storage.max_capacity;

    result = IntList_ensure_available(&list, 3);
    CHECK(result == LIST_OK);
    check_list_invariants(&list);

    CHECK(list.len == old_len);
    CHECK(list.storage.data == old_data);
    CHECK(list.storage.capacity - list.len >= 3);
    CHECK(list.storage.data[0] == 0);
    CHECK(list.storage.data[1] == 1);
    CHECK(list.storage.capacity == old_cap);
    CHECK(list.storage.max_capacity == old_max_cap);

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_ensure_available_enough_capacity passed.\n");
}

void test_ensure_available_from_zero_valid(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 0, 10);
    CHECK(result == LIST_OK);

    result = IntList_ensure_available(&list, 5);
    CHECK(result == LIST_OK);
    check_list_invariants(&list);

    CHECK(list.len == 0);
    CHECK(list.storage.capacity - list.len >= 5);
    CHECK(list.storage.capacity <= list.storage.max_capacity);
    CHECK(list.storage.data != NULL);
    CHECK(list.storage.max_capacity == 10);

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_ensure_available_from_zero_valid passed.\n");
}

void test_ensure_available_resize_valid(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 5, 20);
    CHECK(result == LIST_OK);

    IntList_push_unchecked(&list, 0);
    IntList_push_unchecked(&list, 1);

    size_t old_len = list.len;
    size_t old_cap = list.storage.capacity;
    size_t old_max_cap = list.storage.max_capacity;

    result = IntList_ensure_available(&list, 10);
    CHECK(result == LIST_OK);
    check_list_invariants(&list);

    CHECK(list.len == old_len);
    CHECK(list.storage.capacity > old_cap);
    CHECK(list.storage.capacity - list.len >= 10);
    CHECK(list.storage.capacity <= list.storage.max_capacity);
    CHECK(list.storage.max_capacity == old_max_cap);
    CHECK(list.storage.data != NULL);
    CHECK(list.storage.data[0] == 0);
    CHECK(list.storage.data[1] == 1);

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_ensure_available_resize_valid passed.\n");
}

void test_ensure_available_max_capacity(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 2, 10);
    CHECK(result == LIST_OK);

    IntList_push_unchecked(&list, 0);
    IntList_push_unchecked(&list, 1);

    int *old_data = list.storage.data;
    size_t old_len = list.len;
    size_t old_cap = list.storage.capacity;
    size_t old_max_cap = list.storage.max_capacity;
    
    result = IntList_ensure_available(&list, 10);
    CHECK(result == LIST_MAX_CAPACITY);
    check_list_invariants(&list);
    
    CHECK(list.len == old_len);
    CHECK(list.storage.capacity == old_cap);
    CHECK(list.storage.capacity <= list.storage.max_capacity);
    CHECK(list.storage.max_capacity == old_max_cap);
    CHECK(list.storage.data == old_data);
    CHECK(list.storage.data[0] == 0);
    CHECK(list.storage.data[1] == 1);

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_ensure_available_max_capacity passed.\n");
}

void test_ensure_available_alloc_failed(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 2, 10);
    CHECK(result == LIST_OK);

    IntList_push_unchecked(&list, 0);
    IntList_push_unchecked(&list, 1);

    size_t old_len = list.len;
    size_t old_cap = list.storage.capacity;
    size_t old_max_cap = list.storage.max_capacity;
    int *old_data = list.storage.data;
    
    force_realloc_fail = 1;
    result = IntList_ensure_available(&list, 8);
    force_realloc_fail = 0;

    CHECK(result == LIST_ALLOC_FAILED);
    check_list_invariants(&list);
    
    CHECK(list.len == old_len);
    CHECK(list.storage.capacity == old_cap);
    CHECK(list.storage.capacity <= list.storage.max_capacity);
    CHECK(list.storage.max_capacity == old_max_cap);
    CHECK(list.storage.data == old_data);
    CHECK(list.storage.data[0] == 0);
    CHECK(list.storage.data[1] == 1);

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_ensure_available_alloc_failed passed.\n");
}

void test_ensure_available_zero_additional(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 2, 10);
    CHECK(result == LIST_OK);

    IntList_push_unchecked(&list, 0);
    IntList_push_unchecked(&list, 1);

    int *old_data = list.storage.data;
    size_t old_len = list.len;
    size_t old_cap = list.storage.capacity;
    size_t old_max_cap = list.storage.max_capacity;

    result = IntList_ensure_available(&list, 0);

    CHECK(result == LIST_OK);
    check_list_invariants(&list);
    
    CHECK(list.len == old_len);
    CHECK(list.storage.capacity == old_cap);
    CHECK(list.storage.capacity <= list.storage.max_capacity);
    CHECK(list.storage.max_capacity == old_max_cap);
    CHECK(list.storage.data == old_data);
    CHECK(list.storage.data[0] == 0);
    CHECK(list.storage.data[1] == 1);

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: test_ensure_available_zero_additional passed.\n");
}

void test_ensure_available_from_zero_alloc_failed(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 0, 10);
    CHECK(result == LIST_OK);
    check_list_invariants(&list);

    CHECK(list.len == 0);
    CHECK(list.storage.capacity == 0);
    CHECK(list.storage.max_capacity == 10);
    CHECK(list.storage.data == NULL);

    force_realloc_fail = 1;
    result = IntList_ensure_available(&list, 5);
    force_realloc_fail = 0;

    CHECK(result == LIST_ALLOC_FAILED);
    check_list_invariants(&list);

    CHECK(list.len == 0);
    CHECK(list.storage.capacity == 0);
    CHECK(list.storage.max_capacity == 10);
    CHECK(list.storage.data == NULL);

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    printf(
        "[typed_list]: "
        "test_ensure_available_from_zero_alloc_failed passed.\n"
    );
}

void test_ensure_available_exact_max_cap(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 2, 10);
    CHECK(result == LIST_OK);
    
    IntList_push_unchecked(&list, 42);
    IntList_push_unchecked(&list, 84);
    
    result = IntList_ensure_available(&list, 8);
    
    CHECK(result == LIST_OK);
    CHECK(list.len == 2);
    CHECK(list.storage.capacity == 10);
    CHECK(list.storage.max_capacity == 10);
    CHECK(list.storage.data[0] == 42);
    CHECK(list.storage.data[1] == 84);
    
    check_list_invariants(&list);
    
    IntList_destroy(&list);
    check_list_zero_state(&list);

    printf("[typed_list]: ");
    printf("test_ensure_available_exact_max_cap passed.\n");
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
