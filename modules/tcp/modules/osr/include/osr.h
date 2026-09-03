#ifndef ORDERED_STREAM_ROUTER_H
#define ORDERED_STREAM_ROUTER_H

#include <stddef.h>

#define OSR_MAX_BYTES (1 << 16)
#define OSR_MAX_DESCRIPTORS (1 << 10)

typedef enum {
    ORS_OK,

    OSR_ERR_INVALID_POINTER,
    OSR_ERR_ZERO_CAP,
    OSR_ERR_TOO_MANY_BYTES,
    OSR_ERR_TOO_MANY_DESCRIPTORS,
    OSR_ERR_ALLOC,
    OSR_ERR_ZERO_STREAM_LEN,
    OSR_ERR_EMPTY
} OSRResult;

/* stream_descriptor is a metadata object for a dedicated queue sector */
static struct stream_descriptor {
    /* n_bytes is number of bytes which belong to target with id `target_id` */
    size_t n_bytes;

    /* addr is an caller defined destionation identifier */
    int addr;
};

/* OrderedStreamRouter is a essentially a queue of address/target-aware byte strings */
typedef struct {
    /* descriptors is a queue of string metadata objects */
    struct stream_descriptor *descriptors;

    /* buf is actual byte string storage */
    unsigned char *buf;

    /* desc_head is the index of the first descriptor in descriptors */
    size_t desc_head;

    /* desc_len is a count of descriptors */
    size_t desc_len;

    /* desc_cap is maximum quantity of descriptors that can be stored without resizing the array */
    size_t desc_cap;

    /* buf_head is the index of the first byte of the first stored string */
    size_t buf_head;

    /* buf_len is a count of stored bytes */
    size_t buf_len;
    
    /* byte_cap is maximum number of bytes that can be stored without resizing the array */
    size_t byte_cap;
} OrderedStreamRouter;

OSRResult osr_init(
    OrderedStreamRouter *osr, 
    size_t desc_cap,
    size_t byte_cap
);

OSRResult osr_push(
    OrderedStreamRouter *osr, 
    const char *stream, 
    size_t len,
    int target_id
);

OSRResult osr_peek_head(
    const OrderedStreamRouter *osr, 
    const char *pstream, 
    size_t *plen,
    int *ptarget_id
);

OSRResult osr_shift(
    OrderedStreamRouter *osr, 
    size_t n
);

void osr_destroy(OrderedStreamRouter *osr);

OSRResult osr_unsafe_reserve_desc(
    OrderedStreamRouter *osr,
    size_t desc_cap
);

OSRResult osr_unsafe_reserve_byte(
    OrderedStreamRouter *osr,
    size_t byte_cap
);

#endif
