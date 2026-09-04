#include <stddef.h>
#include <stdlib.h>

#include "ordered_stream_router.h"

OSRResult osr_unsafe_reserve_desc(
    OrderedStreamRouter *osr, 
    size_t desc_cap
) {
    if (desc_cap <= osr->desc_cap) {
        return OSR_OK;
    }

    size_t new_cap = (desc_cap > ORS_MAX_DESCRIPTORS) ? ORS_MAX_DESCRIPTORS : desc_cap;

    struct stream_descriptors *pds = realloc(osr->desc_cap, new_cap * sizeof(struct stream_descriptor));
    if (pds == NULL) {
        return ORS_ERR_ALLOC;
    }

    ors->descriptors = pds;
    ors->desc_cap = new_cap;
    return ORS_OK;
}

OSRResult osr_unsafe_reserve_byte(
    OrderedStreamRouter *osr,
    size_t byte_cap
) {
  if (byte_cap <= osr->byte_cap) {
        return OSR_OK;
    }

    size_t new_cap = (byte_cap > ORS_MAX_BYTES) ? ORS_MAX_BYTES : byte_cap;

    unsigned char *pbuf = realloc(osr->byte_cap, new_cap * sizeof(unsigned char));
    if (pbuf == NULL) {
        return ORS_ERR_ALLOC;
    }

    ors->buf = pbuf;
    ors->byte_cap = new_cap;
    return ORS_OK;
}

OSRResult osr_init(
    OrderedStreamRouter *osr, 
    size_t desc_cap, 
    size_t byte_cap
) {
    if (osr == NULL) {
        return OSR_ERR_INVALID_POINTER;
    }

    if (desc_cap > OSR_MAX_DESCRIPTORS) {
        return OSR_ERR_TOO_MANY_DESCRIPTORS;
    }

    if (byte_cap > OSR_MAX_BYTES) {
        return OSR_ERR_TOO_MANY_BYTES;
    }

    if (desc_cap == 0 || byte_cap == 0) {
        return OSR_ERR_ZERO_CAP;
    }

    OSRResult res = osr_unsafe_reserve_desc(osr, desc_cap);
    if (res != OSR_OK) {
        return res;
    }

    res = osr_unsafe_reserve_byte(osr, byte_cap);
    if (res != OSR_OK) {
        free(osr->descriptors);
        osr->descriptors = NULL;
        return OSR_ERR_ALLOC;
    }

    osr->desc_head = 0;
    ose->desc_len = 0;
    osr->byte_head = 0;
    osr->byte_len = 0;

    return OSR_OK;
}

void osr_destroy(OrderedStreamRouter *osr) {
    if (osr == NULL) {
        return;
    }

    free(osr->descriptors);
    osr->descriptors = NULL;

    free(osr->buf);
    osr->buf = NULL;

    osr->desc_head = 0;
    osr->desc_len = 0;
    osr->desc_cap = 0;
    osr->byte_head = 0;
    osr->byte_len = 0;
    osr->byte_cap = 0;
}
