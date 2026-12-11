#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

#include "io_queue.h"
#include "test_assert.h"
#include "test_allocator.h"

#define FIRST_JOB 100

typedef struct {
    size_t capacity;
    size_t max_capacity;
    size_t head;
    size_t len;
    IOJob *data;
} QueueSnapshot;

static void check_queue_invariants(const IOQueue *queue);
static void destroy_and_check(IOQueue *queue);
static void check_zero_state(const IOQueue *queue);
static QueueSnapshot queue_snapshot_save(const IOQueue *queue);
static void check_unchanged(
    const IOQueue *queue,
    QueueSnapshot snapshot
);
static void make(
    IOQueue *queue,
    size_t head,
    size_t len,
    size_t cap,
    size_t max_cap
);
static void check_fifo_and_drain(IOQueue *queue);
static void report_pass(const char *name);

/* INIT */
static void test_init_valid(void);
static void test_init_zero_capacity(void);
static void test_init_zero_max_cap(void);
static void test_init_max_possible_cap(void);
static void test_init_exact_max_cap(void);
static void test_init_invalid_bounds(void);
static void test_init_max_cap_too_big(void);
static void test_init_alloc_failed(void);
static void test_init_after_fail(void);
/* INIT END */

/* DESTROY */
static void test_destroy_valid(void);
static void test_destroy_zero_state(void);
static void test_destroy_idempotent(void);
static void test_destroy_zero_cap(void);
static void test_init_after_destroy_with_moved_head(void);
/* DESTROY END */

/* ENSURE AVAILABLE */
static void test_ensure_available_no_growth_needed(void);
static void test_ensure_available_no_growth_needed_wrapped(void);
static void test_ensure_available_zero_additional(void);
static void test_ensure_available_growth_unwrapped(void);
static void test_ensure_available_growth_unwrapped_head_in_last_slot(void);
static void test_ensure_available_growth_unwrapped_job_in_last_slot(void);
static void test_ensure_available_growth_wrapped(void);
static void test_ensure_available_growth_wrapped_full_queue(void);
static void test_ensure_available_growth_wrapped_overlapping_move(void);
static void test_ensure_available_growth_wrapped_more_than_requested(void);
static void test_ensure_available_growth_from_zero(void);
static void test_ensure_available_huge_additional(void);
static void test_ensure_available_one_past_max(void);
static void test_ensure_available_alloc_failed_wrapped(void);
/* ENSURE AVAILABLE END */

/* PUSH BACK UNCHECKED */
static void test_push_back_unchecked_unwrapped(void);
static void test_push_back_unchecked_wrapped(void);
static void test_push_back_unchecked_unwrapped_to_wrapped(void);
static void test_push_back_unchecked_after_growth(void);
static void test_push_back_unchecked_unwrapped_head_not_zero(void);
static void test_push_back_unchecked_empty_head_not_zero(void);
static void test_push_back_unchecked_fills_last_slot(void);
/* PUSH BACK UNCHECKED END */

/* POP FRONT UNCHECKED */
static void test_pop_front_unchecked_wrapped_to_unwrapped(void);
static void test_pop_front_unchecked_unwrapped(void);
static void test_pop_front_unchecked_last_job(void);
static void test_pop_front_unchecked_after_growth(void);
/* POP FRONT UNCHECKED END */

/* LEN */
static void test_len_zero_state(void);
static void test_len_full_wrapped(void);
static void test_len_follows_push_and_pop(void);
/* LEN END */

/* MIXED */
static void test_mixed_operations(void);

int main(void)
{
    test_init_valid();
    test_init_zero_capacity();
    test_init_zero_max_cap();
    test_init_max_possible_cap();
    test_init_exact_max_cap();
    test_init_invalid_bounds();
    test_init_max_cap_too_big();
    test_init_alloc_failed();
    test_init_after_fail();

    test_destroy_valid();
    test_destroy_zero_state();
    test_destroy_idempotent();
    test_destroy_zero_cap();
    test_init_after_destroy_with_moved_head();

    test_ensure_available_no_growth_needed();
    test_ensure_available_no_growth_needed_wrapped();
    test_ensure_available_zero_additional();
    test_ensure_available_growth_unwrapped();
    test_ensure_available_growth_unwrapped_head_in_last_slot();
    test_ensure_available_growth_unwrapped_job_in_last_slot();
    test_ensure_available_growth_wrapped();
    test_ensure_available_growth_wrapped_full_queue();
    test_ensure_available_growth_wrapped_overlapping_move();
    test_ensure_available_growth_wrapped_more_than_requested();
    test_ensure_available_growth_from_zero();
    test_ensure_available_huge_additional();
    test_ensure_available_one_past_max();
    test_ensure_available_alloc_failed_wrapped();

    test_push_back_unchecked_unwrapped();
    test_push_back_unchecked_wrapped();
    test_push_back_unchecked_unwrapped_to_wrapped();
    test_push_back_unchecked_after_growth();
    test_push_back_unchecked_unwrapped_head_not_zero();
    test_push_back_unchecked_empty_head_not_zero();
    test_push_back_unchecked_fills_last_slot();

    test_pop_front_unchecked_wrapped_to_unwrapped();
    test_pop_front_unchecked_unwrapped();
    test_pop_front_unchecked_last_job();
    test_pop_front_unchecked_after_growth();

    test_len_zero_state();
    test_len_full_wrapped();
    test_len_follows_push_and_pop();

    test_mixed_operations();

    printf("[io_queue]: all tests passed.\n");

    return 0;
}

static void test_init_valid(void)
{
    IOQueue queue = {0};

    IOQueueResult result = io_queue_init(&queue, 10, 20);
    CHECK(result == IO_QUEUE_OK);

    check_queue_invariants(&queue);
    CHECK(queue.len == 0);
    CHECK(queue.head == 0);
    CHECK(queue.storage.data != NULL);
    CHECK(queue.storage.capacity == 10);
    CHECK(queue.storage.max_capacity == 20);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_init_zero_capacity(void)
{
    IOQueue queue = {0};

    IOQueueResult result = io_queue_init(&queue, 0, 20);
    CHECK(result == IO_QUEUE_OK);
    
    check_queue_invariants(&queue);
    CHECK(queue.len == 0);
    CHECK(queue.head == 0);
    CHECK(queue.storage.data == NULL);
    CHECK(queue.storage.capacity == 0);
    CHECK(queue.storage.max_capacity == 20);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_init_zero_max_cap(void)
{
    IOQueue queue = {0};

    IOQueueResult result = io_queue_init(&queue, 0, 0);
    CHECK(result == IO_QUEUE_OK);

    check_queue_invariants(&queue);
    check_zero_state(&queue);

    report_pass(__func__);
}

static void test_init_max_possible_cap(void)
{
    IOQueue queue = {0};

    size_t max_cap = SIZE_MAX / sizeof(IOJob);
    IOQueueResult result = io_queue_init(&queue, 10, max_cap);
    CHECK(result == IO_QUEUE_OK);
    
    check_queue_invariants(&queue);
    CHECK(queue.len == 0);
    CHECK(queue.head == 0);
    CHECK(queue.storage.data != NULL);
    CHECK(queue.storage.capacity == 10);
    CHECK(queue.storage.max_capacity == max_cap);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_init_exact_max_cap(void)
{
    IOQueue queue = {0};

    IOQueueResult result = io_queue_init(&queue, 10, 10);
    CHECK(result == IO_QUEUE_OK);

    check_queue_invariants(&queue);
    CHECK(queue.len == 0);
    CHECK(queue.head == 0);
    CHECK(queue.storage.data != NULL);
    CHECK(queue.storage.capacity == 10);
    CHECK(queue.storage.max_capacity == 10);
    
    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_init_invalid_bounds(void)
{
    IOQueue queue = {0};

    alloc_stats_reset();

    IOQueueResult result = io_queue_init(&queue, 11, 10);
    CHECK(result == IO_QUEUE_INVALID_BOUNDS);
    check_queue_invariants(&queue);
    check_no_alloc();
    check_zero_state(&queue);
    
    report_pass(__func__);
}

static void test_init_max_cap_too_big(void)
{
    IOQueue queue = {0};

    alloc_stats_reset();

    size_t max_cap = SIZE_MAX / sizeof(IOJob) + 1;
    IOQueueResult result = io_queue_init(&queue, 10, max_cap);
    CHECK(result == IO_QUEUE_INVALID_BOUNDS);
    check_queue_invariants(&queue);
    check_no_alloc();
    check_zero_state(&queue);
    
    report_pass(__func__);
}

static void test_init_alloc_failed(void)
{
    IOQueue queue = {0};

    alloc_stats_reset();

    force_alloc_fail(1);
    IOQueueResult result = io_queue_init(&queue, 10, 20);
    force_alloc_fail(0);

    CHECK(result == IO_QUEUE_ALLOC_FAILED);
    CHECK(alloc_stats.free_calls == 0);
    check_queue_invariants(&queue);
    check_zero_state(&queue);
    
    report_pass(__func__);
}

static void test_init_after_fail(void)
{
    IOQueue queue = {0};

    alloc_stats_reset();

    force_alloc_fail(1);
    IOQueueResult result = io_queue_init(&queue, 10, 20);
    force_alloc_fail(0);

    CHECK(result == IO_QUEUE_ALLOC_FAILED);
    CHECK(alloc_stats.free_calls == 0);
    check_queue_invariants(&queue);
    check_zero_state(&queue);

    result = io_queue_init(&queue, 10, 20);
    CHECK(result == IO_QUEUE_OK);

    check_queue_invariants(&queue);
    CHECK(queue.len == 0);
    CHECK(queue.head == 0);
    CHECK(queue.storage.data != NULL);
    CHECK(queue.storage.capacity == 10);
    CHECK(queue.storage.max_capacity == 20);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_destroy_valid(void)
{
    IOQueue queue = {0};

    IOQueueResult result = io_queue_init(&queue, 10, 20);
    CHECK(result == IO_QUEUE_OK);

    alloc_stats_reset();

    destroy_and_check(&queue);
    check_alloc(0, 0, 0, 1);

    report_pass(__func__);
}

static void test_destroy_zero_state(void)
{
    IOQueue queue = {0};

    alloc_stats_reset();

    destroy_and_check(&queue);
    check_no_alloc();

    report_pass(__func__);
}

static void test_destroy_idempotent(void)
{
    IOQueue queue = {0};

    IOQueueResult result = io_queue_init(&queue, 10, 20);
    CHECK(result == IO_QUEUE_OK);

    alloc_stats_reset();

    destroy_and_check(&queue);
    check_alloc(0, 0, 0, 1);

    alloc_stats_reset();

    destroy_and_check(&queue);
    check_no_alloc();

    report_pass(__func__);
}

static void test_destroy_zero_cap(void)
{
    IOQueue queue = {0};

    IOQueueResult result = io_queue_init(&queue, 0, 20);
    CHECK(result == IO_QUEUE_OK);
    CHECK(queue.storage.data == NULL);
    CHECK(queue.storage.max_capacity == 20);

    alloc_stats_reset();
    
    destroy_and_check(&queue);
    check_no_alloc();

    report_pass(__func__);
}

static void test_init_after_destroy_with_moved_head(void)
{
    IOQueue queue = {0};

    IOQueueResult result = io_queue_init(&queue, 4, 8);
    CHECK(result == IO_QUEUE_OK);

    io_queue_push_back_unchecked(&queue, 10, 1);
    io_queue_push_back_unchecked(&queue, 11, 1);
    (void)io_queue_pop_front_unchecked(&queue);
    CHECK(queue.head == 1);               /* the state we want to test */

    destroy_and_check(&queue);            /* must reset head to 0 */

    result = io_queue_init(&queue, 2, 8);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.head == 0);
    CHECK(queue.len == 0);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_ensure_available_no_growth_needed(void)
{
    IOQueue queue = {0};

    size_t head = 0;
    size_t len = 10;
    size_t cap = 15;
    size_t max_cap = 20;
    make(&queue, head, len, cap, max_cap);

    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();

    IOQueueResult result = io_queue_ensure_available(&queue, 5);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.storage.capacity - queue.len >= 5);
    check_no_alloc();
    check_unchanged(&queue, snapshot);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_ensure_available_no_growth_needed_wrapped(void)
{
    IOQueue queue = {0};

    size_t head = 12;
    size_t len = 10;
    size_t cap = 15;
    size_t max_cap = 20;
    make(&queue, head, len, cap, max_cap);

    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();

    IOQueueResult result = io_queue_ensure_available(&queue, 5);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.storage.capacity - queue.len >= 5);
    check_no_alloc();
    check_unchanged(&queue, snapshot);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}
    
static void test_ensure_available_zero_additional(void)
{
    IOQueue queue = {0};

    size_t head = 12;
    size_t len = 10;
    size_t cap = 15;
    size_t max_cap = 20;
    make(&queue, head, len, cap, max_cap);

    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();

    IOQueueResult result = io_queue_ensure_available(&queue, 0);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    check_no_alloc();
    check_unchanged(&queue, snapshot);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_ensure_available_growth_unwrapped(void)
{
    IOQueue queue = {0};

    size_t head = 1;
    size_t len = 8;
    size_t cap = 10;
    size_t max_cap = 20;
    make(&queue, head, len, cap, max_cap);

    IOQueueResult result = io_queue_ensure_available(&queue, 3);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.storage.capacity - queue.len >= 3);
    CHECK(queue.storage.capacity > cap);
    CHECK(queue.storage.max_capacity == max_cap);
    CHECK(queue.head == head);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_ensure_available_growth_unwrapped_head_in_last_slot(void)
{
    IOQueue queue = {0};

    size_t head = 9;
    size_t len = 1;
    size_t cap = 10;
    size_t max_cap = 20;
    make(&queue, head, len, cap, max_cap);
    
    IOQueueResult result = io_queue_ensure_available(&queue, 10);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.storage.capacity - queue.len >= 10);
    CHECK(queue.storage.capacity > cap);
    CHECK(queue.storage.max_capacity == max_cap);
    CHECK(queue.head == head);
    check_fifo_and_drain(&queue);
    
    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_ensure_available_growth_unwrapped_job_in_last_slot(void)
{
    IOQueue queue = {0};

    size_t head = 0;
    size_t len = 10;
    size_t cap = 10;
    size_t max_cap = 20;
    make(&queue, head, len, cap, max_cap);
    
    IOQueueResult result = io_queue_ensure_available(&queue, 10);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.storage.capacity - queue.len >= 10);
    CHECK(queue.storage.capacity > cap);
    CHECK(queue.storage.max_capacity == max_cap);
    CHECK(queue.head == head);
    check_fifo_and_drain(&queue);
    
    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_ensure_available_growth_wrapped(void)
{
    IOQueue queue = {0};

    size_t head = 5;
    size_t len = 6;
    size_t cap = 10;
    size_t max_cap = 15;
    make(&queue, head, len, cap, max_cap);
    
    IOQueueResult result = io_queue_ensure_available(&queue, 9);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.storage.capacity - queue.len >= 9);
    CHECK(queue.storage.capacity > cap);
    CHECK(queue.storage.max_capacity == max_cap);
    CHECK(queue.head == head + (queue.storage.capacity - cap));
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_ensure_available_growth_wrapped_full_queue(void)
{
    IOQueue queue = {0};

    size_t head = 5;
    size_t len = 10;
    size_t cap = 10;
    size_t max_cap = 15;
    make(&queue, head, len, cap, max_cap);
    
    IOQueueResult result = io_queue_ensure_available(&queue, 5);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.storage.capacity - queue.len >= 5);
    CHECK(queue.storage.capacity > cap);
    CHECK(queue.storage.max_capacity == max_cap);
    CHECK(queue.head == head + (queue.storage.capacity - cap));
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

/*
 * Storage growth is limited by max_capacity, so delta (1) is smaller
 * than the number of jobs moved (5): source and destination overlap.
 * Only memmove handles that; ASan reports memcpy-param-overlap otherwise.
 */
static void test_ensure_available_growth_wrapped_overlapping_move(void)
{
    IOQueue queue = {0};

    size_t head = 1;
    size_t len = 6;
    size_t cap = 6;
    size_t max_cap = 7;
    make(&queue, head, len, cap, max_cap);

    IOQueueResult result = io_queue_ensure_available(&queue, 1);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.storage.capacity == 7);
    CHECK(queue.head == head + (queue.storage.capacity - cap));
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

/*
 * Only 1 more slot is requested, but storage may grow by more (it
 * doubles). delta must be the actual growth, not the requested one.
 */
static void test_ensure_available_growth_wrapped_more_than_requested(void)
{
    IOQueue queue = {0};

    size_t head = 2;
    size_t len = 4;
    size_t cap = 4;
    size_t max_cap = 64;
    make(&queue, head, len, cap, max_cap);

    IOQueueResult result = io_queue_ensure_available(&queue, 1);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.storage.capacity - queue.len >= 1);
    CHECK(queue.head == head + (queue.storage.capacity - cap));
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_ensure_available_growth_from_zero(void)
{
    IOQueue queue = {0};
    make(&queue, 0, 0, 0, 8);

    IOQueueResult result = io_queue_ensure_available(&queue, 5);
    CHECK(result == IO_QUEUE_OK);
    check_queue_invariants(&queue);
    CHECK(queue.storage.capacity >= 5);
    CHECK(queue.head == 0);
    CHECK(queue.len == 0);

    destroy_and_check(&queue);

    report_pass(__func__);
}

/*
 * len + additional overflows size_t; must be MAX_CAPACITY, not OK.
 */
static void test_ensure_available_huge_additional(void)
{
    IOQueue queue = {0};
    make(&queue, 3, 4, 5, 10);
    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();
    IOQueueResult result = io_queue_ensure_available(&queue, SIZE_MAX);
    CHECK(result == IO_QUEUE_MAX_CAPACITY);
    check_queue_invariants(&queue);
    check_no_alloc();
    check_unchanged(&queue, snapshot);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

/*
 * max_capacity - len + 1 is the smallest request that must fail.
 */
static void test_ensure_available_one_past_max(void)
{
    IOQueue queue = {0};
    make(&queue, 3, 4, 5, 10);
    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();
    IOQueueResult result = io_queue_ensure_available(&queue, 7);
    CHECK(result == IO_QUEUE_MAX_CAPACITY);
    check_queue_invariants(&queue);
    check_no_alloc();
    check_unchanged(&queue, snapshot);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_ensure_available_alloc_failed_wrapped(void)
{
    IOQueue queue = {0};
    make(&queue, 3, 4, 5, 10);
    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();
    force_alloc_fail(1);
    IOQueueResult result = io_queue_ensure_available(&queue, 3);
    force_alloc_fail(0);

    CHECK(result == IO_QUEUE_ALLOC_FAILED);
    check_queue_invariants(&queue);
    CHECK(alloc_stats.free_calls == 0);
    check_unchanged(&queue, snapshot);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_push_back_unchecked_unwrapped(void)
{
    IOQueue queue = {0};

    size_t head = 0;
    size_t len = 5;
    size_t cap = 10;
    size_t max_cap = 20;
    size_t back = head + len;
    make(&queue, head, len, cap, max_cap);

    alloc_stats_reset();

    io_queue_push_back_unchecked(
        &queue,
        FIRST_JOB + 5,
        FIRST_JOB + 5
    );
    check_queue_invariants(&queue);
    CHECK(queue.len == len + 1);
    CHECK(queue.head == head);
    check_no_alloc();
    CHECK(queue.storage.data[back].cfd == FIRST_JOB + 5);
    CHECK(queue.storage.data[back].generation == FIRST_JOB + 5);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_push_back_unchecked_wrapped(void)
{
    IOQueue queue = {0};

    size_t head = 8;
    size_t len = 5;
    size_t cap = 10;
    size_t max_cap = 20;
    size_t back = len - (cap - head);
    make(&queue, head, len, cap, max_cap);

    alloc_stats_reset();

    io_queue_push_back_unchecked(
        &queue,
        FIRST_JOB + 5,
        FIRST_JOB + 5
    );
    check_queue_invariants(&queue);
    CHECK(queue.len == len + 1);
    CHECK(queue.head == head);
    check_no_alloc();
    CHECK(queue.storage.data[back].cfd == FIRST_JOB + 5);
    CHECK(queue.storage.data[back].generation == FIRST_JOB + 5);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_push_back_unchecked_unwrapped_to_wrapped(void)
{
    IOQueue queue = {0};

    size_t head = 5;
    size_t len = 5;
    size_t cap = 10;
    size_t max_cap = 20;
    size_t back = 0;
    make(&queue, head, len, cap, max_cap);

    alloc_stats_reset();

    io_queue_push_back_unchecked(
        &queue,
        FIRST_JOB + 5,
        FIRST_JOB + 5
    );
    check_queue_invariants(&queue);
    CHECK(queue.len == len + 1);
    CHECK(queue.head == head);
    check_no_alloc();
    CHECK(queue.storage.data[back].cfd == FIRST_JOB + 5);
    CHECK(queue.storage.data[back].generation == FIRST_JOB + 5);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_push_back_unchecked_after_growth(void)
{
    IOQueue queue = {0};

    size_t old_head = 5;
    size_t old_len = 10;
    size_t old_cap = 10;
    size_t max_cap = 20;
    size_t back = old_len - (old_cap - old_head);
    make(&queue, old_head, old_len, old_cap, max_cap);

    IOQueueResult result = io_queue_ensure_available(
        &queue, 10
    );
    CHECK(result == IO_QUEUE_OK);

    alloc_stats_reset();

    io_queue_push_back_unchecked(
        &queue, FIRST_JOB + 10, FIRST_JOB + 10
    );
    check_queue_invariants(&queue);
    CHECK(queue.len == old_len + 1);
    CHECK(queue.head == old_head + (queue.storage.capacity - old_cap));
    check_no_alloc();
    CHECK(queue.storage.data[back].cfd == FIRST_JOB + 10);
    CHECK(queue.storage.data[back].generation == FIRST_JOB + 10);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

/*
 * Unwrapped queue that does not start at slot 0: the new job goes to
 * head + len, so a push that ignores head writes to the wrong slot.
 */
static void test_push_back_unchecked_unwrapped_head_not_zero(void)
{
    IOQueue queue = {0};

    size_t head = 3;
    size_t len = 4;
    size_t cap = 10;
    size_t max_cap = 20;
    size_t back = head + len;
    make(&queue, head, len, cap, max_cap);

    alloc_stats_reset();

    io_queue_push_back_unchecked(
        &queue,
        (int)(FIRST_JOB + len),
        FIRST_JOB + len
    );
    check_queue_invariants(&queue);
    CHECK(queue.len == len + 1);
    CHECK(queue.head == head);
    check_no_alloc();
    CHECK(queue.storage.data[back].cfd == (int)(FIRST_JOB + len));
    CHECK(queue.storage.data[back].generation == FIRST_JOB + len);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

/*
 * Empty queue whose head is in the middle (as after pops): the first
 * job must go to slot head, not to slot 0.
 */
static void test_push_back_unchecked_empty_head_not_zero(void)
{
    IOQueue queue = {0};

    size_t head = 7;
    size_t cap = 10;
    make(&queue, head, 0, cap, 20);

    io_queue_push_back_unchecked(&queue, FIRST_JOB, FIRST_JOB);
    check_queue_invariants(&queue);
    CHECK(queue.len == 1);
    CHECK(queue.head == head);
    CHECK(queue.storage.data[head].cfd == FIRST_JOB);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

/*
 * The push fills the last free slot: afterwards len == capacity.
 */
static void test_push_back_unchecked_fills_last_slot(void)
{
    IOQueue queue = {0};

    size_t head = 3;
    size_t len = 9;
    size_t cap = 10;
    size_t back = len - (cap - head);      /* slot 2, just before head */
    make(&queue, head, len, cap, 20);

    io_queue_push_back_unchecked(
        &queue, 
        (int)(FIRST_JOB + len), 
        FIRST_JOB + len
    );
    check_queue_invariants(&queue);
    CHECK(queue.len == queue.storage.capacity);
    CHECK(queue.storage.data[back].cfd == (int)(FIRST_JOB + len));
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_pop_front_unchecked_wrapped_to_unwrapped(void)
{
    IOQueue queue = {0};

    size_t head = 9;
    size_t len = 5;
    size_t cap = 10;
    size_t max_cap = 20;
    make(&queue, head, len, cap, max_cap);
    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();

    IOJob job = io_queue_pop_front_unchecked(&queue);
    check_queue_invariants(&queue);
    check_no_alloc();
    CHECK(queue.len == len - 1);
    CHECK(queue.head == 0);
    CHECK(queue.storage.data == snapshot.data);
    CHECK(queue.storage.data[head].cfd == FIRST_JOB);
    CHECK(queue.storage.data[head].generation == FIRST_JOB);
    CHECK(queue.storage.capacity == snapshot.capacity);
    CHECK(queue.storage.max_capacity == snapshot.max_capacity);
    
    for (size_t p = 0; p < len - 1; p++) {
        CHECK(queue.storage.data[p].cfd == (int)(FIRST_JOB + p + 1));
        CHECK(queue.storage.data[p].generation == FIRST_JOB + p + 1);
    }

    CHECK(job.cfd == FIRST_JOB);
    CHECK(job.generation == FIRST_JOB);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_pop_front_unchecked_unwrapped(void)
{
    IOQueue queue = {0};

    size_t head = 2;
    size_t len = 5;
    size_t cap = 10;
    size_t max_cap = 20;
    make(&queue, head, len, cap, max_cap);
    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();

    IOJob job = io_queue_pop_front_unchecked(&queue);
    check_queue_invariants(&queue);
    check_no_alloc();
    CHECK(queue.len == len - 1);
    CHECK(queue.head == head + 1);
    CHECK(queue.storage.data == snapshot.data);
    CHECK(queue.storage.data[head].cfd == FIRST_JOB);
    CHECK(queue.storage.data[head].generation == FIRST_JOB);
    CHECK(queue.storage.capacity == snapshot.capacity);
    CHECK(queue.storage.max_capacity == snapshot.max_capacity);
    
    for (size_t p = 0; p < len - 1; p++) {
        size_t idx = head + p + 1;
        CHECK(queue.storage.data[idx].cfd == (int)(FIRST_JOB + p + 1));
        CHECK(queue.storage.data[idx].generation == FIRST_JOB + p + 1);
    }

    CHECK(job.cfd == FIRST_JOB);
    CHECK(job.generation == FIRST_JOB);

    destroy_and_check(&queue);

    report_pass(__func__);
}

static void test_pop_front_unchecked_last_job(void)
{
    IOQueue queue = {0};

    size_t head = 2;
    size_t len = 1;
    size_t cap = 10;
    size_t max_cap = 20;
    make(&queue, head, len, cap, max_cap);
    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();

    IOJob job = io_queue_pop_front_unchecked(&queue);
    check_queue_invariants(&queue);
    check_no_alloc();
    CHECK(queue.len == 0);
    CHECK(queue.head == head + 1);
    CHECK(queue.storage.data == snapshot.data);
    CHECK(queue.storage.data[head].cfd == FIRST_JOB);
    CHECK(queue.storage.data[head].generation == FIRST_JOB);
    CHECK(queue.storage.capacity == snapshot.capacity);
    CHECK(queue.storage.max_capacity == snapshot.max_capacity);

    CHECK(job.cfd == FIRST_JOB);
    CHECK(job.generation == FIRST_JOB);

    destroy_and_check(&queue);

    report_pass(__func__);
}

/*
 * This test checks that pop wraps correctly in a buffer
 * that has just grown.
 */
static void test_pop_front_unchecked_after_growth(void)
{
    IOQueue queue = {0};

    size_t head = 8;
    size_t len = 5;
    size_t cap = 10;
    size_t max_cap = 20;
    make(&queue, head, len, cap, max_cap);
    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();

    IOJob job = io_queue_pop_front_unchecked(&queue);
    check_queue_invariants(&queue);
    check_no_alloc();
    CHECK(queue.len == len - 1);
    CHECK(queue.head == head + 1);
    CHECK(queue.storage.data == snapshot.data);
    CHECK(queue.storage.data[head].cfd == FIRST_JOB);
    CHECK(queue.storage.data[head].generation == FIRST_JOB);
    CHECK(queue.storage.capacity == snapshot.capacity);
    CHECK(queue.storage.max_capacity == snapshot.max_capacity);

    CHECK(job.cfd == FIRST_JOB);
    CHECK(job.generation == FIRST_JOB);

    IOQueueResult result = io_queue_ensure_available(&queue, 10);
    CHECK(result == IO_QUEUE_OK);

    snapshot = queue_snapshot_save(&queue);

    alloc_stats_reset();

    size_t popped_slot = queue.head;
    job = io_queue_pop_front_unchecked(&queue);
    check_queue_invariants(&queue);
    check_no_alloc();
    CHECK(queue.len == len - 2);
    CHECK(queue.head == 0);
    CHECK(queue.storage.data == snapshot.data);
    CHECK(queue.storage.data[popped_slot].cfd == FIRST_JOB + 1);
    CHECK(queue.storage.data[popped_slot].generation == FIRST_JOB + 1);
    CHECK(queue.storage.capacity == snapshot.capacity);
    CHECK(queue.storage.max_capacity == snapshot.max_capacity);

    CHECK(job.cfd == FIRST_JOB + 1);
    CHECK(job.generation == FIRST_JOB + 1);
    
    for (size_t p = 0; p < len - 2; p++) {
        CHECK(queue.storage.data[p].cfd == (int)(FIRST_JOB + p + 2));
        CHECK(queue.storage.data[p].generation == FIRST_JOB + p + 2);
    }

    destroy_and_check(&queue);

    report_pass(__func__);
}

/* LEN */
static void test_len_zero_state(void)
{
    IOQueue queue = {0};

    const IOQueue *const_queue = &queue;

    alloc_stats_reset();
    size_t len = io_queue_len(const_queue);

    CHECK(len == 0);
    check_no_alloc();
    check_zero_state(&queue);

    report_pass(__func__);
}

/*
 * Wrapped and full: len must be the field, not something derived
 * from head or capacity.
 */
static void test_len_full_wrapped(void)
{
    IOQueue queue = {0};

    size_t head = 7;
    size_t len = 10;
    size_t cap = 10;
    make(&queue, head, len, cap, 20);
    QueueSnapshot snapshot = queue_snapshot_save(&queue);

    const IOQueue *const_queue = &queue;

    alloc_stats_reset();
    size_t result = io_queue_len(const_queue);

    CHECK(result == len);
    check_no_alloc();
    check_unchanged(&queue, snapshot);
    check_fifo_and_drain(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

/*
 * len follows push and pop, including when the queue becomes empty
 * again with head in the middle.
 */
static void test_len_follows_push_and_pop(void)
{
    IOQueue queue = {0};

    make(&queue, 8, 0, 10, 20);
    CHECK(io_queue_len(&queue) == 0);

    io_queue_push_back_unchecked(&queue, FIRST_JOB, FIRST_JOB);
    CHECK(io_queue_len(&queue) == 1);

    io_queue_push_back_unchecked(&queue, FIRST_JOB + 1, FIRST_JOB + 1);
    io_queue_push_back_unchecked(&queue, FIRST_JOB + 2, FIRST_JOB + 2);
    CHECK(io_queue_len(&queue) == 3);              /* wrapped now */

    (void)io_queue_pop_front_unchecked(&queue);
    CHECK(io_queue_len(&queue) == 2);

    (void)io_queue_pop_front_unchecked(&queue);
    (void)io_queue_pop_front_unchecked(&queue);
    CHECK(io_queue_len(&queue) == 0);
    CHECK(queue.head != 0);                         /* empty, head moved */

    destroy_and_check(&queue);

    report_pass(__func__);
}
/* LEN END */

/* MIXED */

/*
 * Small deterministic pseudo-random generator (xorshift32), so every
 * run performs exactly the same sequence and failures are reproducible.
 */
static uint32_t rng_state;

static uint32_t rng_next(void)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

/* Returns a value in [0, n). */
static size_t rng_below(size_t n)
{
    return (size_t)rng_next() % n;
}

/*
 * Counts how often the interesting situations happened, so the test
 * can check that it really exercised them.
 */
typedef struct {
    size_t wrapped_growths;      /* growth while the queue was wrapped     */
    size_t overlapping_moves;    /* ... with delta < jobs moved (memmove)  */
    size_t pushes_to_slot_zero;  /* push when jobs end at the buffer end   */
    size_t head_wraps;           /* pop from the last slot                 */
    size_t max_capacity_hits;    /* ensure_available -> MAX_CAPACITY       */
    size_t alloc_failures;       /* ensure_available -> ALLOC_FAILED       */
} MixedStats;

/*
 * Runs a random sequence of ensure_available / push / pop on one queue
 * and compares it with a trivial model: jobs are numbered in the order
 * they are pushed (next_in), and must come out in the same order
 * (next_out). The queue length must always equal next_in - next_out.
 */
static void run_mixed_sequence(
    size_t initial_cap,
    size_t max_cap,
    uint32_t seed,
    MixedStats *stats
)
{
    IOQueue queue = {0};
    IOQueueResult result = io_queue_init(&queue, initial_cap, max_cap);
    CHECK(result == IO_QUEUE_OK);

    rng_state = seed;
    size_t next_in = 0;
    size_t next_out = 0;

    for (int step = 0; step < 2000; step++) {
        size_t choice = rng_below(10);

        if (choice < 5) {
            /* Reserve room for a batch, then push it. */
            size_t want = 1 + rng_below(8);

            size_t old_cap = queue.storage.capacity;
            size_t old_head = queue.head;
            size_t old_len = queue.len;
            bool was_wrapped = old_cap > 0 && old_len > old_cap - old_head;
            QueueSnapshot snapshot = queue_snapshot_save(&queue);

            result = io_queue_ensure_available(&queue, want);
            check_queue_invariants(&queue);

            if (result == IO_QUEUE_MAX_CAPACITY) {
                CHECK(want > max_cap - old_len);
                check_unchanged(&queue, snapshot);
                stats->max_capacity_hits++;
                continue;
            }

            CHECK(result == IO_QUEUE_OK);
            CHECK(queue.storage.capacity - queue.len >= want);

            if (queue.storage.capacity > old_cap && was_wrapped) {
                size_t delta = queue.storage.capacity - old_cap;
                CHECK(queue.head == old_head + delta);

                stats->wrapped_growths++;
                if (delta < old_cap - old_head)
                    stats->overlapping_moves++;
            }

            for (size_t k = 0; k < want; k++) {
                if (queue.head > 0 &&
                    queue.len == queue.storage.capacity - queue.head)
                    stats->pushes_to_slot_zero++;

                io_queue_push_back_unchecked(
                    &queue,
                    (int)(FIRST_JOB + next_in),
                    FIRST_JOB + next_in
                );
                next_in++;
            }
        } else if (choice < 9) {
            /* Pop a batch, checking FIFO order. */
            size_t count = 1 + rng_below(8);

            for (size_t k = 0; k < count && io_queue_len(&queue) > 0; k++) {
                if (queue.head == queue.storage.capacity - 1)
                    stats->head_wraps++;

                IOJob job = io_queue_pop_front_unchecked(&queue);
                CHECK(job.cfd == (int)(FIRST_JOB + next_out));
                CHECK(job.generation == FIRST_JOB + next_out);
                next_out++;
            }
        } else {
            /* Force a growth that fails: the queue must stay unchanged. */
            size_t free_slots = queue.storage.capacity - queue.len;

            if (free_slots + 1 <= max_cap - queue.len) {
                QueueSnapshot snapshot = queue_snapshot_save(&queue);

                alloc_stats_reset();
                force_alloc_fail(1);
                result = io_queue_ensure_available(&queue, free_slots + 1);
                force_alloc_fail(0);

                CHECK(result == IO_QUEUE_ALLOC_FAILED);
                CHECK(alloc_stats.free_calls == 0);
                check_unchanged(&queue, snapshot);
                stats->alloc_failures++;
            }
        }

        check_queue_invariants(&queue);
        CHECK(io_queue_len(&queue) == next_in - next_out);
    }

    /* Everything still in the queue comes out in order. */
    while (io_queue_len(&queue) > 0) {
        IOJob job = io_queue_pop_front_unchecked(&queue);
        CHECK(job.cfd == (int)(FIRST_JOB + next_out));
        CHECK(job.generation == FIRST_JOB + next_out);
        next_out++;
    }

    CHECK(next_out == next_in);

    destroy_and_check(&queue);
}

static void test_mixed_operations(void)
{
    /*
     * Different shapes: growth from 0, tight max_capacity (growth is
     * clamped, so moves overlap), large max_capacity (growth doubles
     * past the request), and a queue that can never grow.
     */
    const struct {
        size_t initial_cap;
        size_t max_cap;
    } configs[] = {
        { 0, 64 },
        { 1, 7 },
        { 6, 7 },
        { 5, 13 },
        { 4, 1000 },
        { 16, 16 },
    };
    const uint32_t seeds[] = { 1, 42, 2026, 0xC0FFEE };

    MixedStats stats = {0};

    for (size_t c = 0; c < sizeof(configs) / sizeof(configs[0]); c++)
        for (size_t s = 0; s < sizeof(seeds) / sizeof(seeds[0]); s++)
            run_mixed_sequence(
                configs[c].initial_cap,
                configs[c].max_cap,
                seeds[s],
                &stats
            );

    /* The test is only meaningful if it reached these situations. */
    CHECK(stats.wrapped_growths > 0);
    CHECK(stats.overlapping_moves > 0);
    CHECK(stats.pushes_to_slot_zero > 0);
    CHECK(stats.head_wraps > 0);
    CHECK(stats.max_capacity_hits > 0);
    CHECK(stats.alloc_failures > 0);

    printf(
        "[io_queue]: mixed: %zu wrapped growths (%zu overlapping), "
        "%zu pushes to slot 0, %zu head wraps, %zu max hits, "
        "%zu alloc failures\n",
        stats.wrapped_growths, stats.overlapping_moves,
        stats.pushes_to_slot_zero, stats.head_wraps,
        stats.max_capacity_hits, stats.alloc_failures
    );

    report_pass(__func__);
}
/* MIXED END */

static void check_queue_invariants(const IOQueue *queue)
{
    /* JobStorage invariants check */
    CHECK((queue->storage.data == NULL) ==
            (queue->storage.capacity == 0));
    CHECK(queue->storage.capacity <= queue->storage.max_capacity);
    CHECK(queue->storage.max_capacity <= SIZE_MAX / sizeof(IOJob));
    
    CHECK(queue->len <= queue->storage.capacity);
    
    if (queue->storage.capacity == 0)
        CHECK(queue->head == 0);
    else
        CHECK(queue->head < queue->storage.capacity);
}

static void destroy_and_check(IOQueue *queue)
{
    io_queue_destroy(queue);
    check_queue_invariants(queue);
    check_zero_state(queue);
}

static void check_zero_state(const IOQueue *queue)
{
    CHECK(queue->head == 0);
    CHECK(queue->len == 0);
    CHECK(queue->storage.data == NULL);
    CHECK(queue->storage.capacity == 0);
    CHECK(queue->storage.max_capacity == 0);
}

static QueueSnapshot queue_snapshot_save(const IOQueue *queue)
{
    return (QueueSnapshot) {
        .capacity = queue->storage.capacity,
        .max_capacity = queue->storage.max_capacity,
        .head = queue->head,
        .len = queue->len,
        .data = queue->storage.data
    };
}

static void check_unchanged(
    const IOQueue *queue,
    QueueSnapshot snapshot
)
{
    CHECK(queue->storage.capacity == snapshot.capacity);
    CHECK(queue->storage.max_capacity == snapshot.max_capacity);
    CHECK(queue->head == snapshot.head);
    CHECK(queue->len == snapshot.len);
    CHECK(queue->storage.data == snapshot.data);
}

static void make(
    IOQueue *queue,
    size_t head,
    size_t len,
    size_t cap,
    size_t max_cap
)
{
    CHECK(len <= cap);
    CHECK(cap == 0 ? head == 0 : head < cap);
    IOQueueResult result = io_queue_init(queue, cap, max_cap);
    CHECK(result == IO_QUEUE_OK);

    size_t to_end = cap - head;
    for (size_t p = 0; p < len; p++) {
        size_t slot = (p < to_end) ? head + p : p - to_end;

        queue->storage.data[slot].cfd = (int)(FIRST_JOB + p);
        queue->storage.data[slot].generation = (FIRST_JOB + p);
    }

    queue->head = head;
    queue->len = len;

    check_queue_invariants(queue);
}

static void check_fifo_and_drain(IOQueue *queue)
{
    size_t len = io_queue_len(queue);

    for (size_t p = 0; p < len; p++) {
        IOJob job = io_queue_pop_front_unchecked(queue);

        CHECK(job.cfd == (int)(FIRST_JOB + p));
        CHECK(job.generation == (FIRST_JOB + p));
    }

    CHECK(io_queue_len(queue) == 0);
}

static void report_pass(const char *name)
{
    printf("[io_queue]: %s passed.\n", name);
}
