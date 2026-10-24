#include <assert.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <errno.h>
#include <limits.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"
#include "tcp_events.h"
#include "client_registry.h"

TCPError process_read_job(
    TCPServer *server,
    ClientData *client,
    int cfd
)
{
    assert(server != NULL);
    assert(client != NULL);

    /*
     * Check is performed inside tcp_server_step
     *
     * I allocate event first because i want to read directly into
     * its data.
     */
    TCPEventDesc ev_desc = tcp_events_alloc_unchecked(
        &server->events
    );

    /*
     * data_index is set in tcp_events_alloc_unchecked
     */
    ev_desc.event->cfd = cfd;

    size_t bytes_limit = server->config.max_read_bytes_per_client_per_step;
    assert(bytes_limit > 0);
    assert(bytes_limit < SIZE_MAX);

    ReadResult read_res = recv_client(
        cfd,
        ev_desc.data_start,
        bytes_limit
    );

    ev_desc.event->data_len = read_res.bytes_read;
    switch (read_res.status) {
        case READ_DRAINED:
            if (read_res.bytes_read == 0) {
                tcp_events_free_unchecked(
                    &server->events,
                    ev_desc.index
                );
            } else {
                ev_desc.event->event_type = TCP_CLIENT_DATA;
            }

            return tcp_error_ok();

        case READ_BUDGET_EXHAUSTED:
            schedule_read(
                server,
                client,
                cfd
            );
            ev_desc.event->event_type = TCP_CLIENT_DATA;
            return tcp_error_ok();

        case READ_CLOSED:
            drop_client_silent(server, cfd);
            ev_desc.event->event_type = TCP_CLIENT_CLOSED;
            return tcp_error_ok();

        case READ_ERR_CLIENT:
            drop_client_silent(server, cfd);
            ev_desc.event->event_type = TCP_CLIENT_ERR_CONN;
            return tcp_error_ok();
            
        case READ_ERR_SYS:
            tcp_events_free_unchecked(
                &server->events,
                ev_desc.index
            );

            return tcp_error_sys(
                TCP_SUBM_NONE,
                TCP_OP_STEP,
                read_res.sys_err
            );

        default:
            assert(!"process_read_job: internal invariant violation");
    }
    
    return tcp_error_ok();
}
