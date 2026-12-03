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
 *  - All queue operations preserve the invariants of
 *    the embedded storage object.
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
 *  - A queue object must not be copied by value, except to transfer
 *    ownership: after copying *src into a zero-state *dst, *src must
 *    immediately be reset to ZERO STATE (storage in zero state,
 *    len == 0 and head == 0).
 *    Pointers into the allocation remain valid.
 *
 *  - The queue does not own the file descriptors referenced
 *    by its jobs.
 *
 *  - Destroying the queue does not close those descriptors.
 *
 * CLIENT RESPONSIBILITIES:
 *  - The client must:
 *      - not call any JobStorage_* methods on the embedded storage;
 *        use the io_queue_* functions.
 *
 *  - Exception: ownership transfer, as described in OWNERSHIP,
 *    requires resetting the source fields directly.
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
 * PRE:
 *  - queue must point to a readable, writable IOQueue object
 *    in zero state.
 *
 * POST (IO_QUEUE_OK):
 *  - queue->len == 0.
 *
 *  - queue->head == 0.
 *
 *  - queue->storage satisfies the STORAGE_OK
 *    postconditions of JobStorage_init().
 *
 * POST (IO_QUEUE_INVALID_BOUNDS):
 * POST (IO_QUEUE_ALLOC_FAILED):
 *  - queue remains in zero state.
 *
 *  - No memory is allocated or freed.
 *
 * RESULT:
 *  - STORAGE_OK             -> IO_QUEUE_OK.
 *  - STORAGE_INVALID_BOUNDS -> IO_QUEUE_INVALID_BOUNDS.
 *  - STORAGE_ALLOC_FAILED   -> IO_QUEUE_ALLOC_FAILED.
 */
IOQueueResult io_queue_init(
    IOQueue *queue,
    size_t initial_job_capacity,
    size_t max_job_capacity
);

/*
 * The operation is idempotent.
 *
 * PRE:
 *  - queue is valid, readable, writable IOQueue object, whose
 *    invariants hold.
 *
 * POST:
 *  - queue is in ZERO STATE.
 *
 *  - If old(queue->storage.data) != NULL:
 *      - The allocation is freed.
 *
 *      - all previously obtained pointers into that allocation
 *        become invalid.
 */
void io_queue_destroy(
    IOQueue *queue
);

/*
 * NOTATION:
 *  - head == queue->head.
 *
 *  - len == queue->len.
 *
 *  - capacity == queue->storage.capacity.
 *
 *  - delta == capacity - old(capacity).
 *
 *  - data == queue->storage.data.
 *
 *  - E == old(len) - (old(capacity) - old(head)), the number of
 *    jobs stored at the start of the buffer when the old queue is
 *    wrapped.
 *
 * PRE:
 *  - queue points to a valid, readable, writable IOQueue object,
 *    whose invariants hold.
 *
 * POST (IO_QUEUE_OK):
 *  - len == old(len).
 *
 *  - capacity - len >= additional.
 *
 *  - queue->storage.max_capacity == old(queue->storage.max_capacity).
 *
 *  - If additional <= old(capacity) - old(len):
 *      - The entire queue remains unchanged.
 *
 *      - No memory is allocated or freed.
 *
 *  - Otherwise (growth):
 *      - capacity > old(capacity).
 *
 *      - Any pointers into old(queue->storage.data) become invalid.
 *
 *      - If the old queue was WRAPPED:
 *          - head == old(head) + delta.
 *
 *          - For each slot s in [old(head), old(capacity)):
 *              - data[s + delta] == old(data[s]).
 *
 *          - For each slot s in [0, E):
 *              - data[s] == old(data[s]).
 *
 *      - Otherwise:
 *          - head == old(head).
 *
 *          - For each slot s in [old(head), old(head) + old(len)):
 *              - data[s] == old(data[s]).
 *
 * POST (IO_QUEUE_MAX_CAPACITY):
 * POST (IO_QUEUE_ALLOC_FAILED):
 *  - The entire queue remains unchanged.
 *
 *  - No memory is allocated or freed.
 *
 * RESULT (in priority order):
 *  - If additional <= old(capacity) - old(len):
 *      - returns IO_QUEUE_OK.
 *
 *  - If additional > queue->storage.max_capacity - old(len):
 *      - returns IO_QUEUE_MAX_CAPACITY.
 *
 *  - Otherwise, the result corresponds to JobStorage_ensure_capacity():
 *      - STORAGE_ALLOC_FAILED -> IO_QUEUE_ALLOC_FAILED.
 *
 *      - STORAGE_OK -> IO_QUEUE_OK.
 */
IOQueueResult io_queue_ensure_available(
    IOQueue *queue,
    size_t additional
);

/*
 * NOTATION:
 *  - head == queue->head.
 *
 *  - len == queue->len.
 *
 *  - capacity == queue->storage.capacity.
 *
 *  - back == the slot just after the last job:
 *      - back == old(head) + old(len)
 *                if old(len) < capacity - old(head),
 *
 *      - back == old(len) - (capacity - old(head))
 *                otherwise.
 *
 * PRE:
 *  - queue points to a valid, readable, writable IOQueue object,
 *    whose invariants hold.
 *
 *  - len < capacity.
 *
 * POST:
 *  - len == old(len) + 1.
 *
 *  - head == old(head).
 *
 *  - All queue->storage fields remain unchanged.
 *
 *  - No memory is allocated or freed.
 *
 *  - queue->storage.data[back].cfd == cfd.
 *
 *  - queue->storage.data[back].generation == generation.
 *
 *  - No other job slots are written.
 *
 *  - FIFO order of the existing jobs is preserved.
 */
void io_queue_push_back_unchecked(
    IOQueue *queue,
    int cfd,
    uint64_t generation
);

/*
 * NOTATION:
 *  - head == queue->head.
 *
 *  - len == queue->len.
 *
 *  - capacity == queue->storage.capacity.
 *
 * PRE:
 *  - queue points to a readable, writable IOQueue object
 *    whose invariants hold.
 *
 *  - queue->len > 0.
 *
 * POST:
 *  - len == old(len) - 1.
 *
 *  - head == (old(head) == capacity - 1) ? 0 : old(head) + 1.
 *
 *  - No job slots are written.
 *
 *  - All storage fields remain unchanged.
 *
 *  - No memory is allocated or freed.
 *
 *  - FIFO order of the remaining jobs is preserved.
 *
 * RESULT:
 *  - Returns a copy of old(queue->storage.data[old(head)]).
 */
IOJob io_queue_pop_front_unchecked(
    IOQueue *queue
);

/*
 * PRE:
 *  - queue is read-only pointer to a readable IOQueue object,
 *    whose invariants hold.
 *
 * POST:
 *  - Nothing is modified.
 *
 * RESULT:
 *  - Returns queue->len.
 */
size_t io_queue_len(
    const IOQueue *queue
);

#endif
