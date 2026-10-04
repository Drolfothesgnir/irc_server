#include <assert.h>
#include <sys/socket.h>
#include <stddef.h>
#include <errno.h>
#include <stdbool.h>
#include <unistd.h>

#include "tcp_server_internals.h"

int drop_pending_connections(TCPServer *server)
{
    assert(server != NULL);

    int cfd;
    bool reserve_fd_closed = false;
    
    while (1) {
        clen = sizeof(caddr);
        cfd = accept4(
            server->server_fd,
            NULL,
            NULL,
            SOCK_NONBLOCK | SOCK_CLOEXEC
        );

        if (cfd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                break;

            switch (errno) {
                case EINTR:
                case ECONNABORTED:
                    continue;

                case EMFILE:
                case ENFILE: {
                    if (reserve_fd_closed) {
                        /*
                         * If system refuses to open new FD
                         * there is no point in reopening
                         * reserve_fd
                         */
                        return errno;
                    } else {
                        close(server->reserve_fd);
                        server->reserve_fd = -1;
                        reserve_fd_closed = true;
                        continue;
                    }
                }

                /*
                 * This should not happen
                 */
                case EBADF:
                case ENOTSOCK:
                case EOPNOTSUPP:
                default:
                    return errno;
            }
        }

        close(cfd);
    }

    if (reserve_fd_closed) {
        int sys_err = reopen_reserve_fd(server);
        if (sys_err != 0)
            return sys_err;
    }

    return 0;
}
