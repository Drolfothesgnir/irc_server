#include <assert.h>
#include <stdio.h>
#include <stddef.h>

#include "address_queue.h"

extern int force_malloc_fail;

void test_addr_queue_init_zero_cap(void) {
    AddrQ aq = {0};
    AddrQResult res = addr_queue_init(&aq, 0, 1);
    assert(res == ADDR_Q_ERR_EMPTY);
    printf("[addr_queue]: test_addr_queue_init_zero_cap passed\n");
}

void test_addr_queue_init_cap_too_big(void) {
    AddrQ aq = {0};
    AddrQResult res = addr_queue_init(&aq, ADDR_Q_MAX_ADDRS + 1, ADDR_Q_MAX_ADDRS + 1);
    assert(res == ADDR_Q_ERR_CAP_MEM_OVERFLOW);
    printf("[addr_queue]: test_addr_queue_init_cap_too_big passed\n");
}

void test_addr_queue_init_inv_ptr(void) {
    AddrQResult res = addr_queue_init(NULL, 0, 0);
    assert(res == ADDR_Q_ERR_INV_PTR);
    printf("[addr_queue]: test_addr_queue_init_inv_ptr passed\n");
}

void test_addr_queue_init_corrupted_bounds(void) {
    AddrQ aq = {0};
    AddrQResult res = addr_queue_init(&aq, 10, 0);
    assert(res == ADDR_Q_ERR_CORRUPTED_BOUNDS);
    printf("[addr_queue]: test_addr_queue_init_corrupted_bounds passed\n");
}

void test_addr_queue_init_alloc_fail(void) {
    AddrQ aq = {0};
    force_malloc_fail = 1;
    AddrQResult res = addr_queue_init(&aq, 10, 10);
    force_malloc_fail = 0;
    assert(res == ADDR_Q_ERR_ALLOC);
    printf("[addr_queue]: test_addr_queue_init_alloc_fail passed\n");
}

void test_addr_queue_init_ok(void) {
    AddrQ aq = {0};
    AddrQResult res = addr_queue_init(&aq, 10, 100);
    assert(res == ADDR_Q_OK);
    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_init_ok passed\n");
}

void test_addr_queue_reserve_corrupted_bounds(void) {
    AddrQ aq = {0};
    AddrQResult res = addr_queue_init(&aq, 10, 100);
    assert(res == ADDR_Q_OK);

    // length is out of bounds
    aq.len = 12;
    res = addr_queue_reserve(&aq, 20);
    assert(res == ADDR_Q_ERR_CORRUPTED_BOUNDS);

    // cap > max_cap
    aq.len = 0;
    aq.cap = 200;
    res = addr_queue_reserve(&aq, 20);
    assert(res == ADDR_Q_ERR_CORRUPTED_BOUNDS);

    // head is out of bounds
    aq.cap = 10;
    aq.head = 20;
    res = addr_queue_reserve(&aq, 20);
    assert(res == ADDR_Q_ERR_CORRUPTED_BOUNDS);

    // max_cap overflow
    aq.head = 0;
    *(size_t *)&aq.max_cap = 2 * ADDR_Q_MAX_ADDRS;
    res = addr_queue_reserve(&aq, 20);
    assert(res == ADDR_Q_ERR_CORRUPTED_BOUNDS);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_corrupted_bounds passed\n");
}

void test_addr_queue_reserve_out_of_mem(void) {
    AddrQ aq = {0};
    AddrQResult res = addr_queue_init(&aq, 5, 10);
    assert(res == ADDR_Q_OK);

    res = addr_queue_reserve(&aq, 20);
    assert(res == ADDR_Q_ERR_CAP_MEM_OVERFLOW);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_reserve_out_of_mem passed\n");
}

void test_addr_queue_reserve_invalid_ptr(void) {
    AddrQResult res = addr_queue_reserve(NULL, 10);
    assert(res == ADDR_Q_ERR_INV_PTR);
    printf("[addr_queue]: test_addr_queue_reserve_inv_ptr passed\n");
}

void test_addr_queue_reserve_null_buf(void) {
    AddrQ aq = {0};
    AddrQResult res = addr_queue_init(&aq, 5, 10);
    assert(res == ADDR_Q_OK);

    aq.ads = NULL;
    res = addr_queue_reserve(&aq, 20);
    assert(res == ADDR_Q_ERR_NULL_BUF);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_reserve_null_buf passed\n");
}
