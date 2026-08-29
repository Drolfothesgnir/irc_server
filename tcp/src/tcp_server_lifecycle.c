#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "tcp_server.h"

TCPStatus tcp_server_init(
        TCPServer *server,
        int port,
        int backlog,
        size_t max_clients
        )
{

    if (server == NULL)
        return (TCPStatus) {
            .code = TCP_ERR_INVALID_ARGUMENT
        };

    if (port < 1 || port > 65535)
        return (TCPStatus) {
            .code = TCP_ERR_INVALID_PORT
        };

    if (backlog < 0)
        return (TCPStatus) {
            .code = TCP_ERR_INVALID_ARGUMENT
        };

    if (max_clients == 0)
        return (TCPStatus) {
            .code = TCP_ERR_INVALID_ARGUMENT
        };

    int server_fd;
    struct sockaddr_in server_addr = {0};

    server_fd = socket(
            AF_INET, // means we are going to use IPv4
            SOCK_STREAM, // means we are going TCP
            0
            );

    if (server_fd == -1) {
        return (TCPStatus) {
            .code = TCP_ERR_SOCKET,
                .sys_errno = errno
        };
    }

    // SO_REUSEADDR is meant to tell OS that recently closed address/port can be reused
    // even though some TCP connections related to this address/port may still exist in kernel state
    int reuse = 1;

    if (setsockopt(
                server_fd,
                SOL_SOCKET,
                SO_REUSEADDR,
                &reuse,
                sizeof(reuse)
                ) == -1) {
        int sys_err = errno;
        close(server_fd);

        return (TCPStatus) {
            .code = TCP_ERR_SETSOCKOPT,
                .sys_errno = sys_err
        };
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port); // rearranging port bytes to be usable by net stack
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY); // rearranging IPv4 bytes to be usable by net stack

    if (bind(server_fd,
                (struct sockaddr *)&server_addr,
                sizeof(server_addr)) == -1)
    {
        int sys_err = errno;

        close(server_fd);
        return (TCPStatus) {
            .code = TCP_ERR_BIND,
                .sys_errno = sys_err
        };
    }

    if (listen(server_fd, backlog) == -1) {
        int sys_err = errno;

        close(server_fd);
        return (TCPStatus) {
            .code = TCP_ERR_LISTEN,
                .sys_errno = sys_err
        };
    }

    TCPClientRegistry reg;

    reg.clients = malloc(max_clients * sizeof *reg.clients);
    if (reg.clients == NULL) {
        int sys_err = errno;

        close(server_fd);
        return (TCPStatus) {
            .code = TCP_ERR_ALLOC,
                .sys_errno = sys_err
        };
    }

    reg.capacity = max_clients;
    reg.count = 0;

    server->registry = reg;
    server->addr = server_addr;
    server->fd = server_fd;
    server->backlog = backlog;

    return (TCPStatus) {
        .code = TCP_OK
    };
}

void tcp_client_registry_close(TCPClientRegistry *reg) {
    if (reg == NULL) 
        return;

    // is there such thing as too much defense in C?
    if (reg->clients != NULL) {
        size_t i;
        reg->count = (reg->count <= reg->capacity) ? reg->count : reg->capacity;

        for (i = 0; i < reg->count; i++) {
            TCPClient *c = &reg->clients[i];
            close(c->fd);
        }
    }

    free(reg->clients);
    reg->clients = NULL;
    reg->count = 0;
    reg->capacity = 0;
    return;
} 

void tcp_server_shutdown(TCPServer *server) {
    if (server == NULL)
        return;

    tcp_client_registry_close(&server->registry);
    server->addr = (struct sockaddr_in){0};
    close(server->fd);
    server->fd = -1;
    server->backlog = -1;
}
