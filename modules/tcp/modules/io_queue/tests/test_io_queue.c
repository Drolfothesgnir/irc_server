#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "io_queue.h"
#include "test_assert.h"
#include "test_allocator.h"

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
static void check_fifo(IOQueue *queue);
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
/* ENSURE AVAILABLE END */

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
    check_alloc(0, 0, 1);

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
    check_alloc(0, 0, 1);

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
    check_no_alloc();
    check_unchanged(&queue, snapshot);
    check_fifo(&queue);

    destroy_and_check(&queue);

    report_pass(__func__);
}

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
    IOQueueResult result = io_queue_init(queue, cap, max_cap);
    CHECK(result == IO_QUEUE_OK);

    for (size_t i = 0; i < len; i++) {
        int j;
        if (head + i >= len)
            j = (int)i;
        else
            j = (int)(head + i);

        queue->storage.data[j].cfd = (int)i;
        queue->storage.data[j].generation = i;
    }

    queue->head = head;
    queue->len = len;
}

static void check_fifo(IOQueue *queue)
{
    size_t len = io_queue_len(queue);
    for (size_t i = 0; i < len; i++) {
        IOJob job = io_queue_pop_front_unchecked(queue);

        CHECK(job.cfd == (int)i);
        CHECK(job.generation == i);
    }
}

static void report_pass(const char *name)
{
    printf("[io_queue]: %s passed.\n", name);
}
