#ifndef STREAM_POOL_H
#define STREAM_POOL_H

#include <stddef.h>
#include <stdint.h>

#include "typed_storage.h"

#define NO_STREAM SIZE_MAX

/*
 * OutputStream owns chain of data blocks. One stream can reference only one data chain.
 * Stream must be destroyed and data freed only when ref_count becomes 0.
 * Unallocated OutputStreams form a chain for faster allocation/freeing.
 */
typedef struct {
    /*
     * head_block is an index of the first data block in the chain.
     */
    size_t head_block;

    /*
     * tail_block is an index of the last data block in the chain.
     */
    size_t tail_block;

    /*
     * len is a total number of bytes in the data chain.
     */
    size_t len;

    /*
     * ref_count is a number of consumers of the data.
     */
    size_t ref_count;

    /*
     * next_free is an index of the next unallocated OutputStream in stream arena.
     * It's equal to NO_STREAM in case this OutputStream is allocated or there are no free stream left.
     */
    size_t next_free;
} OutputStream;

/*
 * reusing generic typed storage
 */
DECLARE_TYPED_STORAGE(OutputStreamStorage, OutputStream)

/*
 * StreamPool owns arena of OutputStreams and maintains allocation and freeing of streams.
 */
typedef struct {
    OutputStreamStorage storage;

    /*
     * free_head is the index of the first unallocated OutputStream in stream arena.
     * It will equal NO_STREAM in case there are no free OutputStreams left.
     */
    size_t free_head;

    /*
     * free_count is a number of unallocated OutputStreams at the moment.
     */
    size_t free_count;
} StreamPool;

typedef enum {
    STREAM_POOL_OK,
    STREAM_POOL_ERR_MAX_CAPACITY,
    STREAM_POOL_ERR_ALLOC,
    STREAM_POOL_ERR_INVALID_BOUNDS,
    STREAM_POOL_ERR_INTERNAL,
} StreamPoolResult;

/*
 * stream_pool_init allocates number of free OutputStream equal to stream_capacity 
 * inside stream_pool.
 * The maximum number of OtputStreams allocated is at most max_stream_capacity.
 *
 * Returns:
 *  - STREAM_POOL_ERR_ALLOC - when malloc syscall fails.
 *  - STREAM_POOL_ERR_INVALID_BOUNDS - when stream_capacity is greater than max_stream_capacity.
 *  - STREAM_POOL_ERR_INTERNAL - when some other unexpected error occured.
 *  - STREAM_POOL_OK
 */
StreamPoolResult stream_pool_init(
        StreamPool *stream_pool,
        size_t stream_capacity,
        size_t max_stream_capacity
        );

/*
 * stream_pool_get_unchecked returns a pointer to the OutputStream on index stream_i.
 *
 * Precondition:
 *     stream_pool != NULL
 *     stream_i < storage.capacity
 *
 * Violating these preconditions is a programming error.
 */ 
OutputStream *stream_pool_get_unchecked(
        StreamPool *stream_pool,
        size_t stream_i
        );

/*
 * stream_pool_ensure_available checks if there are at least n_stream unallocated
 * OutputStream available in the pool and allocates the missing ones if needed.
 *
 * Returns:
 *  - STREAM_POOL_ERR_MAX_CAPACITY - when maximum number of streams is reached.
 *  - STREAM_POOL_ERR_ALLOC - when realloc syscall failed.
 *  - STREAM_POOL_ERR_INTERNAL - when some other unexpected error occured.
 *  - STREAM_POOL_OK
 */
StreamPoolResult stream_pool_ensure_available(
        StreamPool *stream_pool,
        size_t n_streams
        );

/*
 * stream_pool_alloc_unchecked allocates a new OutputStream from the chain of 
 * free streams and returns it's index in the arena.
 * Consistent capacity, max_capacity and valid index are expected.
 *
 * Preconditions:
 *   stream_pool != NULL
 *   stream_pool->free_count > 0
 *   stream_pool->free_head != NO_STREAM
 *
 * Usually guaranteed by a successful
 * stream_pool_ensure_available().
 */
size_t stream_pool_alloc_unchecked(
        StreamPool *stream_pool
        );

/*
 * stream_pool_free_unchecked frees an OutputStream by making it part of the free chain.
 * Consistent capacity, max_capacity and valid index are expected.
 *
 * Preconditions:
 *   stream_pool != NULL
 *   stream_i < stream_pool->storage.capacity
 *   stream_i currently refers to an allocated OutputStream
 */
void stream_pool_free_unchecked(
        StreamPool *stream_pool,
        size_t stream_i
        );

/*
 * stream_pool_destroy releases all memory from OutputStream arena and
 * change stream_pool's field values to zero/empty ones.
 */
void stream_pool_destroy(
        StreamPool *stream_pool
        );

#endif
