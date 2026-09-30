#include <assert.h>
#include <stddef.h>
#include <stdbool.h>
#include <sys/epoll.h>
#include <errno.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"
#include "client_registry.h"
#include "io_queue.h"
#include "tcp_events.h"

TCPError tcp_server_step(TCPServer *server)
{
    assert(server != NULL);

    tcp_events_clear(&server->events);

    bool have_work = 
        !ready_queue_is_empty(&server->read_queue) ||
        !ready_queue_is_empty(&server->write_queue);

    int timeout = have_work ? 0 : -1;

    int n_events;
    while (1) {
        n_events = epoll_wait(
                server->ep_fd,
                &server->epoll_events,
                server->config.max_epoll_events,
                timeout
                );

        if (n_events < 0) {
            if (errno == EINTR) continue;

            return tcp_error_epoll_err(server, errno);
        }

        break;
    }

    for (int i = 0; i < n_events; i++) {
        int fd = server->epoll_events[i].data.fd;
        uint32_t mask = server->epoll_events[i].events;

        if (fd == server->server_fd) {
            TCPErr err = accept_pending_connections(server);
            if (tcp_err_is(err))
                return;

            continue;
        }

        ClientData *client = client_registry_find(
                &server->client_registry,
                fd
                );

        if (client == NULL)
            continue;

        if (mask & EPOLLERR) {
            disconnect_client_err(server, client, fd);
            continue; 
        }

        if (mask & (EPOLLIN | EPOLLRDHUP | EPOLLHUP))
            // TODO: io queue capacity should be checked somewhere
            schedule_read(server, client, fd);

        if (mask & EPOLLOUT)
            schedule_write(server, client, fd);
    }

    size_t n_reads = io_queue_len(&server->read_queue);
    size_t n_writes = io_queue_len(&server->write_queue);

    IOJob job;
    ClientData *client;

    for (size_t i = 0; i < n_reads; i++) {
        job = io_queue_pop_front_unchecked(&server->read_queue);
        client = client_registry_find(&server->client_registry, job.cfd);

        if (client == NULL)
            continue;

        if (client->job_status.generation != job.generation)
            continue;

        client->job_status.read_queued = false;

        switch (read_client(server, job.cfd)) {
            case READ_DRAINED:
                continue;

            case READ_BUDGET_EXHAUSTED:
                schedule_read(server, client, job.cfd);
                continue;

            case READ_CLOSED:
                disconnect_client(server, client, job.cfd);
                continue;

            case READ_ERROR:
                disconnect_client_err(server, client, job.cfd);
                continue;
        }
    }

    for (size_t i = 0; i < n_writes; i++) {
        job = io_queue_pop_front_unchecked(&server->write_queue);
        client = client_registry_find(&server->client_registry, job.cfd);

        if (client == NULL)
            continue;

        if (client->job_status.generation != job.generation)
            continue;

        client->job_status.write_queued = false;

        switch (flush_client(server, job.cfd)) {
            case FLUSH_OUTPUT_EMPTY:
                int err = disable_epollout(server, job.cfd);
                if (err != 0)
                    disconnect_client_err(server, client, job.cfd);
        
                continue;

            case FLUSH_WOULD_BLOCK:
                continue;

            case FLUSH_BUDGET_EXHAUSTED:
                schedule_write(server, client, job.cfd);
                continue;

            case FLUSH_ERROR:
                disconnect_client_err(server, client, job.cfd);
                continue;
        }
    }

    return tcp_error_no_err();
}
