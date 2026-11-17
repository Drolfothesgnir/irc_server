#ifndef IO_QUEUE_H
#define IO_QUEUE_H

#include <stdint.h>
#include <stddef.h>

#include "typed_storage.h"

typedef enum {
    IO_QUEUE_OK = 0,
    IO_QUEUE_MAX_CAPACITY,
    IO_QUEUE_ALLOC_FAILED,
    IO_QUEUE_INVALID_BOUNDS
} IOQueueResult;

/*
 * IO QUEUE MODULE CONTRACT
 *
 * DEPENDENCIES:
 *  - The embedded storage object is governed by the
 *    typed_storage module contract.
 *
 *  - All queue operations preserve the storage contract.
 *
 * STATE:
 *  - Every valid queue object satisfies the invariants defined by
 *    its type.
 *
 * ZERO STATE:
 *  - storage is in its zero state as defined by typed_storage.
 *
 *  - len == 0.
 *
 *  - head == 0.
 *
 * QUEUE LAYOUT:
 *  - A queue is considered WRAPPED if:
 *      - len > storage.capacity - head.
 *
 *  - Otherwise, the queue is considered NON-WRAPPED.
 *
 * OPERATIONS:
 *  - All operations preserve the invariants of valid queue objects.
 *
 *  - io_queue_destroy() resets the queue to its zero state.
 *
 * OWNERSHIP:
 *  - Each queue exclusively owns its embedded storage object.
 *
 *  - The embedded storage exclusively owns its allocation according
 *    to the typed_storage module contract.
 *
 *  - The queue does not own the file descriptors referenced
 *    by its jobs.
 *
 *  - Destroying the queue does not close those descriptors.
 *
 * CLIENT RESPONSIBILITIES:
 *  - Clients must preserve queue invariants when
 *    accessing public fields directly.
 *
 *  - Clients must not independently destroy or
 *    reinitialize the embedded storage object.
 */

typedef struct {
    uint64_t generation;
    int cfd;
} IOJob;

DECLARE_TYPED_STORAGE(JobStorage, IOJob)

/*
 * INVARIANT:
 *  - storage satisfies the invariants defined by 
 *    the typed_storage module.
 *
 *  - len <= storage.capacity.
 *
 *  - If storage.capacity == 0:
 *      - head == 0.
 *
 *  - Otherwise:
 *      - head < storage.capacity.
 *
 *  - If the queue is NON-WRAPPED:
 *      - Jobs in [head, head + len) are initialized.
 *
 *  - If the queue is WRAPPED:
 *      - Jobs in [head, storage.capacity) are initialized.
 *
 *      - Jobs in [0, E) are initialized,
 *        where E = len - (storage.capacity - head).
 *
 *    // The queue is simply a circular buffer and this complex
 *    // index arithmetic is performed to avoid size_t overflow.
 */
typedef struct {
    JobStorage storage;
    size_t head;
    size_t len;
} IOQueue;

/*
 * NOTATION:
 *  - head == queue->head.
 *
 *  - len == queue->len.
 *
 *  - capacity == queue->storage.capacity.
 *
 * PRE:
 *  - queue points to a valid, readable, writable IOQueue object.
 *
 * POST (IO_QUEUE_OK):
 *  - len == old(len).
 *
 *  - capacity >= old(capacity).
 *
 *  - capacity - len >= additional.
 *
 *  - All existing jobs and their logical FIFO order are preserved.
 *
 *  - queue->storage.max_capacity == old(queue->storage.max_capacity).
 *
 *  - If storage growth was performed:
 *      - Any pointers into old(queue->storage.data) become invalid.
 *
 *      - If initially WRAPPED:
 *          - Shift jobs in [old(head), old(capacity))
 *            right by delta_C = capacity - old(capacity).
 *
 *          - head == old(head) + delta_C.
 *
 *      - Otherwise:
 *          - head == old(head).
 *
 *  - If no storage growth is needed:
 *      - The entire queue remains unchanged.
 *
 *      - No memory is allocated or freed.
 *
 *      - All previously valid pointers remain valid.
 *
 * POST (IO_QUEUE_MAX_CAPACITY):
 * POST (IO_QUEUE_ALLOC_FAILED):
 *  - The entire queue remains unchanged.
 *
 *  - No memory is allocated or freed.
 *
 *  - All previously valid pointers into queue remains valid.
 *
 * RESULT (in priority order):
 *  - If additional <= capacity - len:
 *      - returns IO_QUEUE_OK.
 *
 *  - If additional > queue->storage.max_capacity - len:
 *      - returns IO_QUEUE_MAX_CAPACITY.
 *
 *  - Otherwise, the result corresponds to JobStorage_ensure_capacity:
 *      - STORAGE_ALLOC_FAILED -> IO_QUEUE_ALLOC_FAILED.
 *
 *      - STORAGE_OK -> IO_QUEUE_OK.
 */
IOQueueResult io_queue_ensure_available(
    IOQueue *queue,
    size_t additional
);

#endif
