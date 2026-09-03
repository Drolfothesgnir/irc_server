#include <stddef.h>
#include <stdlib.h>

#include "addr_queue.h"

AddrQResult addr_queue_init(AddrQ *aq, size_t cap, size_t max_cap) {
    if (aq == NULL)
        return ADDR_Q_ERR_INV_PTR;

    if (cap > max_cap || max_cap > ADDR_Q_MAX_ADDRS)
        return ADDR_Q_ERR_CAP_MEM_OVERFLOW;

    if (cap == 0 || max_cap == 0)
        return ADDR_Q_ERR_EMPTY;

    struct addr_descriptor *buf = malloc(cap * sizeof(struct addr_descriptor));
    if (buf == NULL)
        return ADDR_Q_ERR_ALLOC;

    aq->ads = buf;
    aq->head = 0;
    aq->len = 0;
    aq->cap = cap;
    *(size_t *)&dq->max_cap = max_cap;

    return ADDR_Q_OK;
}

AddrQResult addr_queue_unsafe_resize(AddrQ *aq, size_t new_cap) {
    struct addr_descriptor *buf = realloc(aq->ads, new_cap * sizeof(struct addr_descriptor));
    if (buf == NULL)
        return ADDR_Q_ERR_ALLOC;

    // if data is fragmented move the "head" fragment
    if ((aq->head + aq->len) > aq->cap) {
       size_t delta = new_cap - aq->cap;
        memmove(&buf[aq->head + delta], &buf[aq->head], delta);
        aq->head += delta;
    }

    aq->ads = buf;
    aq->cap = new_cap;
    return ADDR_Q_OK;
}

void addr_queue_destroy(AddrQ *aq) {
    if (aq == NULL)
        return;

    free(aq->ads);
    aq->head = 0;
    aq->len = 0;
    aq->cap = 0;
    aq->max_cap = 0;
}
