#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "address_queue.h"

AddrQResult addr_queue_init(AddrQ *aq, size_t cap, size_t max_cap) {
    if (aq == NULL)
        return ADDR_Q_ERR_INV_PTR;

    if (max_cap > ADDR_Q_MAX_ADDRS)
        return ADDR_Q_ERR_CAP_MEM_OVERFLOW;

    if (cap > max_cap)
        return ADDR_Q_ERR_CORRUPTED_BOUNDS;

    if (cap == 0 || max_cap == 0)
        return ADDR_Q_ERR_EMPTY;

    struct addr_descriptor *buf = malloc(cap * sizeof(struct addr_descriptor));
    if (buf == NULL)
        return ADDR_Q_ERR_ALLOC;

    aq->ads = buf;
    aq->head = 0;
    aq->len = 0;
    aq->cap = cap;
    *(size_t *)&aq->max_cap = max_cap;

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

AddrQResult addr_queue_reserve(AddrQ *aq, size_t min_cap) {
    if (aq == NULL)
        return ADDR_Q_ERR_INV_PTR;

    if (
            aq->head >= aq->cap ||
            aq->len > aq->cap ||
            aq->cap > aq->max_cap ||
            aq->max_cap > ADDR_Q_MAX_ADDRS
       )
        return ADDR_Q_ERR_CORRUPTED_BOUNDS;

    if (aq->ads == NULL)
        return ADDR_Q_ERR_NULL_BUF;

    if (min_cap > aq->max_cap)
        return ADDR_Q_ERR_CAP_MEM_OVERFLOW;

    if (min_cap <= aq->cap)
        return ADDR_Q_OK;

    // TODO: think more about this policy given the nature of application of this package
    size_t new_cap = 2 * aq->cap;
    while (new_cap < min_cap) 
        new_cap *= 2;

    new_cap = (new_cap < aq->max_cap) ? new_cap : aq->max_cap;

    AddrQResult res = addr_queue_unsafe_resize(aq, new_cap);
    return res;
}

void addr_queue_destroy(AddrQ *aq) {
    if (aq == NULL)
        return;

    free(aq->ads);
    aq->head = 0;
    aq->len = 0;
    aq->cap = 0;
    *(size_t *)&aq->max_cap = 0;
}
