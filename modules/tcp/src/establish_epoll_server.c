#include <assert.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

#include "tcp_server_internals.h"

int establish_epoll_server(
    int port,
    int *pserver_fd,
    int *pepoll_fd
)
{
    assert(pserver_fd != NULL);
    assert(pepoll_fd != NULL);

    int server_fd = -1;
    int epoll_fd = -1;
    int sys_err;

    /*
     * Registering a file descriptor for a TCP socket.
     */
    server_fd = socket(
        AF_INET,
        SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC,
        0
    );
    if (server_fd < 0) {
        sys_err = errno;
        return errno;
    }

    /*
     * Configuring the socket to represent TCP connection.
     */
    int opt = 1;
    if (setsockopt(
        server_fd,
        SOL_SOCKET,
        SO_REUSEADDR,
        &opt,
        sizeof(opt)
        ) < 0) {
        sys_err = errno;
        goto err_cleanup;
    }

    struct sockaddr_in server_addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port = htons(port)
    };
    
    /*
     * Assigning IP and Port to the socket.
     */
    if (bind(
        server_fd, 
        (struct sockaddr *)&server_addr,
        sizeof(server_addr)
        ) < 0) {
        sys_err = errno;
        goto err_cleanup;
    }

    /*
     * Starting to listen for the incoming connections.
     */
    if (listen(server_fd, SOMAXCONN) < 0) {
        sys_err = errno;
        goto err_cleanup;
    }

    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0) {
        sys_err = errno;
        goto err_cleanup;
    }

    struct epoll_event event = {
        .events = EPOLLIN,
        .data.fd = server_fd
    };

    if (epoll_ctl(
        epoll_fd,
        EPOLL_CTL_ADD,
        server_fd,
        &event
        ) < 0) {
        sys_err = errno;
        goto err_epoll_cleanup;
    }

    *pserver_fd = server_fd;
    *pepoll_fd = epoll_fd;

    return 0;

    err_epoll_cleanup:
        close(epoll_fd);

    err_cleanup:
        close(server_fd);
        return sys_err;
}
