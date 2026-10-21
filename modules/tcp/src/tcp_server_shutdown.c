#include <unistd.h>
#include <stdlib.h>
#include <stddef.h>
#include <assert.h>

#include "tcp_server.h"
#include "client_registry.h"
#include "block_arena.h"
#include "stream_pool.h"
#include "ref_pool.h"
#include "tcp_events.h"
#include "io_queue.h"
#include "send_failure_report.h"
#include "send_targets.h"

void tcp_server_shutdown(TCPServer *server)
{
    if (server == NULL)
        return;

    /*
     * Closing all client connections and destroying the client registry.
     *
     * typedef struct {
     *  size_t n_active_clients;
     *  const int *cfds;
     * } ActiveClientsView;
     */
    ActiveClientsView client_view = client_registry_get_active_clients_view_unchecked(
        &server->client_registry
    );

    assert(client_view.n_active_clients == 0 || client_view.cfds != NULL);

    for (size_t i = 0; i < client_view.n_active_clients; i++)
        close(client_view.cfds[i]);

    client_registry_destroy(&server->client_registry);

    /*
     * Destroying the output queue.
     */
    block_arena_destroy(&server->block_arena);
    stream_pool_destroy(&server->stream_pool);
    ref_pool_destroy(&server->ref_pool);

    /*
     * Destroying TCP events.
     */
    tcp_events_destroy(&server->events);

    /*
     * Destroying read/write queues.
     */
    io_queue_destroy(&server->read_queue);
    io_queue_destroy(&server->write_queue);

    /*
     * Destroying send related queues.
     */
    SendFailureReport_destroy(&server->send_report);
    SendTargets_destroy(&server->send_targets);

    /*
     * Freeing system resources.
     */
    free(server->epoll_events);
    server->epoll_events = NULL;

    close(server->epoll_fd);
    server->epoll_fd = -1;

    close(server->server_fd);
    server->server_fd = -1;

    close(server->reserve_fd);
    server->reserve_fd;
}
