#include <sys/epoll.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stdlib.h>

#include "tcp_server_internals.h"

int establish_epoll_server(
    int port,
    int *pserver_fd,
    int *pepoll_fd
)
{
    int server_fd, epoll_fd, sys_err;
    int opt = 1;

    /*
     * Registering a file descriptor for a TCP socket.
     */
    server_fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (server_fd < 0)
        return errno;

    /*
     * Configuring the socket to represent TCP connection.
     */
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        goto err_cleanup;

    struct sockaddr_in server_addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port = htons(port)
    };
    
    /*
     * Assigning IP and Port to the socket.
     */
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
        goto err_cleanup;

    /*
     * Starting to listen for the incoming connections.
     */
    // should i limit max pending connections?
    if (listen(server_fd, SOMAXCONN) < 0)
        goto err_cleanup;

    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0)
        goto err_cleanup;

    struct epoll_event event;
    event.events = EPOLLIN;
    event.data.fd = server_fd;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &event) < 0)
        goto err_epoll_cleanup;

    return 0;

    err_epoll_cleanup:
        close(epoll_fd);

    err_cleanup:
        sys_err = errno;
        close(server_fd);
        return sys_err;
}
