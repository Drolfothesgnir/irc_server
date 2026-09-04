#include <stdio.h>

void test_addr_queue_init_zero_cap(void);
void test_addr_queue_init_cap_too_big(void);
void test_addr_queue_init_corrupted_bounds(void);
void test_addr_queue_init_inv_ptr(void);
void test_addr_queue_init_alloc_fail(void);
void test_addr_queue_init_ok(void);

void test_addr_queue_push_inv_ptr(void);
void test_addr_queue_push_zero_len(void);
void test_addr_queue_push_alloc_fail(void);

int main(void) {
    test_addr_queue_init_zero_cap();
    test_addr_queue_init_cap_too_big();
    test_addr_queue_init_corrupted_bounds();
    test_addr_queue_init_alloc_fail();
    test_addr_queue_init_ok();
    printf("[addr_queue]: lifecycle tests passed\n");

    test_addr_queue_push_inv_ptr();
    test_addr_queue_push_zero_len();
    test_addr_queue_push_alloc_fail();
    printf("[addr_queue]: ops tests passed\n");
    return 0;
}
