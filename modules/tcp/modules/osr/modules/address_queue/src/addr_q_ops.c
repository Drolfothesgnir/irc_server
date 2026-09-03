#include "address_queue.h"

AddrQResult addr_queue_push(AddrQ *aq, int addr, size_t len) {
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

    if (aq->len + 1 > aq->cap) {
        size_t new_cap = 2 * aq->cap;
        if (new_cap > aq->max_cap)
            new_cap = aq->max_cap;

        // BROKEN!!!!
        struct addr_descriptor *buf = realloc(aq->ads, new_cap);
        if (buf == NULL)
            return ADDR_Q_ERR_ALLOC;

        aq->ads = buf;
        aq->cap = new_cap;
    }

    size_t tail = (aq->head + aq->len) % aq->cap;
    aq->ads[tail].addr = addr;
    aq->ads[tail].len = len;
    aq->len++;

    return ADDR_Q_OK;
}

AddrQResult addr_queue_peek(const AddrQ *aq, int *addr, size_t *len) {
    if (aq == NULL)
        return ADDR_Q_ERR_INV_PTR;

    if (addr == NULL || len == NULL)
        return ADDR_Q_ERR_INV_ARG_PTR;

    if (aq->len == 0)
        return ADDR_Q_ERR_EMPTY;

    *addr = aq->ads[aq->head].addr;
    *len = aq->ads[aq->head].len;

    return ADDR_Q_OK;
}

AddrQResult addr_queue_take(AddrQ *aq, size_t n) {
    if (aq == NULL)
        return ADDR_Q_ERR_INV_PTR;

    if (n == 0)
        return ADDR_Q_OK;

    if (aq->len == 0)
        return ADDR_Q_ERR_EMPTY;

    size_t len = aq->ads[aq->head].len;
    if (n > len)
        return ADDR_Q_ERR_TAKE_TOO_MUCH;

    if (len - n == 0) {
        aq->head = (aq->head + 1) % aq->cap;
        aq->len--;
    } else {
        aq->ads[aq->head].len -= n;
    }
    
    return ADDR_Q_OK;
}
