#include <assert.h>
#include <stddef.h>

#include "address_queue.h"

void test_addr_queue_init_zero_cap(void) {
    AddrQ aq = {0};
    AddrQResult res = addr_queue_init(&aq, 0, 1);
    assert(res == ADDR_Q_ERR_EMPTY);
}
