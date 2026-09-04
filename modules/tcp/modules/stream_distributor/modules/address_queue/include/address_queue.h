/* 
    Address Queue is essentially responsible for remembering of how 
    many bytes of some stream each client/target/address/id registered must receive.
*/
#ifndef ADDRESS_QUEUE_H
#define ADDRESS_QUEUE_H

#include <stddef.h>

#define ADDR_Q_MAX_ADDRS (1 << 13)
// #define ADDR_Q_MAX_BYTES (ADDR_Q_MAX_ADDRS * (sizeof(struct addr_descriptor)))

struct addr_descriptor {
    size_t len;
    int addr;
};

typedef struct {
    /* array of address descriptors */
    struct addr_descriptor *ads;

    /* index of the start of the queue */
    size_t head;

    /* number of items in the queue */
    size_t len;

    /* maximum number of items which can be hold without array resizing */
    size_t cap;

    /* 
        max_cap is an absolute maximum number of 
        items that can be stored in the queue. 
        Can't be greater than ADDR_Q_MAX_ADDRS
     */
    const size_t max_cap;
} AddrQ;

typedef enum {
    ADDR_Q_OK,

    ADDR_Q_ERR_EMPTY,
    ADDR_Q_ERR_INV_PTR,
    ADDR_Q_ERR_ALLOC,
    ADDR_Q_ERR_NULL_BUF,
    ADDR_Q_ERR_OUT_OF_MEM,
    ADDR_Q_ERR_CAP_MEM_OVERFLOW,
    ADDR_Q_ERR_CORRUPTED_BOUNDS,
    ADDR_Q_ERR_INV_ARG_PTR,
    ADDR_Q_ERR_TAKE_TOO_MUCH,
    ADDR_Q_ERR_TAKE_ZERO
} AddrQResult;

AddrQResult addr_queue_init(AddrQ *aq, size_t cap, size_t max_cap);
AddrQResult addr_queue_push(AddrQ *aq, int addr, size_t len);
AddrQResult addr_queue_peek(const AddrQ *aq, int *addr, size_t *len);
AddrQResult addr_queue_take(AddrQ *aq, size_t n);
AddrQResult addr_queue_reserve(AddrQ *aq, size_t min_cap);
AddrQResult addr_queue_unsafe_resize(AddrQ *aq, size_t new_cap);
void addr_queue_destroy(AddrQ *aq);

#endif
