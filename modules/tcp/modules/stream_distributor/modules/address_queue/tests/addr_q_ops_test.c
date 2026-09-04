#include <assert.h>
#include <stdio.h>
#include <stddef.h>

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
    assert(aq.len == 0);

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
    assert(aq.len == 1);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_push_alloc_fail passed\n");
}

void test_addr_queue_push_invalid_buf(void) {
    AddrQ aq = {0};
    AddrQResult res;

    res = addr_queue_init(&aq, 1, 2);
    assert(res == ADDR_Q_OK);

    aq.ads = NULL;
    res = addr_queue_push(&aq, 1, 2);
    assert(res == ADDR_Q_ERR_NULL_BUF);
    assert(aq.len == 0);
    
    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_push_invalid_buf passed\n");
}

void test_addr_queue_push_out_of_mem(void) {
    AddrQ aq = {0};
    AddrQResult res;

    res = addr_queue_init(&aq, 2, 2);
    assert(res == ADDR_Q_OK);

    aq.len = 2;
    res = addr_queue_push(&aq, 1, 2);
    assert(res == ADDR_Q_ERR_CAP_MEM_OVERFLOW);
    assert(aq.len == 2);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_push_out_of_mem passed\n");
}

void test_addr_queue_push_double_ok(void) {
    AddrQ aq = {0};
    AddrQResult res;

    res = addr_queue_init(&aq, 2, 2);
    assert(res == ADDR_Q_OK);

    res = addr_queue_push(&aq, 1, 2);
    assert(res == ADDR_Q_OK);
    assert(aq.len == 1);

    res = addr_queue_push(&aq, 2, 2);
    assert(res == ADDR_Q_OK);
    assert(aq.len == 2);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_push_double_ok passed\n");
}

void test_addr_queue_peek_inv_ptr(void) {
    AddrQResult res = addr_queue_peek(NULL, NULL, NULL);
    assert(res == ADDR_Q_ERR_INV_PTR);
    printf("[addr_queue]: test_addr_queue_peek_inv_ptr passed\n");
}

void test_addr_queue_peek_inv_arg_ptr(void) {
    AddrQ aq = {0};
    AddrQResult res;
    int addr;

    res = addr_queue_init(&aq, 1, 1);
    assert(res == ADDR_Q_OK);

    // addr
    res = addr_queue_peek(&aq, NULL, NULL);
    assert(res == ADDR_Q_ERR_INV_ARG_PTR);

    // len
    res = addr_queue_peek(&aq, &addr, NULL);
    assert(res == ADDR_Q_ERR_INV_ARG_PTR);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_peek_inv_arg_ptr passed\n");
}

void test_addr_queue_peek_empty(void) {
    AddrQ aq = {0};
    AddrQResult res;
    int addr;
    size_t len;

    res = addr_queue_init(&aq, 1, 1);
    assert(res == ADDR_Q_OK);

    res = addr_queue_peek(&aq, &addr, &len);
    assert(res == ADDR_Q_ERR_EMPTY);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_peek_empty passed\n");
}

void test_addr_queue_peek_ok(void) {
    AddrQ aq = {0};
    AddrQResult res;
    int addr;
    size_t len;

    res = addr_queue_init(&aq, 1, 1);
    assert(res == ADDR_Q_OK);

    res = addr_queue_push(&aq, 1, 2);
    assert(res == ADDR_Q_OK);

    res = addr_queue_peek(&aq, &addr, &len);
    assert(res == ADDR_Q_OK);
    assert(addr == 1);
    assert(len == 2);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_peek_ok passed\n");
}

void test_addr_queue_take_inv_ptr(void) {
    AddrQResult res = addr_queue_take(NULL, 0);
    assert(res == ADDR_Q_ERR_INV_PTR);
    printf("[addr_queue]: test_addr_queue_take_inv_ptr passed\n");
}

void test_addr_queue_take_n_too_big(void) {
    AddrQ aq = {0};
    AddrQResult res;
    int addr;
    size_t len;

    res = addr_queue_init(&aq, 1, 1);
    assert(res == ADDR_Q_OK);

    res = addr_queue_push(&aq, 1, 2);
    assert(res == ADDR_Q_OK);

    res = addr_queue_take(&aq, 3);
    assert(res == ADDR_Q_ERR_TAKE_TOO_MUCH);

    res = addr_queue_peek(&aq, &addr, &len);
    assert(res == ADDR_Q_OK);
    assert(addr == 1);
    assert(len == 2);
    assert(aq.head == 0);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_take_n_too_big passed\n");
}

void test_addr_queue_take_empty(void) {
    AddrQ aq = {0};
    AddrQResult res;

    res = addr_queue_init(&aq, 1, 1);
    assert(res == ADDR_Q_OK);

    res = addr_queue_take(&aq, 3);
    assert(res == ADDR_Q_ERR_EMPTY);
    assert(aq.head == 0);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_take_empty passed\n");
}

void test_addr_queue_take_n_zero(void) {
    AddrQ aq = {0};
    AddrQResult res;
    int addr;
    size_t len;

    res = addr_queue_init(&aq, 1, 1);
    assert(res == ADDR_Q_OK);

    res = addr_queue_push(&aq, 1, 2);
    assert(res == ADDR_Q_OK);

    res = addr_queue_take(&aq, 0);
    assert(res == ADDR_Q_ERR_TAKE_ZERO);

    res = addr_queue_peek(&aq, &addr, &len);
    assert(res == ADDR_Q_OK);
    assert(addr == 1);
    assert(len == 2);
    assert(aq.head == 0);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_take_n_zero passed\n");
}

void test_addr_queue_take_ok_shift(void) {
    AddrQ aq = {0};
    AddrQResult res;
    int addr;
    size_t len;

    res = addr_queue_init(&aq, 2, 2);
    assert(res == ADDR_Q_OK);

    res = addr_queue_push(&aq, 1, 2);
    assert(res == ADDR_Q_OK);
    assert(aq.len == 1);

    res = addr_queue_take(&aq, 2);
    assert(res == ADDR_Q_OK);
    assert(aq.len == 0);
    assert(aq.head == 1);

    res = addr_queue_peek(&aq, &addr, &len);
    assert(res == ADDR_Q_ERR_EMPTY);

    addr_queue_destroy(&aq);
    printf("[addr_queue]: test_addr_queue_take_n_shift passed\n");
}

