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

TCPError accept_pending_connections(TCPServer *server)
{
    assert(server != NULL);

    struct sockaddr_in caddr;
    socklen_t clen;
    int cfd;
    ClientRegistryResult cr_res;
    TCPEventsResult ev_res;
    struct epoll_event event = {0};
    int sys_err;
    bool drop_pending = false;
    bool reserve_fd_closed = false;
    TCPError err = tcp_error_no_err();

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
                return err;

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
                case ENFILE: {
                    /*
                     * A scenario where system cannot open another file
                     * descriptor even though the server freed its reserved one.
                     */
                    if (reserve_fd_closed) {
                        return tcp_error_sys_err(server, errno);
                    } else {
                        int epoll_err = errno;
                        close(server->reserve_fd);
                        drop_pending = true;
                        reserve_fd_closed = true;
                        err = tcp_error_sys_err(server, epoll_err);
                        continue;
                    }
                }

                /*
                 * This mustn't happen in real life
                 */
                case EBADF:
                case ENOTSOCK:
                case EOPNOTSUPP:
                default: return tcp_error_sys_err(server, errno);
            }
        }

        if (drop_pending) {
            close(cfd);
            continue;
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
            drop_pending = true;
            err = tcp_error_client_registry_err(server, cr_res);
            continue;
        }

        ev_res = tcp_events_ensure_available(
            &server->events,
            1
        );

        if (ev_res != TCP_EVENTS_OK) {
            close(cfd);
            drop_pending = true;
            err = tcp_error_tcp_events_err(server, ev_res);
            continue;
        }
        
        /*
         * REGISTER EPOLL EVENT 
         */
        event.events = CLIENT_EPOLL_BASE;
        event.data.fd = cfd;
        
        sys_err = epoll_ctl(
            server->ep_fd,
            EPOLL_CTL_ADD,
            cfd,
            &event
        );
        if (sys_err != 0) {
            int epoll_err = errno;
            close(cfd);
            drop_pending = true;
            err = tcp_error_sys_err(server, epoll_err);
            continue;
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
    }

    if (reserve_fd_closed) {
        int fs_err = reopen_reserve_fd(server);
        if (fs_err != 0)
            return tcp_error_sys_err(server, fs_err);
    }

    return tcp_error_no_err();
}
