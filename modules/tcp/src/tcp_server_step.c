#include <assert.h>
#include <stddef.h>
#include <stdbool.h>
#include <sys/epoll.h>
#include <errno.h>
#include <limits.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"
#include "client_registry.h"
#include "io_queue.h"
#include "tcp_events.h"

TCPError tcp_server_step(TCPServer *server)
{
    assert(server != NULL);

    tcp_events_clear(&server->events);

    assert(server->config.max_epoll_events > 0);
    assert(server->config.max_epoll_events <= INT_MAX);
    /*
     * Correct order - allocations and preparations first and then execution.
     */
    size_t additional = server->config.max_epoll_events;

    /*
     * In theory, number of stale jobs + number of active jobs can overflow max
     * queue capacity, but I expect number of stale jobs to be small.
     * If it will be a problem, I'll need to develop some other way.
     */
    ListResult io_res = io_queue_ensure_available(
        &server->read_queue,
        additional
    );
    if (io_res != LIST_OK)
        return tcp_error_read_queue_err(server, io_res);

    io_res = io_queue_ensure_available(
        &server->write_queue,
        additional
    );
    if (io_res != LIST_OK)
        return tcp_error_write_queue_err(server, io_res);

    /*
     * NOTE: this is very important!
     * so main problem is that when server deliberately stops processing
     * of EPOLLIN/EPOLLOUT before EAGAIN, epoll_wait without timer (-1)
     * will sleep untils something totally new happens, that is program
     * execution starts to entirely depend on whether someone will
     * interact with the server even thoigh the job queues might be full of work
     */
    bool have_work = 
        !ready_queue_is_empty(&server->read_queue) ||
        !ready_queue_is_empty(&server->write_queue);

    int timeout = have_work ? 0 : -1;

    int n_events;
    while (1) {
        n_events = epoll_wait(
                server->ep_fd,
                server->epoll_events,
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
                return err;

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

        /*
         * EPOLL hang up means there still can be something to read
         * but not to write.
         */
        if (mask & EPOLLHUP) {
            schedule_read(server, client, fd);
            continue;
        }
            
        if (mask & (EPOLLIN | EPOLLRDHUP)
            schedule_read(server, client, fd);

        if (mask & EPOLLOUT)
            schedule_write(server, client, fd);
    }

    size_t n_reads = io_queue_len(&server->read_queue);
    size_t n_writes = io_queue_len(&server->write_queue);

    IOJob job;
    ClientData *client;

    assert(n_reads <
        (SIZE_MAX / server->config.max_read_bytes_per_client_per_step));

    /*
     * In worst case scenario each epoll event corresponds
     * to a new data sent by client and each client
     * sent greater or equal than maximum allowed
     * number of readable bytes.
     */
    TCPEventsResult tcpev_res = tcp_events_ensure_available(
        &server->events,
        n_reads,
        n_reads * server->config.max_read_bytes_per_client_per_step
    );
    if (tcpev_res != TCP_EVENTS_OK)
        return tcp_error_tcp_events_err(server, tcpev_res);

    ReadResult read_res;
    for (size_t i = 0; i < n_reads; i++) {
        job = io_queue_pop_front_unchecked(&server->read_queue);
        client = client_registry_find(&server->client_registry, job.cfd);

        if (client == NULL)
            continue;

        if (client->job_status.generation != job.generation)
            continue;

        client->job_status.read_queued = false;

        read_res = read_client(server, job.cfd);
        switch (read_res.status) {
            case READ_DRAINED:
                continue;

            case READ_BUDGET_EXHAUSTED:
                schedule_read(server, client, job.cfd);
                continue;

            case READ_CLOSED:
                continue;

            case READ_ERR_CLIENT:
                continue;

            case READ_ERR_SYS:
                return tcp_error_sys_err(server, read_res.sys_err);
        }
    }

    assert(n_writes <
        (SIZE_MAX / server->config.max_write_bytes_per_client_per_step));

    /*
     * In worst case scenario each attempt to write to a client
     * will produce an error which will have its own event.
     */
    tcpev_res = tcp_events_ensure_slots_available(
        &server->events,
        n_writes
    );
    if (tcpev_res != TCP_EVENTS_OK)
        return tcp_error_tcp_events_err(server, tcpev_res);

    for (size_t i = 0; i < n_writes; i++) {
        job = io_queue_pop_front_unchecked(&server->write_queue);
        client = client_registry_find(&server->client_registry, job.cfd);

        if (client == NULL)
            continue;

        if (client->job_status.generation != job.generation)
            continue;

        client->job_status.write_queued = false;

        switch (flush_client(server, job.cfd)) {
            case FLUSH_OUTPUT_EMPTY: {
                int err = disable_epollout(server, job.cfd);
                if (err != 0)
                    disconnect_client_err(server, client, job.cfd);
        
                continue;
            }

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
