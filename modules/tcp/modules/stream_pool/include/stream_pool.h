#ifndef STREAM_POOL_H
#define STREAM_POOL_H

#include <stddef.h>
#include <stdint.h>

#include "typed_storage.h"

#define NO_STREAM SIZE_MAX

typedef struct {
    size_t head_block;
    size_t tail_block;
    size_t len;
    size_t ref_count;
    size_t next_free
} OutputStream;

DECLARE_TYPED_STORAGE(OutputStreamStorage, OutputStream);

typedef struct {
    OutputStreamStorage storage;
    size_t free_head;
    size_t free_count;
} StreamPool;

typedef enum {
    STREAM_POOL_OK,
    STREAM_POOL_ERR_OUT_OF_MEM,
    STREAM_POOL_ERR_ALLOC,
    STREAM_POOL_ERR_INTERNAL,
    STREAM_POOL_ERR_NO_FREE
} StreamPoolResult;

StreamPoolResult stream_pool_init(
        StreamPool *stream_pool,
        size_t stream_capacity,
        size_t max_stream_capacity
        );

OutputStream *stream_pool_get_unchecked(
        StreamPool *stream_pool,
        size_t stream_i
        );

StreamPoolResult stream_pool_ensure_available(
        StreamPool *stream_pool,
        size_t n_streams
        );

size_t stream_pool_alloc_unchecked(
        StreamPool *stream_pool
        );

void stream_pool_free_unchecked(
        StreamPool *stream_pool,
        size_t stream_i
        );

void stream_pool_destroy(
        StreamPool *stream_pool
        );

#endif
