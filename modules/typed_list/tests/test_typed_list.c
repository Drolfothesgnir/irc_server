#include <stddef.h>
#include <stdio.h>

#include "typed_list.h"
#include "test_assert.h"
#include "test_allocator.h"

DECLARE_TYPED_LIST(IntList, int)
DEFINE_TYPED_LIST(IntList, int)

void test_init_valid(void);

static void check_list_invariants(const IntList *list);
static void check_list_zero_state(const IntList *list);

int main(void)
{
    test_init_valid();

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
