#include <sys/socket.h>
#include <errno.h>
#include <assert.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <stdbool.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"
#include "client_registry.h"
#include "tcp_events.h"

AccConnResult accept_connection(TCPServer *server)
{
    assert(server != NULL);

    struct sockaddr_in caddr;
    socklen_t clen;
    int cfd;
    ClientRegistryResult cr_res;
    TCPEventsResult ev_res;
    struct epoll_event event = {0};
    int sys_err;

    while (1) {
        clen = sizeof(caddr);
        cfd = accept4(
                server->server_fd,
                (struct sockaddr *)&caddr,
                &clen,
                SOCK_NONBLOCK | SOCK_CLOEXEC
                );

        if (cfd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                return (AccConnResult) {
                    .status = ACC_CONN_NO_CONN,
                        .cr_status = CLIENT_REGISTRY_OK,
                        .tcpev_status = TCP_EVENTS_OK,
                        .sys_err = 0
                };

            switch (errno) {
                case EINTR:
                /*
                 * When client initiated a conenction but then closed it
                 */
                case ECONNABORTED:
                    continue;

                /*
                 * When kernel can't open any more file descriptors
                 * close all pending and return error
                 */
                case EMFILE:
                case ENFILE:
                    return (AccConnResult) {
                        .status = ACC_CONN_ERR_SYS,
                            .cr_status = CLIENT_REGISTRY_OK,
                            .tcpev_status = TCP_EVENTS_OK,
                            .sys_err = errno
                    };

                /*
                 * These errors means internal invariant failure
                 * which should not happen.
                 */
                case EBADF:
                case ENOTSOCK:
                case EOPNOTSUPP:
                    assert(!"accept4(): listening socket invariant violated");
                    return (AccConnResult) {
                        .status = ACC_CONN_ERR_INTERNAL,
                            .cr_status = CLIENT_REGISTRY_OK,
                            .tcpev_status = TCP_EVENTS_OK,
                            .sys_err = errno
                    };

                default:
                    return (AccConnResult) {
                        .status = ACC_CONN_ERR_SYS,
                            .cr_status = CLIENT_REGISTRY_OK,
                            .tcpev_status = TCP_EVENTS_OK,
                            .sys_err = errno
                    };
            }
        }

        break;
    }

    /*
     * PREPARE
     *
     * NOTE: since number of pending clients does not necesserily equal to the
     * number of epoll_events, I should perform reservation here
     */
    cr_res = client_registry_ensure_slot_available(
            &server->client_registry,
            cfd
            );

    if (cr_res != CLIENT_REGISTRY_OK) {
        close(cfd);
        return (AccConnResult) {
            .status = ACC_CONN_ERR_CLIENT_REGISTRY,
                .cr_status = cr_res,
                .tcpev_status = TCP_EVENTS_OK,
                .sys_err = 0
        };
    }

    ev_res = tcp_events_ensure_slots_available(
            &server->events,
            1
            );

    if (ev_res != TCP_EVENTS_OK) {
        close(cfd);
        return (AccConnResult) {
            .status = ACC_CONN_ERR_TCP_EVENTS,
                .cr_status = CLIENT_REGISTRY_OK,
                .tcpev_status = ev_res,
                .sys_err = 0
        };
    }

    /*
     * REGISTER EPOLL EVENT 
     */
    event.events = CLIENT_EPOLL_BASE;
    event.data.fd = cfd;

    sys_err = epoll_ctl(
            server->epoll_fd,
            EPOLL_CTL_ADD,
            cfd,
            &event
            );
    if (sys_err != 0) {
        int epoll_err = errno;
        close(cfd);
        return (AccConnResult) {
            .status = ACC_CONN_ERR_SYS,
                .cr_status = CLIENT_REGISTRY_OK,
                .tcpev_status = TCP_EVENTS_OK,
                .sys_err = epoll_err
        };
    }

    /*
     * PUBLISH
     */
    client_registry_add_unchecked(
            &server->client_registry,
            cfd,
            caddr
            );

    tcp_events_push_unchecked(
            &server->events,
            cfd,
            TCP_CLIENT_CONNECTED,
            NULL,
            0
            );

    return (AccConnResult) {
        .status = ACC_CONN_OK,
            .cr_status = CLIENT_REGISTRY_OK,
            .tcpev_status = TCP_EVENTS_OK,
            .sys_err = 0 
    };

}

