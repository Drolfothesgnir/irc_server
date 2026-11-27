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
 *  - All queue operations preserve the storage the invariants of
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
 *  - All operations perserve existing jobs and their
 *    logical FIFO order. 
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
 * PRE:
 *  - queue points to a valid, readable, writable IOQueue object.
 *    whose invariants hold.
 *
 * POST (IO_QUEUE_OK):
 *  - len == old(len).
 *
 *  - capacity >= old(capacity).
 *
 *  - capacity - len >= additional.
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
 *  - No allocation owned by the queue is released or replaced.
 *
 *  - All previously valid pointers into queue->storage.data
 *    remain valid.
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

/*
 * NOTATION:
 *  - head == queue->head.
 *
 *  - len == queue->len.
 *
 *  - capacity == queue->storage.capacity.
 *
 *  - max_capacity == queue->max_capacity.
 *
 * PRE:
 *  - queue points to a valid, readable, writable IOQueue object.
 *    whose invariants hold.
 *
 *  - len < capacity.
 *
 * POST:
 *  - len == old(len) + 1.
 *
 *  - capacity == old(capacity).
 *
 *  - max_capacity == old(max_capacity).
 *
 *  - head == old(head).
 *
 *  - All previously valid pointers into queue->storage.data
 *    remain valid.
 *
 *  - If old(len) >= old(capacity) - old(head):
 *      - Job data slots in [head, capacity) remain unchanged.
 *
 *      - Job data slots in [0, E) remain unchanged,
 *        where E = old(len) - (old(capacity) - old(head)).
 *      
 *      - queue->storage.data[E].cfd == cfd.
 *
 *      - queue->storage.data[E].generation == generation.
 *
 *  - Otherwise:
 *      - Job data slots in [old(head), E)
 *        remain unchanged, where E = old(head) + old(len).
 *
 *      - queue->storage.data[E].cfd == cfd.
 *
 *      - queue->storage.data[E].generation == generation.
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
 *  - max_capacity == queue->storage.max_capacity.
 *
 * PRE:
 *  - queue points to a readable, writable IOQueue object,
 *    whose invariants hold.
 *
 *  - len > 0.
 *
 * POST:
 *  - len == old(len) - 1.
 *
 *  - capacity == old(capacity).
 *
 *  - max_capacity == old(max_capacity).
 *
 *  - All previously valid pointers into queue->storage.data
 *    remain valid.
 *
 *  - If old(head) == capacity - 1:
 *      - head == 0.
 *
 *      - Job data slots in [0, old(len) - 1) remain unchanged.
 *
 *      - Job data slots in [old(len) - 1, capacity) are writable.
 *
 *  - Otherwise, if queue is WRAPPED:
 *      - head == old(head) + 1.
 *
 *      - Job data slots in [old(head) + 1, capacity)
 *        remain unchanged.
 *
 *      - Job data slots in [0, E) remain unchanged,
 *        where E = old(len) - (capacity - old(head)).
 *
 *      - Job data slots in [E, old(head) + 1) are writable.
 *
 *  - Otherwise:
 *      - head == old(head) + 1.
 *
 *      - Job data slots in [old(head) + 1, old(head) + old(len))
 *        remain unchanged.
 *
 *      - Job data slots in [0, old(head) + 1) are writable.
 *
 *      - Job data slots in [old(head) + old(len), capacity)
 *        are writable.
 *
 * RESULT:
 *  - Returns a copy of an IOJob object in
 *    queue->storage.data[old(head)].
 */
IOJob io_queue_pop_front_unchecked(
    IOQueue queue
);

/*
 * PRE:
 *  - queue is read-only pointer to a readable IOQueue object,
 *    whose invariants hold.
 *
 * POST:
 *  - queue remain unchanged.
 *
 *  - If queue->storage.data != NULL:
 *      - The allocation remain unmodified.
 *
 * RESULT:
 *  - Returns queue->len.
 */
size_t io_queue_len(
    const IOQueue *queue
);

#endif
