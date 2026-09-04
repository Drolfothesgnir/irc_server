#include <stdio.h>

void test_addr_queue_init_zero_cap(void);
void test_addr_queue_push_inv_ptr(void);

int main(void) {
    test_addr_queue_init_zero_cap();
    test_addr_queue_push_inv_ptr();

    printf("[addr_queue]: lifecycle test passed\n");
    return 0;
}
