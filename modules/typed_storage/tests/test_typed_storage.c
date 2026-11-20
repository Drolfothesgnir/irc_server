#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

#include "typed_storage.h"
#include "test_assert.h"
#include "test_allocator.h"

/*
 * BUILD:
 *  The tests rely on link-time wrapping of the allocator and on
 *  AddressSanitizer to detect undersized allocations:
 *
 *    gcc -std=c11 -Wall -Wextra -g -fsanitize=address,undefined \
 *        -fno-builtin-malloc -fno-builtin-realloc -fno-builtin-free \
 *        test_typed_storage.c test_allocator.c \
 *        -Wl,--wrap=malloc,--wrap=realloc,--wrap=free \
 *        -o test_typed_storage
 *
 *  -fno-builtin-* is required: without it the compiler may remove the
 *  stores to force_*_fail around malloc/realloc calls at -O2.
 *
 * ALLOCATION COUNTS:
 *  - Exact counts are checked only where the contract promises them
 *    ("No memory is allocated or freed", destroy() releasing the
 *    allocation). alloc_stats_reset() is called right before the
 *    operation under test, so each check_alloc() covers exactly that
 *    operation.
 *
 *  - Growth is not checked by call count: the contract does not say
 *    how many allocator calls growth takes.
 */

DECLARE_TYPED_STORAGE(IntStorage, int)
DEFINE_TYPED_STORAGE(IntStorage, int)

#define INT_STORAGE_SIZE_LIMIT (SIZE_MAX / sizeof(int))

/* Helpers */
static void check_storage_invariants(const IntStorage *storage);
static void check_storage_zero_state(const IntStorage *storage);
static void check_alloc(
    size_t malloc_count,
    size_t realloc_count,
    size_t free_count
);
static void check_no_alloc(void);
static void force_alloc_fail(int fail);
static int slot_value(size_t i);
static void write_slots(IntStorage *storage, size_t from, size_t to);
static void check_slots(const IntStorage *storage, size_t from, size_t to);
static void report_pass(const char *name);

/* init() */
static void test_init_valid(void);
static void test_init_zero_capacity(void);
static void test_init_invalid_bounds(void);
static void test_init_invalid_bounds_size_overflow(void);
static void test_init_size_limit_boundary(void);
static void test_init_zero_max_capacity(void);
static void test_init_alloc_failed(void);
static void test_init_after_destroy(void);

/* ensure_capacity() */
static void test_ensure_capacity_already_sufficient(void);
static void test_ensure_capacity_equal_capacity(void);
static void test_ensure_capacity_exceeds_max(void);
static void test_ensure_capacity_from_zero(void);
static void test_ensure_capacity_preserves_elements(void);
static void test_ensure_capacity_exact_max(void);
static void test_ensure_capacity_clamps_to_max(void);
static void test_ensure_capacity_alloc_failed_preserves_elements(void);
static void test_ensure_capacity_from_zero_alloc_failed(void);

/* destroy() */
static void test_destroy_releases_allocation_once(void);

/* get_unchecked() / get_const_unchecked() */
static void test_get_unchecked_valid(void);
static void test_get_const_unchecked_valid(void);

/* INVARIANT: [0, capacity) is allocated and writable */
static void test_all_slots_writable_after_init(void);
static void test_all_slots_writable_after_growth(void);

int main(void)
{
    test_init_valid();
    test_init_zero_capacity();
    test_init_invalid_bounds();
    test_init_invalid_bounds_size_overflow();
    test_init_size_limit_boundary();
    test_init_zero_max_capacity();
    test_init_alloc_failed();
    test_init_after_destroy();

    test_ensure_capacity_already_sufficient();
    test_ensure_capacity_equal_capacity();
    test_ensure_capacity_exceeds_max();
    test_ensure_capacity_from_zero();
    test_ensure_capacity_preserves_elements();
    test_ensure_capacity_exact_max();
    test_ensure_capacity_clamps_to_max();
    test_ensure_capacity_alloc_failed_preserves_elements();
    test_ensure_capacity_from_zero_alloc_failed();

    test_destroy_releases_allocation_once();

    test_get_unchecked_valid();
    test_get_const_unchecked_valid();

    test_all_slots_writable_after_init();
    test_all_slots_writable_after_growth();

    printf("[typed_storage]: all tests passed.\n");
    return 0;
}

/* ------------------------------------------------------------------ */
/* init()                                                             */
/* ------------------------------------------------------------------ */

static void test_init_valid(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 2, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    CHECK(storage.capacity == 2);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data != NULL);

    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_init_zero_capacity(void)
{
    IntStorage storage = {0};

    alloc_stats_reset();
    StorageResult result = IntStorage_init(&storage, 0, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    CHECK(storage.capacity == 0);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data == NULL);
    check_no_alloc();

    /* Nothing is owned, so destroy() has nothing to release. */
    alloc_stats_reset();
    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);
    check_no_alloc();

    report_pass(__func__);
}

static void test_init_invalid_bounds(void)
{
    IntStorage storage = {0};

    alloc_stats_reset();
    StorageResult result = IntStorage_init(&storage, 11, 10);
    CHECK(result == STORAGE_INVALID_BOUNDS);

    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);
    check_no_alloc();

    /* storage is unchanged (zero state): no destroy() needed. */
    report_pass(__func__);
}

static void test_init_invalid_bounds_size_overflow(void)
{
    IntStorage storage = {0};

    alloc_stats_reset();
    StorageResult result = IntStorage_init(
        &storage,
        0,
        INT_STORAGE_SIZE_LIMIT + 1
    );
    CHECK(result == STORAGE_INVALID_BOUNDS);

    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);
    check_no_alloc();

    report_pass(__func__);
}

/*
 * max_capacity == SIZE_MAX / sizeof(Type) is the largest accepted
 * value. With initial_capacity == 0 nothing is allocated, so this
 * works on any machine.
 */
static void test_init_size_limit_boundary(void)
{
    IntStorage storage = {0};

    alloc_stats_reset();
    StorageResult result = IntStorage_init(
        &storage,
        0,
        INT_STORAGE_SIZE_LIMIT
    );
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    CHECK(storage.capacity == 0);
    CHECK(storage.max_capacity == INT_STORAGE_SIZE_LIMIT);
    CHECK(storage.data == NULL);
    check_no_alloc();

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

/*
 * init(0, 0) succeeds and leaves the storage in zero state, which can
 * never grow.
 */
static void test_init_zero_max_capacity(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 0, 0);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    alloc_stats_reset();
    result = IntStorage_ensure_capacity(&storage, 0);
    CHECK(result == STORAGE_OK);
    check_storage_zero_state(&storage);
    check_no_alloc();

    alloc_stats_reset();
    result = IntStorage_ensure_capacity(&storage, 1);
    CHECK(result == STORAGE_MAX_CAPACITY);
    check_storage_zero_state(&storage);
    check_no_alloc();

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_init_alloc_failed(void)
{
    IntStorage storage = {0};

    force_alloc_fail(1);
    StorageResult result = IntStorage_init(&storage, 2, 10);
    force_alloc_fail(0);

    CHECK(result == STORAGE_ALLOC_FAILED);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_init_after_destroy(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 2, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    result = IntStorage_init(&storage, 5, 20);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    CHECK(storage.capacity == 5);
    CHECK(storage.max_capacity == 20);
    CHECK(storage.data != NULL);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

/* ------------------------------------------------------------------ */
/* ensure_capacity()                                                  */
/* ------------------------------------------------------------------ */

/*
 * NOTE: the contract does not yet promise "no memory is allocated or
 * freed" for required_capacity <= capacity; check_no_alloc() below
 * assumes that clause is added to the STORAGE_OK postcondition.
 */
static void test_ensure_capacity_already_sufficient(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    write_slots(&storage, 0, 5);
    int *original_data = storage.data;

    alloc_stats_reset();
    result = IntStorage_ensure_capacity(&storage, 3);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    CHECK(storage.capacity == 5);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data == original_data);
    check_slots(&storage, 0, 5);
    check_no_alloc();

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_ensure_capacity_equal_capacity(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    write_slots(&storage, 0, 5);
    int *original_data = storage.data;

    alloc_stats_reset();
    result = IntStorage_ensure_capacity(&storage, 5);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    CHECK(storage.capacity == 5);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data == original_data);
    check_slots(&storage, 0, 5);
    check_no_alloc();

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_ensure_capacity_exceeds_max(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    write_slots(&storage, 0, 5);
    int *original_data = storage.data;

    alloc_stats_reset();
    result = IntStorage_ensure_capacity(&storage, 11);
    CHECK(result == STORAGE_MAX_CAPACITY);
    check_storage_invariants(&storage);

    CHECK(storage.capacity == 5);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data == original_data);
    check_slots(&storage, 0, 5);
    check_no_alloc();

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_ensure_capacity_from_zero(void)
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
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data != NULL);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_ensure_capacity_preserves_elements(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 2, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    write_slots(&storage, 0, 2);
    size_t old_cap = storage.capacity;

    result = IntStorage_ensure_capacity(&storage, 5);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    CHECK(storage.capacity >= 5);
    CHECK(storage.capacity >= old_cap);
    CHECK(storage.max_capacity == 10);
    check_slots(&storage, 0, old_cap);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_ensure_capacity_exact_max(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 2, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    write_slots(&storage, 0, 2);

    result = IntStorage_ensure_capacity(&storage, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    /* capacity >= 10 and capacity <= max_capacity == 10. */
    CHECK(storage.capacity == 10);
    CHECK(storage.max_capacity == 10);
    check_slots(&storage, 0, 2);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

/*
 * Doubling 5 would give 10 > max_capacity, so the new capacity must be
 * limited to max_capacity. Only the contract's range is checked.
 */
static void test_ensure_capacity_clamps_to_max(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 7);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    write_slots(&storage, 0, 5);

    result = IntStorage_ensure_capacity(&storage, 6);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    CHECK(storage.capacity >= 6);
    CHECK(storage.capacity <= 7);
    CHECK(storage.max_capacity == 7);
    check_slots(&storage, 0, 5);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_ensure_capacity_alloc_failed_preserves_elements(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 5, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    write_slots(&storage, 0, 5);

    int *old_data = storage.data;
    int *old_data_2 = &storage.data[2];
    int *old_data_4 = &storage.data[4];

    alloc_stats_reset();
    force_alloc_fail(1);
    result = IntStorage_ensure_capacity(&storage, 10);
    force_alloc_fail(0);

    CHECK(result == STORAGE_ALLOC_FAILED);
    check_storage_invariants(&storage);

    CHECK(storage.capacity == 5);
    CHECK(storage.max_capacity == 10);
    CHECK(storage.data == old_data);
    CHECK(&storage.data[2] == old_data_2);
    CHECK(&storage.data[4] == old_data_4);
    check_slots(&storage, 0, 5);
    CHECK(alloc_stats.free_calls == 0);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_ensure_capacity_from_zero_alloc_failed(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 0, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    alloc_stats_reset();
    force_alloc_fail(1);
    result = IntStorage_ensure_capacity(&storage, 5);
    force_alloc_fail(0);

    CHECK(result == STORAGE_ALLOC_FAILED);
    check_storage_invariants(&storage);

    CHECK(storage.data == NULL);
    CHECK(storage.capacity == 0);
    CHECK(storage.max_capacity == 10);
    CHECK(alloc_stats.free_calls == 0);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

/* ------------------------------------------------------------------ */
/* destroy()                                                          */
/* ------------------------------------------------------------------ */

/*
 * The first destroy() releases the owned allocation exactly once.
 * The second destroy() (idempotence) releases nothing.
 */
static void test_destroy_releases_allocation_once(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 2, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    alloc_stats_reset();
    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);
    check_alloc(0, 0, 1);

    alloc_stats_reset();
    IntStorage_destroy(&storage);
    check_storage_invariants(&storage);
    check_storage_zero_state(&storage);
    check_no_alloc();

    report_pass(__func__);
}

/* ------------------------------------------------------------------ */
/* get_unchecked() / get_const_unchecked()                            */
/* ------------------------------------------------------------------ */

static void test_get_unchecked_valid(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 3, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    write_slots(&storage, 0, 3);
    int *old_data = storage.data;

    alloc_stats_reset();
    int *first = IntStorage_get_unchecked(&storage, 0);
    int *last = IntStorage_get_unchecked(&storage, storage.capacity - 1);
    check_no_alloc();

    /* RESULT: &storage->data[index]. */
    CHECK(first == &storage.data[0]);
    CHECK(last == &storage.data[2]);

    /* POST: fields unchanged, no elements modified. */
    check_storage_invariants(&storage);
    CHECK(storage.data == old_data);
    CHECK(storage.capacity == 3);
    CHECK(storage.max_capacity == 10);
    check_slots(&storage, 0, 3);

    /* RESULT: the pointer refers to a writable slot. */
    *first = 42;
    *last = 84;
    CHECK(storage.data[0] == 42);
    CHECK(storage.data[1] == slot_value(1));
    CHECK(storage.data[2] == 84);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

static void test_get_const_unchecked_valid(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 3, 10);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    write_slots(&storage, 0, 3);
    int *old_data = storage.data;

    const IntStorage *const_storage = &storage;

    alloc_stats_reset();
    const int *first = IntStorage_get_const_unchecked(const_storage, 0);
    const int *last = IntStorage_get_const_unchecked(
        const_storage, const_storage->capacity - 1
    );
    check_no_alloc();

    /* RESULT: &storage->data[index]. */
    CHECK(first == &storage.data[0]);
    CHECK(last == &storage.data[2]);
    CHECK(*first == slot_value(0));
    CHECK(*last == slot_value(2));

    /* POST: fields unchanged, no elements modified. */
    check_storage_invariants(&storage);
    CHECK(storage.data == old_data);
    CHECK(storage.capacity == 3);
    CHECK(storage.max_capacity == 10);
    check_slots(&storage, 0, 3);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

/* ------------------------------------------------------------------ */
/* INVARIANT: data points to at least `capacity` writable items.      */
/*                                                                    */
/* Only meaningful under -fsanitize=address (or Valgrind): an         */
/* allocation that is too small is reported as heap-buffer-overflow.  */
/* ------------------------------------------------------------------ */

static void test_all_slots_writable_after_init(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 8, 64);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    alloc_stats_reset();
    write_slots(&storage, 0, storage.capacity);
    check_slots(&storage, 0, storage.capacity);
    check_no_alloc();

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

/*
 * Grows from capacity 0 up to exactly max_capacity. After each step:
 *  - slots in [0, old capacity) still hold their values,
 *  - new slots in [old capacity, capacity) are writable,
 *  - every slot in [0, capacity) reads back correctly.
 */
static void test_all_slots_writable_after_growth(void)
{
    IntStorage storage = {0};

    StorageResult result = IntStorage_init(&storage, 0, 100);
    CHECK(result == STORAGE_OK);
    check_storage_invariants(&storage);

    const size_t required[] = { 1, 2, 5, 9, 33, 70, 100 };
    const size_t steps = sizeof(required) / sizeof(required[0]);

    for (size_t s = 0; s < steps; s++) {
        size_t old_cap = storage.capacity;

        result = IntStorage_ensure_capacity(&storage, required[s]);
        CHECK(result == STORAGE_OK);
        check_storage_invariants(&storage);

        CHECK(storage.capacity >= required[s]);
        CHECK(storage.capacity >= old_cap);
        CHECK(storage.max_capacity == 100);

        check_slots(&storage, 0, old_cap);
        write_slots(&storage, old_cap, storage.capacity);
        check_slots(&storage, 0, storage.capacity);
    }

    CHECK(storage.capacity == storage.max_capacity);

    IntStorage_destroy(&storage);
    check_storage_zero_state(&storage);

    report_pass(__func__);
}

/* ------------------------------------------------------------------ */
/* Helpers                                                            */
/* ------------------------------------------------------------------ */

static void check_storage_invariants(const IntStorage *storage)
{
    CHECK(storage != NULL);
    CHECK(storage->capacity <= storage->max_capacity);
    CHECK(storage->max_capacity <= INT_STORAGE_SIZE_LIMIT);
    CHECK((storage->data == NULL) == (storage->capacity == 0));
}

static void check_storage_zero_state(const IntStorage *storage)
{
    CHECK(storage != NULL);
    CHECK(storage->data == NULL);
    CHECK(storage->capacity == 0);
    CHECK(storage->max_capacity == 0);
}

/*
 * Checks allocator calls since the last alloc_stats_reset().
 * free_count counts non-NULL frees only.
 */
static void check_alloc(
    size_t malloc_count,
    size_t realloc_count,
    size_t free_count
)
{
    CHECK(alloc_stats.malloc_calls == malloc_count);
    CHECK(alloc_stats.realloc_calls == realloc_count);
    CHECK(alloc_stats.free_calls == free_count);
}

/*
 * POST: "No memory is allocated or freed."
 */
static void check_no_alloc(void)
{
    check_alloc(0, 0, 0);
}

/*
 * Makes every allocation fail, whichever function the implementation
 * uses (malloc for a fresh block, realloc for growth, or either one
 * when growing from NULL).
 */
static void force_alloc_fail(int fail)
{
    force_malloc_fail = fail;
    force_realloc_fail = fail;
}

/*
 * Value written to slot i. Different for every slot, so a lost or
 * shifted element is detected, not only a missing one.
 */
static int slot_value(size_t i)
{
    return (int)i * 7 + 3;
}

/*
 * Writes slot_value(i) into every slot in [from, to).
 */
static void write_slots(IntStorage *storage, size_t from, size_t to)
{
    for (size_t i = from; i < to; i++)
        *IntStorage_get_unchecked(storage, i) = slot_value(i);
}

/*
 * Checks that every slot in [from, to) holds slot_value(i).
 */
static void check_slots(const IntStorage *storage, size_t from, size_t to)
{
    for (size_t i = from; i < to; i++)
        CHECK(*IntStorage_get_const_unchecked(storage, i) == slot_value(i));
}

static void report_pass(const char *name)
{
    printf("[typed_storage]: %s passed.\n", name);
}
