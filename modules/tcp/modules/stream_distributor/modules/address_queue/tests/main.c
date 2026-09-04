#include <stdio.h>

void test_addr_queue_init_zero_cap(void);
void test_addr_queue_init_cap_too_big(void);
void test_addr_queue_init_corrupted_bounds(void);
void test_addr_queue_init_inv_ptr(void);
void test_addr_queue_init_alloc_fail(void);
void test_addr_queue_init_ok(void);
void test_addr_queue_reserve_corrupted_bounds(void);
void test_addr_queue_reserve_out_of_mem(void);
void test_addr_queue_reserve_invalid_ptr(void);
void test_addr_queue_reserve_null_buf(void);

void test_addr_queue_push_inv_ptr(void);
void test_addr_queue_push_zero_len(void);
void test_addr_queue_push_alloc_fail(void);
void test_addr_queue_push_invalid_buf(void);
void test_addr_queue_push_out_of_mem(void);
void test_addr_queue_push_double_ok(void);
void test_addr_queue_peek_inv_ptr(void);
void test_addr_queue_peek_inv_arg_ptr(void);
void test_addr_queue_peek_empty(void);
void test_addr_queue_peek_ok(void);
void test_addr_queue_take_inv_ptr(void);
void test_addr_queue_take_n_too_big(void);
void test_addr_queue_take_empty(void);
void test_addr_queue_take_n_zero(void);
void test_addr_queue_take_ok_shift(void);

int main(void) {
    test_addr_queue_init_zero_cap();
    test_addr_queue_init_cap_too_big();
    test_addr_queue_init_corrupted_bounds();
    test_addr_queue_init_alloc_fail();
    test_addr_queue_init_ok();
    test_addr_queue_reserve_corrupted_bounds();
    test_addr_queue_reserve_out_of_mem();
    test_addr_queue_reserve_invalid_ptr();
    test_addr_queue_reserve_null_buf();
    printf("[addr_queue]: lifecycle tests passed\n");

    test_addr_queue_push_inv_ptr();
    test_addr_queue_push_zero_len();
    test_addr_queue_push_alloc_fail();
    test_addr_queue_push_invalid_buf();
    test_addr_queue_push_out_of_mem();
    test_addr_queue_push_double_ok();
    test_addr_queue_peek_inv_ptr();
    test_addr_queue_peek_inv_arg_ptr();
    test_addr_queue_peek_empty();
    test_addr_queue_peek_ok();
    test_addr_queue_take_inv_ptr();
    test_addr_queue_take_n_too_big();
    test_addr_queue_take_empty();
    test_addr_queue_take_n_zero();
    test_addr_queue_take_ok_shift();
    printf("[addr_queue]: ops tests passed\n");

    return 0;
}
