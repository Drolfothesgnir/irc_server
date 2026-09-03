#include <stddef.h>

#include "ordered_stream_router.h"

OSRResult osr_push(
    OrderedStreamRouter *osr,
    const char *stream,
    size_t len,
    int target_id
) {
//     if (osr == NULL) {
//        return OSR_ERR_INVALID_POINTER;
//     }
// 
//     if (len == 0) {
//         return OSR_ERR_ZERO_STREAM_LEN;
//     }
// 
//     if (osr->desc_len < osr->desc_cap) {
//         osr->descriptors[osr->desc_len].n_bytes = len;
//         osr->descriptors[osr->desc_len].addr = target_id;
//         osr->desc_len++;
//     }
