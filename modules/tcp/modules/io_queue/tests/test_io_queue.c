#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "io_queue.h"
#include "test_assert.h"
#include "test_allocator.h"

static void check_queue_invariants(const IOQueue *queue);
static void destroy_and_check(IOQueue *queue);
static void check_zero_state(const IOQueue *queue);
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

    IOQueueResult result = io_queue_init(&queue, 10, 0);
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

static void report_pass(const char *name)
{
    printf("[io_queue]: %s passed.\n", name);
}
