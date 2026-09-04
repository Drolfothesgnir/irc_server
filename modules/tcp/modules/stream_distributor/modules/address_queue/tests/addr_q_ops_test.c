#include <assert.h>
#include <stdio.h>

#include "address_queue.h"

extern int force_realloc_fail;

void test_addr_queue_push_inv_ptr(void) {
    AddrQResult res = addr_queue_push(NULL, 0, 0);
    assert(res == ADDR_Q_ERR_INV_PTR);
    printf("[addr_queue]: test_addr_queue_push_inv_ptr passed\n");
}

void test_addr_queue_push_zero_len(void) {
    AddrQ aq = {0};
    AddrQResult res;

    res = addr_queue_init(&aq, 10, 10);
    assert(res == ADDR_Q_OK);

    res = addr_queue_push(&aq, 1, 0);
    assert(res == ADDR_Q_ERR_EMPTY);
    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_push_zero_len passed\n");
}

void test_addr_queue_push_alloc_fail(void) {
    AddrQ aq = {0};
    AddrQResult res;

    res = addr_queue_init(&aq, 1, 2);
    assert(res == ADDR_Q_OK);

    aq.len = 1;
    force_realloc_fail = 1;
    res = addr_queue_push(&aq, 1, 2);
    force_realloc_fail = 0;

    assert(res == ADDR_Q_ERR_ALLOC);
    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_push_alloc_fail passed\n");
}
