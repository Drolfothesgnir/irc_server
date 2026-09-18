#include <stddef.h>
#include <assert.h>

#include "stream_pool.h"
#include "typed_storage.h"

DEFINE_TYPED_STORAGE(OutputStreamStorage, OutputStream)

StreamPoolResult stream_pool_init(
    StreamPool *stream_pool,
    size_t stream_capacity,
    size_t max_stream_capacity
)
{
    /*
     * INIT TYPED STORAGE
     */
    StorageResult res = OutputStreamStorage_init(
        &stream_pool->storage,
        stream_capacity,
        max_stream_capacity
    );

    switch (res) {
        case STORAGE_ALLOC_FAILED:
            return STREAM_POOL_ERR_ALLOC;

        case STORAGE_INVALID_BOUNDS:
            return STREAM_POOL_ERR_INVALID_BOUNDS;

        case STORAGE_OK:
            break;

        default:
            return STREAM_POOL_ERR_INTERNAL;
    }

    stream_pool->free_count = stream_capacity;

    if (stream_capacity == 0) {
        stream_pool->free_head = NO_STREAM;
        return STREAM_POOL_OK;
    }

    /*
     * INITIALIZE FREE STREAM CHAIN; I DON'T KNOW WHY I'M WRITING IT IN ALL CAPS
     */
    stream_pool->free_head = 0;

    for (size_t i = 0; i + 1 < stream_capacity; i++) {
       stream_pool->storage.data[i].next_free = i + 1;
    }

    stream_pool->storage.data[stream_capacity - 1].next_free = NO_STREAM;

    return STREAM_POOL_OK;
}

OutputStream *stream_pool_get_unchecked(
    StreamPool *stream_pool,
    size_t stream_i
)
{
    assert(stream_pool != NULL);
    return OutputStreamStorage_get_unchecked(&stream_pool->storage, stream_i);
}

StreamPoolResult stream_pool_ensure_available(
    StreamPool *stream_pool,
    size_t n_streams
)
{
    if (stream_pool->free_count >= n_streams)
        return STREAM_POOL_OK;

    size_t n_missing = n_streams - stream_pool->free_count;
    size_t old_cap = stream_pool->storage.capacity;

    if (n_missing > stream_pool->storage.max_capacity - old_cap)
        return STREAM_POOL_ERR_MAX_CAPACITY;

    StorageResult res = OutputStreamStorage_ensure_capacity(
        &stream_pool->storage,
        old_cap + n_missing
    );

    switch (res) {
        case STORAGE_OK:
            break;

        case STORAGE_MAX_CAPACITY:
            return STREAM_POOL_ERR_MAX_CAPACITY;

        case STORAGE_ALLOC_FAILED:
            return STREAM_POOL_ERR_ALLOC;

        default:
            return STREAM_POOL_ERR_INTERNAL;
    }

    /*
     * APPEND NEW STREAMS INTO FREE STREAM CHAIN
     */
    size_t i;
    size_t new_cap = stream_pool->storage.capacity;

    for (i = old_cap; i + 1 < new_cap; i++) {
       stream_pool->storage.data[i].next_free = i + 1;
    }

    stream_pool->storage.data[new_cap - 1].next_free = stream_pool->free_head;
    stream_pool->free_head = old_cap;
    stream_pool->free_count += new_cap - old_cap;

    assert(
        (stream_pool->free_count == 0) ==
        (stream_pool->free_head == NO_STREAM)
    );

    return STREAM_POOL_OK;
}

size_t stream_pool_alloc_unchecked(
	StreamPool *stream_pool
)
{
    assert(stream_pool != NULL);
    assert(stream_pool->free_count > 0);
    assert(stream_pool->free_head != NO_STREAM);

    size_t stream_i = stream_pool->free_head;

    stream_pool->free_head = stream_pool->storage.data[stream_i].next_free;

    stream_pool->storage.data[stream_i].len = 0;
    stream_pool->storage.data[stream_i].ref_count = 0;
    stream_pool->storage.data[stream_i].next_free = NO_STREAM;
    stream_pool->free_count--;

    assert(
        (stream_pool->free_count == 0) ==
        (stream_pool->free_head == NO_STREAM)
    );

    return stream_i;
}

void stream_pool_free_unchecked(
    StreamPool *stream_pool,
    size_t stream_i
)
{
    assert(stream_pool != NULL);

    OutputStream *stream = OutputStreamStorage_get_unchecked(
        &stream_pool->storage,
        stream_i
    );

    stream->next_free = stream_pool->free_head;
    stream_pool->free_head = stream_i;
    stream_pool->free_count++;
}

void stream_pool_destroy(
    StreamPool *stream_pool
)
{
    assert(stream_pool != NULL);

    OutputStreamStorage_destroy(&stream_pool->storage);
    stream_pool->free_count = 0;
    stream_pool->free_head = NO_STREAM;
}
