#include <sys/epoll.h>
#include <errno.h>

#include "tcp_server_internals.h"

int enable_epollout(
        TCPServer *server,
        int cfd
        )
{
    assert(server != NULL);

    struct epoll_event event = {0};

    event.events = CLIENT_EPOLL_BASE | EPOLLOUT;
    event.data.fd = cfd;

    if(epoll_ctl(
                server->epoll_fd,
                EPOLL_CTL_MOD,
                cfd,
                &event
                ) == -1)
    {
        return errno;
    }

    return 0;
}

int disable_epollout(
        TCPServer *server,
        int cfd
        )
{
    assert(server != NULL);

    struct epoll_event event = {0};

    event.events = CLIENT_EPOLL_BASE;
    event.data.fd = cfd;

    if(epoll_ctl(
                server->epoll_fd,
                EPOLL_CTL_MOD,
                cfd,
                &event
                ) == -1)
    {
        return errno;
    }

    return 0;
}
