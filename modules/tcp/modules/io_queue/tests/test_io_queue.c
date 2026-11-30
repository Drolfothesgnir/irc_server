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
/* INIT END */

int main(void)
{
    test_init_valid();

    printf("[io_queue]: all tests passed.\n");

    return 0;
}

static void test_init_valid(void)
{
    IOQueue queue = {0};

    alloc_stats_reset();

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

static void check_queue_invariants(const IOQueue *queue)
{
    /* JobStorage invariants check */
    CHECK((queue->storage.data == NULL) ==
            (queue->storage.capacity == 0));
    CHECK(queue->storage.capacity <= queue->storage.max_capacity);
    
    CHECK(queue->len <= queue->storage.capacity);
    
    if (queue->storage.capacity == 0)
        CHECK(queue->head == 0);
    else
        CHECK(queue->head < queue->storage.capacity);
}

static void destroy_and_check(IOQueue *queue)
{
    io_queue_destroy(queue);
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
