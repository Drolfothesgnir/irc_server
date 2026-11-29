#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "io_queue.h"

DEFINE_TYPED_STORAGE(JobStorage, IOJob)

IOQueueResult io_queue_init(
    IOQueue *queue,
    size_t initial_job_capacity,
    size_t max_job_capacity
)
{
    assert(queue != NULL);
    assert(queue->head == 0);
    assert(queue->len == 0);

    StorageResult res = JobStorage_init(
        &queue->storage,
        initial_job_capacity,
        max_job_capacity
    );

    switch (res) {
        case STORAGE_OK:
            return IO_QUEUE_OK;
        case STORAGE_INVALID_BOUNDS:
            return IO_QUEUE_INVALID_BOUNDS;
        case STORAGE_ALLOC_FAILED:
            return IO_QUEUE_ALLOC_FAILED;
        default:
            assert(0 && "io_queue_init: invariant violation");
            abort();
    }
}

void io_queue_destroy(IOQueue *queue)
{
    assert(queue != NULL);

    JobStorage_destroy(&queue->storage);
    queue->head = 0;
    queue->len = 0;
}

size_t io_queue_len(const IOQueue *queue)
{
    assert(queue != NULL);

    return queue->len;
}

IOQueueResult io_queue_ensure_available(IOQueue *queue, size_t additional)
{
    assert(queue != NULL);
    assert(queue->len <= queue->storage.capacity);
    assert(queue->storage.capacity <= queue->storage.max_capacity);
    assert(queue->storage.capacity == 0
           ? queue->head == 0
           : queue->head < queue->storage.capacity);

    size_t old_cap = queue->storage.capacity;

    if (additional <= old_cap - queue->len)
        return IO_QUEUE_OK;

    if (additional > queue->storage.max_capacity - queue->len)
        return IO_QUEUE_MAX_CAPACITY;

    /* Decide BEFORE growing: the definition uses the old capacity. */
    bool wrapped = queue->len > old_cap - queue->head;

    StorageResult res = JobStorage_ensure_capacity(
        &queue->storage, queue->len + additional);

    switch (res) {
        case STORAGE_OK:
            break;
        case STORAGE_ALLOC_FAILED:
            return IO_QUEUE_ALLOC_FAILED;
        default:
            assert(0 && "io_queue_ensure_available: invariant violation");
            abort();
    }

    if (wrapped) {
        size_t delta = queue->storage.capacity - old_cap;
        size_t to_end = old_cap - queue->head;

        /* Source and destination may overlap when delta < to_end. */
        memmove(&queue->storage.data[queue->head + delta],
                &queue->storage.data[queue->head],
                to_end * sizeof(IOJob));

        queue->head += delta;
    }

    return IO_QUEUE_OK;
}

void io_queue_push_back_unchecked(IOQueue *queue, int cfd, uint64_t generation)
{
    assert(queue != NULL);
    assert(queue->len < queue->storage.capacity);
    assert(queue->head < queue->storage.capacity);

    size_t to_end = queue->storage.capacity - queue->head;
    size_t back = (queue->len < to_end)
                  ? queue->head + queue->len
                  : queue->len - to_end;

    IOJob *slot = JobStorage_get_unchecked(&queue->storage, back);
    slot->cfd = cfd;
    slot->generation = generation;

    queue->len++;
}

IOJob io_queue_pop_front_unchecked(IOQueue *queue)
{
    assert(queue != NULL);
    assert(queue->len > 0);
    assert(queue->len <= queue->storage.capacity);
    assert(queue->head < queue->storage.capacity);

    IOJob job = *JobStorage_get_const_unchecked(&queue->storage, queue->head);

    queue->head = (queue->head == queue->storage.capacity - 1)
                  ? 0
                  : queue->head + 1;
    queue->len--;

    return job;
}
