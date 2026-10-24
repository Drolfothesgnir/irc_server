#include <assert.h>

#include "tcp_server.h"
#include "client_registry.h"
#include "io_queue.h"

void schedule_read(
    TCPServer *server,
    ClientData *client,
    int cfd
)
{
    assert(server != NULL);
    assert(client != NULL);

    /*
     * Each client can be represented in IO queues only once.
     */
    assert(!client->job_status.read_queued);

    io_queue_push_unchecked(
        &server->read_queue,
        cfd,
        client->job_status.generation
    );
}

void schedule_write(
    TCPServer *server,
    ClientData *client,
    int cfd
)
{
    assert(server != NULL);
    assert(client != NULL);

    /*
     * Each client can be represented in IO queues only once.
     */
    assert(!client->job_status.write_queued);

    io_queue_push_unchecked(
        &server->write_queue,
        cfd,
        client->job_status.generation
    );
}
