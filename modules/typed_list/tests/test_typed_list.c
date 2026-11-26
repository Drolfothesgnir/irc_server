#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "typed_list.h"
#include "test_assert.h"
#include "test_allocator.h"

DECLARE_TYPED_LIST(IntList, int)
DEFINE_TYPED_LIST(IntList, int)

#define INT_STORAGE_SIZE_LIMIT (SIZE_MAX / sizeof(int))

/* The size-limit test needs SIZE_MAX / sizeof(int) + 1 not to wrap
 * around to 0, which requires sizeof(int) > 1. A false condition
 * makes the array size -1, which is a compile error. */
typedef char assert_int_wider_than_char[(sizeof(int) > 1) ? 1 : -1];

typedef struct {
    size_t len;
    size_t capacity;
    size_t max_capacity;
    int *data;                 /* Borrowed address; never freed by a snapshot. */
} ListSnapshot;

static void check_list_invariants(const IntList *list);
static void check_list_zero_state(const IntList *list);
static void check_two_items(const IntList *list);
static void init_list_with_two_items(
    IntList *list,
    size_t capacity,
    size_t max_capacity
);
static void destroy_list_and_check(IntList *list);
static ListSnapshot snapshot_list(const IntList *list);
static void check_list_unchanged(const IntList *list, ListSnapshot old);
static void report_pass(const char *name);

/* INIT */
static void test_init_valid(void);
static void test_init_invalid_bounds(void);
static void test_init_alloc_failed(void);
static void test_init_zero_capacity(void);
static void test_init_invalid_max_capacity(void);
static void test_init_zero_max_cap_valid(void);
static void test_init_after_destroy(void);
static void test_init_retry_after_alloc_fail(void);
/* INIT END */

/* DESTROY */
static void test_destroy_non_empty(void);
static void test_destroy_zero_state_list(void);
static void test_destroy_idempotent(void);
static void test_destroy_zero_cap(void);
static void test_destroy_after_growth(void);
/* DESTROY END */

/* ENSURE AVAILABLE */
static void test_ensure_available_enough_capacity(void);
static void test_ensure_available_from_zero_valid(void);
static void test_ensure_available_resize_valid(void);
static void test_ensure_available_huge_additional(void);
static void test_ensure_available_one_past_max(void);
static void test_ensure_available_alloc_failed(void);
static void test_ensure_available_zero_additional(void);
static void test_ensure_available_from_zero_alloc_failed(void);
static void test_ensure_available_exact_max_capacity(void);
static void test_ensure_available_retry_after_alloc_fail(void);
/* ENSURE AVAILABLE END */

/* PUSH UNCHECKED */
static void test_push_unchecked_valid(void);
static void test_push_unchecked_preserves_elements(void);
static void test_push_unchecked_max_cap_item(void);
static void test_push_unchecked_after_ensure_available(void);
/* PUSH UNCHECKED END */

/* GET UNCHECKED */
static void test_get_unchecked_valid(void);
static void test_get_const_unchecked_valid(void);
/* GET UNCHECKED END */

/* CLEAR */
static void test_clear_no_op(void);
static void test_clear_preserves_elements(void);
/* CLEAR END */

int main(void)
{
    test_init_valid();
    test_init_invalid_bounds();
    test_init_alloc_failed();
    test_init_zero_capacity();
    test_init_invalid_max_capacity();
    test_init_zero_max_cap_valid();
    test_init_after_destroy();
    test_init_retry_after_alloc_fail();

    test_destroy_non_empty();
    test_destroy_zero_state_list();
    test_destroy_idempotent();
    test_destroy_zero_cap();
    test_destroy_after_growth();

    test_ensure_available_enough_capacity();
    test_ensure_available_from_zero_valid();
    test_ensure_available_resize_valid();
    test_ensure_available_huge_additional();
    test_ensure_available_one_past_max();
    test_ensure_available_alloc_failed();
    test_ensure_available_zero_additional();
    test_ensure_available_from_zero_alloc_failed();
    test_ensure_available_exact_max_capacity();
    test_ensure_available_retry_after_alloc_fail();

    test_push_unchecked_valid();
    test_push_unchecked_preserves_elements();
    test_push_unchecked_max_cap_item();
    test_push_unchecked_after_ensure_available();

    test_get_unchecked_valid();
    test_get_const_unchecked_valid();
    test_clear_no_op();
    test_clear_preserves_elements();

    return 0;
}

/* INIT */
static void test_init_valid(void)
{
    IntList list = {0};

    alloc_stats_reset();
    ListResult result = IntList_init(&list, 2, 10);

    CHECK(result == LIST_OK);
    CHECK(list.len == 0);
    CHECK(list.storage.capacity == 2);
    CHECK(list.storage.max_capacity == 10);
    CHECK(list.storage.data != NULL);
    check_list_invariants(&list);

    destroy_list_and_check(&list);
    report_pass(__func__);
}

static void test_init_invalid_bounds(void)
{
    IntList list = {0};

    alloc_stats_reset();
    ListResult result = IntList_init(&list, 20, 10);

    CHECK(result == LIST_INVALID_BOUNDS);
    check_list_invariants(&list);
    check_list_zero_state(&list);
    check_no_alloc();

    report_pass(__func__);
}

static void test_init_alloc_failed(void)
{
    IntList list = {0};

    alloc_stats_reset();

    force_alloc_fail(1);
    ListResult result = IntList_init(&list, 2, 10);
    force_alloc_fail(0);

    CHECK(result == LIST_ALLOC_FAILED);
    CHECK(alloc_stats.free_calls == 0);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    report_pass(__func__);
}

static void test_init_zero_capacity(void)
{
    IntList list = {0};

    alloc_stats_reset();

    ListResult result = IntList_init(&list, 0, 10);

    CHECK(result == LIST_OK);
    CHECK(list.len == 0);
    CHECK(list.storage.capacity == 0);
    CHECK(list.storage.max_capacity == 10);
    CHECK(list.storage.data == NULL);
    check_list_invariants(&list);

    destroy_list_and_check(&list);

    check_no_alloc();

    report_pass(__func__);
}

static void test_init_invalid_max_capacity(void)
{
    IntList list = {0};

    alloc_stats_reset();

    size_t invalid_max = INT_STORAGE_SIZE_LIMIT + 1;
    ListResult result = IntList_init(&list, 0, invalid_max);

    CHECK(result == LIST_INVALID_BOUNDS);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    check_no_alloc();

    report_pass(__func__);
}

static void test_init_zero_max_cap_valid(void)
{
    IntList list = {0};

    alloc_stats_reset();

    ListResult result = IntList_init(&list, 0, 0);

    CHECK(result == LIST_OK);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    check_no_alloc();

    report_pass(__func__);
}
    
static void test_init_after_destroy(void)
{
    IntList list = {0};

    init_list_with_two_items(&list, 3, 10);

    /* destroy() releases the block exactly once and resets len. */
    alloc_stats_reset();
    IntList_destroy(&list);
    check_alloc(0, 0, 1);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    /* The list is reusable: init() succeeds again. */
    ListResult result = IntList_init(&list, 2, 10);
    CHECK(result == LIST_OK);
    check_list_invariants(&list);
    CHECK(list.len == 0);
    CHECK(list.storage.capacity == 2);
    CHECK(list.storage.max_capacity == 10);
    CHECK(list.storage.data != NULL);

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_init_retry_after_alloc_fail(void)
{
    IntList list = {0};

    alloc_stats_reset();

    force_alloc_fail(1);
    ListResult result = IntList_init(&list, 2, 10);
    force_alloc_fail(0);

    CHECK(result == LIST_ALLOC_FAILED);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    result = IntList_init(&list, 2, 10);
    CHECK(result == LIST_OK);
    check_list_invariants(&list);
    CHECK(list.len == 0);
    CHECK(list.storage.data != NULL);
    CHECK(list.storage.capacity == 2);
    CHECK(list.storage.max_capacity == 10);
    check_alloc(2, 0, 0);

    destroy_list_and_check(&list);
    
    report_pass(__func__);
}
    
/* INIT END */

/* DESTROY */
static void test_destroy_non_empty(void)
{
    IntList list = {0};
 
    init_list_with_two_items(&list, 2, 10);

    alloc_stats_reset();

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);
    check_alloc(0, 0, 1);

    report_pass(__func__);
}

static void test_destroy_zero_state_list(void)
{
    IntList list = {0};

    alloc_stats_reset();
    IntList_destroy(&list);

    check_list_invariants(&list);
    check_list_zero_state(&list);
    check_no_alloc();

    report_pass(__func__);
}

static void test_destroy_idempotent(void)
{
    IntList list = {0};
 
    init_list_with_two_items(&list, 2, 10);

    alloc_stats_reset();

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);
    check_alloc(0, 0, 1);

    alloc_stats_reset();

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);
    check_no_alloc();

    report_pass(__func__);
}
    
static void test_destroy_zero_cap(void)
{
    IntList list = {0};

    ListResult result = IntList_init(&list, 0, 10);
    CHECK(result == LIST_OK);
    CHECK(list.storage.data == NULL);
    CHECK(list.storage.max_capacity == 10);

    alloc_stats_reset();

    IntList_destroy(&list);
    check_list_invariants(&list);
    check_list_zero_state(&list);
    check_no_alloc();

    report_pass(__func__);
}

static void test_destroy_after_growth(void)
{
    IntList list = {0};

    init_list_with_two_items(&list, 2, 10);

    alloc_stats_reset();
    ListResult result = IntList_ensure_available(&list, 8);
    CHECK(result == LIST_OK);
    CHECK(list.storage.capacity == 10);
    
    alloc_stats_reset();
    IntList_destroy(&list);
    check_alloc(0, 0, 1);
    check_list_invariants(&list);
    check_list_zero_state(&list);

    report_pass(__func__);
}
/* DESTROY END */

/* ENSURE AVAILABLE */
static void test_ensure_available_enough_capacity(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 5, 10);
    ListSnapshot old = snapshot_list(&list);

    alloc_stats_reset();
    ListResult result = IntList_ensure_available(&list, 3);

    CHECK(result == LIST_OK);
    check_list_invariants(&list);
    check_list_unchanged(&list, old);
    CHECK(list.storage.capacity - list.len >= 3);
    check_two_items(&list);
    check_no_alloc();

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_ensure_available_from_zero_valid(void)
{
    IntList list = {0};
    ListResult result = IntList_init(&list, 0, 10);
    CHECK(result == LIST_OK);

    alloc_stats_reset();
    result = IntList_ensure_available(&list, 5);

    CHECK(result == LIST_OK);
    check_list_invariants(&list);
    CHECK(list.len == 0);
    CHECK(list.storage.capacity - list.len >= 5);
    CHECK(list.storage.max_capacity == 10);
    CHECK(list.storage.data != NULL);
    // Not using check_alloc because it checks
    // specific system calls while the contract doesn't
    // specify the method which the function uses to
    // maintain allocation/growth.

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_ensure_available_resize_valid(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 5, 20);

    /* Save metadata, not old pointers: a successful realloc invalidates them. */
    size_t old_len = list.len;
    size_t old_cap = list.storage.capacity;
    size_t old_max_cap = list.storage.max_capacity;

    alloc_stats_reset();
    ListResult result = IntList_ensure_available(&list, 10);

    CHECK(result == LIST_OK);
    check_list_invariants(&list);
    CHECK(list.len == old_len);
    CHECK(list.storage.capacity > old_cap);
    CHECK(list.storage.capacity - list.len >= 10);
    CHECK(list.storage.max_capacity == old_max_cap);
    CHECK(list.storage.data != NULL);
    check_two_items(&list);

    destroy_list_and_check(&list);

    report_pass(__func__);
}

/*
 * additional is so large that len + additional overflows size_t.
 * The list must report LIST_MAX_CAPACITY and change nothing.
 */
static void test_ensure_available_huge_additional(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 2, 10);
    ListSnapshot old = snapshot_list(&list);

    alloc_stats_reset();
    ListResult result = IntList_ensure_available(&list, SIZE_MAX);

    CHECK(result == LIST_MAX_CAPACITY);
    check_list_invariants(&list);
    check_list_unchanged(&list, old);
    check_two_items(&list);
    check_no_alloc();

    alloc_stats_reset();
    result = IntList_ensure_available(&list, SIZE_MAX - 1);

    CHECK(result == LIST_MAX_CAPACITY);
    check_list_unchanged(&list, old);
    check_no_alloc();

    destroy_list_and_check(&list);

    report_pass(__func__);
}

/*
 * max_capacity - len + 1 is the smallest request that must fail.
 * Together with test_ensure_available_exact_max_capacity (which asks
 * for max_capacity - len and must succeed) this pins the boundary.
 */
static void test_ensure_available_one_past_max(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 2, 10);
    ListSnapshot old = snapshot_list(&list);

    alloc_stats_reset();
    ListResult result = IntList_ensure_available(&list, 9);

    CHECK(result == LIST_MAX_CAPACITY);
    check_list_invariants(&list);
    check_list_unchanged(&list, old);
    check_two_items(&list);
    check_no_alloc();

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_ensure_available_alloc_failed(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 2, 10);
    ListSnapshot old = snapshot_list(&list);

    alloc_stats_reset();
    force_alloc_fail(1);
    ListResult result = IntList_ensure_available(&list, 8);
    force_alloc_fail(0);

    CHECK(result == LIST_ALLOC_FAILED);
    check_list_invariants(&list);
    check_list_unchanged(&list, old);
    check_two_items(&list);
    CHECK(alloc_stats.free_calls == 0);

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_ensure_available_zero_additional(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 2, 10);
    ListSnapshot old = snapshot_list(&list);

    alloc_stats_reset();
    ListResult result = IntList_ensure_available(&list, 0);

    CHECK(result == LIST_OK);
    check_list_invariants(&list);
    check_list_unchanged(&list, old);
    check_two_items(&list);
    check_no_alloc();

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_ensure_available_from_zero_alloc_failed(void)
{
    IntList list = {0};
    ListResult result = IntList_init(&list, 0, 10);
    CHECK(result == LIST_OK);
    check_list_invariants(&list);

    ListSnapshot old = snapshot_list(&list);
    CHECK(list.storage.data == NULL);
    CHECK(list.storage.capacity == 0);
    CHECK(list.storage.max_capacity == 10);

    alloc_stats_reset();
    force_alloc_fail(1);
    result = IntList_ensure_available(&list, 5);
    force_alloc_fail(0);

    CHECK(result == LIST_ALLOC_FAILED);
    check_list_invariants(&list);
    check_list_unchanged(&list, old);
    CHECK(alloc_stats.free_calls == 0);

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_ensure_available_exact_max_capacity(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 2, 10);
    
    alloc_stats_reset();
    ListResult result = IntList_ensure_available(&list, 8);
    
    CHECK(result == LIST_OK);
    check_list_invariants(&list);
    CHECK(list.storage.capacity == 10);
    CHECK(list.storage.max_capacity == 10);
    check_two_items(&list);
    CHECK(alloc_stats.free_calls == 0);

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_ensure_available_retry_after_alloc_fail(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 2, 10);
    ListSnapshot old = snapshot_list(&list);
    
    alloc_stats_reset();
    force_alloc_fail(1);
    ListResult result = IntList_ensure_available(&list, 5);
    force_alloc_fail(0);

    CHECK(result == LIST_ALLOC_FAILED);
    check_list_invariants(&list);
    check_list_unchanged(&list, old);
    check_two_items(&list);
    CHECK(alloc_stats.free_calls == 0);

    alloc_stats_reset();
    result = IntList_ensure_available(&list, 5);
    
    CHECK(result == LIST_OK);
    check_list_invariants(&list);
    check_two_items(&list);
    CHECK(list.len == old.len);
    CHECK(list.storage.data != NULL);
    CHECK(list.storage.capacity > old.capacity);
    CHECK(list.storage.max_capacity == old.max_capacity);
    CHECK(alloc_stats.free_calls == 0);

    destroy_list_and_check(&list);

    report_pass(__func__);
}
/* ENSURE AVAILABLE END */
    
/* PUSH UNCHECKED */
static void test_push_unchecked_valid(void)
{
    IntList list = {0};
    
    ListResult result = IntList_init(&list, 2, 10);
    CHECK(result == LIST_OK);

    int *old_data = list.storage.data;
    size_t old_cap = list.storage.capacity;
    size_t old_max_cap = list.storage.max_capacity;
    size_t old_len = list.len;
    alloc_stats_reset();
    IntList_push_unchecked(&list, 42);

    check_list_invariants(&list);
    CHECK(list.len == old_len + 1);
    CHECK(list.storage.data[old_len] == 42);
    CHECK(list.storage.data == old_data);
    CHECK(list.storage.capacity == old_cap);
    CHECK(list.storage.max_capacity == old_max_cap);
    check_no_alloc();

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_push_unchecked_preserves_elements(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 3, 10);

    ListSnapshot old = snapshot_list(&list);

    alloc_stats_reset();
    IntList_push_unchecked(&list, 42);

    check_list_invariants(&list);

    CHECK(list.len == old.len + 1);
    CHECK(list.storage.data[old.len] == 42);

    CHECK(list.storage.data[0] == 0);
    CHECK(list.storage.data[1] == 1);

    CHECK(list.storage.data == old.data);
    CHECK(list.storage.capacity == old.capacity);
    CHECK(list.storage.max_capacity == old.max_capacity);
    check_no_alloc();

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_push_unchecked_max_cap_item(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 3, 3);

    ListSnapshot old = snapshot_list(&list);

    alloc_stats_reset();
    IntList_push_unchecked(&list, 42);

    check_list_invariants(&list);
    CHECK(list.len == old.len + 1);
    CHECK(list.storage.data[old.len] == 42);

    CHECK(list.storage.data[0] == 0);
    CHECK(list.storage.data[1] == 1);

    CHECK(list.storage.data == old.data);
    CHECK(list.storage.capacity == old.capacity);
    CHECK(list.storage.max_capacity == old.max_capacity);
    check_no_alloc();

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_push_unchecked_after_ensure_available(void)
{
    IntList list = {0};
    ListResult result = IntList_init(&list, 0, 10);
    CHECK(result == LIST_OK);

    result = IntList_ensure_available(&list, 5);
    CHECK(result == LIST_OK);

    alloc_stats_reset();
    for (int i = 0; i < 5; i++)
        IntList_push_unchecked(&list, i * 10);
    check_no_alloc();

    check_list_invariants(&list);
    CHECK(list.len == 5);
    for (size_t i = 0; i < 5; i++)
        CHECK(*IntList_get_const_unchecked(&list, i) == (int)i * 10);

    destroy_list_and_check(&list);

    report_pass(__func__);
}
/* PUSH UNCHECKED END */

/* GET UNCHECKED */
static void test_get_unchecked_valid(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 2, 10);

    ListSnapshot old = snapshot_list(&list);

    alloc_stats_reset();

    int *first = IntList_get_unchecked(&list, 0);
    int *last = IntList_get_unchecked(&list, 1);

    CHECK(first == &list.storage.data[0]);
    CHECK(last == &list.storage.data[1]);

    CHECK(*first == 0);
    CHECK(*last == 1);

    check_list_invariants(&list);
    check_list_unchanged(&list, old);
    check_two_items(&list);
    check_no_alloc();

    // Verify writable access.
    *last = 42;

    CHECK(list.storage.data[1] == 42);
    CHECK(list.storage.data[0] == 0);
    CHECK(list.len == old.len);

    destroy_list_and_check(&list);

    report_pass(__func__);
}
/* GET UNCHECKED END */

/* GET CONST UNCHECKED */
static void test_get_const_unchecked_valid(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 2, 10);

    ListSnapshot old = snapshot_list(&list);

    const IntList *const_list = &list;

    alloc_stats_reset();

    // Check the function's const-correct signature.
    const int *(*getter)(const IntList *, size_t) =
        IntList_get_const_unchecked;

    const int *first = getter(const_list, 0);
    const int *last = getter(const_list, 1);

    CHECK(first == &list.storage.data[0]);
    CHECK(last == &list.storage.data[1]);

    CHECK(*first == 0);
    CHECK(*last == 1);

    check_list_invariants(&list);
    check_list_unchanged(&list, old);
    check_two_items(&list);
    check_no_alloc();

    destroy_list_and_check(&list);

    report_pass(__func__);
}
/* GET CONST UNCHECKED END */

/* CLEAR */
static void test_clear_no_op(void)
{
    IntList list = {0};

    alloc_stats_reset();
    IntList_clear(&list);
    check_list_zero_state(&list);
    check_no_alloc();

    ListResult result = IntList_init(&list, 0, 10);
    CHECK(result == LIST_OK);

    ListSnapshot old = snapshot_list(&list);
    
    alloc_stats_reset();
    IntList_clear(&list);
    check_list_unchanged(&list, old);
    check_no_alloc();

    destroy_list_and_check(&list);

    report_pass(__func__);
}

static void test_clear_preserves_elements(void)
{
    IntList list = {0};
    init_list_with_two_items(&list, 2, 10);

    int *old_data = list.storage.data;
    int first = list.storage.data[0];
    int second = list.storage.data[1];

    alloc_stats_reset();
    IntList_clear(&list);

    check_list_invariants(&list);
    check_no_alloc();

    CHECK(list.len == 0);
    CHECK(list.storage.data == old_data);
    CHECK(list.storage.capacity == 2);
    CHECK(list.storage.max_capacity == 10);
    CHECK(list.storage.data[0] == first);
    CHECK(list.storage.data[1] == second);

    IntList_push_unchecked(&list, 42);

    check_list_invariants(&list);

    CHECK(list.len == 1);
    CHECK(list.storage.data[0] == 42);
    CHECK(list.storage.data[1] == second);

    destroy_list_and_check(&list);

    report_pass(__func__);
}
/* CLEAR END */
    
static void check_list_invariants(const IntList *list)
{
    CHECK(list != NULL);
    CHECK(list->storage.capacity <= list->storage.max_capacity);
    CHECK(list->storage.max_capacity <= SIZE_MAX / sizeof(int));
    CHECK(
        (list->storage.data == NULL) ==
        (list->storage.capacity == 0)
    );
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

static void check_two_items(const IntList *list)
{
    CHECK(list != NULL);
    CHECK(list->len == 2);
    CHECK(list->storage.data[0] == 0);
    CHECK(list->storage.data[1] == 1);
}

static void init_list_with_two_items(
    IntList *list, size_t capacity, size_t max_capacity
)
{
    CHECK(list != NULL);
    CHECK(capacity >= 2);
    check_list_zero_state(list);

    ListResult result = IntList_init(list, capacity, max_capacity);
    CHECK(result == LIST_OK);

    /* Build a valid fixture without depending on push_unchecked(). */
    list->storage.data[0] = 0;
    list->storage.data[1] = 1;
    list->len = 2;

    check_list_invariants(list);
    check_two_items(list);
}

static void destroy_list_and_check(IntList *list)
{
    IntList_destroy(list);
    check_list_invariants(list);
    check_list_zero_state(list);
}

static ListSnapshot snapshot_list(const IntList *list)
{
    CHECK(list != NULL);

    ListSnapshot snapshot = {
        .len = list->len,
        .capacity = list->storage.capacity,
        .max_capacity = list->storage.max_capacity,
        .data = list->storage.data
    };
    return snapshot;
}

static void check_list_unchanged(const IntList *list, ListSnapshot old)
{
    CHECK(list != NULL);
    CHECK(list->len == old.len);
    CHECK(list->storage.capacity == old.capacity);
    CHECK(list->storage.max_capacity == old.max_capacity);
    CHECK(list->storage.data == old.data);
}

static void report_pass(const char *name)
{
    printf("[typed_list]: %s passed.\n", name);
}
