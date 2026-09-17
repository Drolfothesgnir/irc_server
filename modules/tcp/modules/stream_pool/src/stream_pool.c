#include <stddef.h>

#include "stream_pool.h"
#include "typed_storage.h"

DEFINE_TYPED_STORAGE(OutputStreamStorage, OutputStream);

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

        case STREAM_POOL_OK:
            stream_pool->
            break;

        default:
            return STREAM_POOL_ERR_INTERNAL;
    }

    /*
     * INITIALIZE FREE STREAM CHAIN; I DON'T KNOW WHY I'M WRITING IT IN ALL CAPS
     */
    stream_pool->free_head = (size_t)0;
    stream_pool->free_count = stream_capacity;

    size_t i;
    for (i = 0; i < stream_capacity - 1; i++) {
       stream_pool->storage.data[i].next_free = i + 1;
    }

    stream_pool->storage.data[stream_capacity - 1].next_free = NO_STREAM;

    return STREAM_POOL_OK;
}

OutpurStream *stream_pool_get_unchecked(
    StreamPool *stream_pool,
    size_t stream_i
)
{
    return OutputStreamStorage_get_unchecked(&stream_pool->storage, stream_i);
}

StreamPoolResult stream_pool_ensure_available(
    StreamPool *stream_pool,
    size_t n_streams
)
{
    size_t old_cap = stream_pool->storage.capacity;

    StorageResult res = OutputStreamStorage_ensure_capacity(
        &stream_pool->storage,
        n_streams
    );

    switch (res) {
        case STORAGE_OK:
            break;

        case STORAGE_MAX_CAPACITY:
            return STREAM_POOL_ERR_OUT_OF_MEM;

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

    stream_pool->free_count += (new_cap - old_cap);

    for (i = old_cap; i < new_cap - 1; i++) {
       stream_pool->storage.data[i].next_free = i + 1;
    }

    stream_pool->storage.data[new_cap - 1].next_free = NO_STREAM;

    return STREAM_POOL_OK;
}

size_t stream_pool_alloc_unchecked(
	StreamPool *stream_pool
)
{
    if (stream_pool->free_count == 0)
        return NO_STREAM;

    size_t stream_i = stream_pool->free_head;

    stream_pool->free_head = stream_pool->storage.data[stream_i].next_free;

    stream_pool->storage.data[stream_i].len = 0;
    stream_pool->storage.data[stream_i].ref_count = 0;
    stream_pool->storage.data[stream_i].next_free = NO_STREAM;

    return stream_i;
}

void stream_pool_free_unchecked(
    StreamPool *stream_pool,
    size_t stream_i
)
{
    OutputStream *stream = OutputStreamStorage_get_unchecked(
        &stream_pool->storage,
        stream_i
    );
    if (stream == NULL)
        return;

    stream->next_free = stream_pool->free_head;
    stream_pool->free_head = stream_i;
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
