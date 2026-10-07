#include <assert.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <errno.h>
#include <limits.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"
#include "tcp_events.h"

ReadResult read_client(TCPServer *server, int cfd)
{
    assert(server != NULL);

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

    size_t total_received = 0;
    ssize_t bytes_received = 0;

    while (total_received <= bytes_limit) {
        bytes_received = recv(
            cfd,
            ev_desc.data_start,
            bytes_limit - total_received,
            0
        );

        /*
         * SUCCESSFUL READ
         */
        if (bytes_received > 0) {
            total_received += bytes_received;
            continue;
        }

        /*
         * CLIENT CLOSED CONNECTION
         *
         * If client closed connection the allocated event
         * is updated accordingly.
         */
        if (bytes_received == 0) {
            drop_client_silent(server, cfd);
            ev_desc.event->data_len = total_received;
            ev_desc.event->event_type = TCP_CLIENT_CLOSED;
            return (ReadResult) {
                .status = READ_CLOSED,
                .sys_err = 0
            };
        }

        /*
         * ERROR
         */
        if (bytes_received < 0) {
            /*
             * READ DRAINED
             */
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                /*
                 * If no data was read before drain, just remove event completely.
                 */
                if (total_received == 0) {
                    tcp_events_free_unchecked(
                        &server->events,
                        ev_desc.index
                    );
                } else {
                    /*
                     * Otherwise create DATA event.
                     */
                    ev_desc.event->data_len = total_received;
                    ev_desc.event->event_type = TCP_CLIENT_DATA;
                }

                return (ReadResult) {
                    .status = READ_DRAINED,
                    .sys_err = 0
                };
            }

            switch (errno) {
                case EINTR:
                    continue;

                case ECONNRESET:
                case ETIMEDOUT:
                    int sys_err = errno;
                    drop_client_silent(server, cfd);
                    ev_desc.event->data_len = total_received;
                    ev_desc.event->event_type = TCP_CLIENT_ERR_CONN;
                    return (ReadResult) {
                        .status = READ_ERR_CLIENT,
                        .sys_err = sys_err
                    };

                case EBADF:
                case ENOTSOCK:
                case EFAULT:
                    /*
                     * This should not happen.
                     */
                    assert(!"read_client: Internal invariant violation");
                    
                case ENOMEM:
                    /*
                     * In case of critical system error the event
                     * will be saved but with according type and
                     * TCPError will be returned.
                     * I think clien should not be dropped because
                     * later we might implement error recovery.
                     */
                    ev_desc.event->data_len = total_received;
                    ev_desc.event->event_type = TCP_SYS_ERR_NO_MEM;
                    return (ReadResult) {
                        .status = READ_ERR_SYS,
                        .sys_err = errno
                    };
            }
        }
    }

    /*
     * READ BUDGET EXHAUSTED
     */
    ev_desc.event->data_len = total_received;
    ev_desc.event->event_type = TCP_CLIENT_DATA;
    return (ReadResult) {
        .status = READ_BUDGET_EXHAUSTED,
        .sys_err = 0
    };
}
