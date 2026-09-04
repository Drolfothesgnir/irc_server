#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include <stddef.h>
#include <netinet/in.h>

typedef struct {
    int fd;
    struct sockaddr_in addr;
} TCPClient;

typedef struct {
    TCPClient *clients;
    size_t count;
    size_t capacity;
} TCPClientRegistry;

typedef struct {
    TCPClientRegistry registry;

    struct sockaddr_in addr;

    int fd;
    int backlog;
} TCPServer;


typedef enum {
    TCP_OK,

    TCP_ERR_INVALID_ARGUMENT,
    TCP_ERR_INVALID_PORT,
    TCP_ERR_SOCKET,
    TCP_ERR_SETSOCKOPT,
    TCP_ERR_BIND,
    TCP_ERR_ALLOC,
    TCP_ERR_LISTEN,
    TCP_ERR_ACCEPT,
    TCP_ERR_RECV,
    TCP_ERR_SEND,
    TCP_ERR_INTERNAL
} TCPResult;

typedef struct {
    TCPResult code;
    int sys_errno;
} TCPStatus;

typedef enum {
    TCP_EVENT_CONNECTED,
    TCP_EVENT_DATA,
    TCP_EVENT_DISCONNECTED
} TCPEventType;


typedef struct {
    TCPEventType type;

    int client_fd;

    size_t data_len;
} TCPEvent;


TCPStatus tcp_server_init(
    TCPServer *server,
    int port,
    int backlog,
    size_t max_clients
);

TCPStatus tcp_server_next_event(
    TCPServer *server,
    TCPEvent *event,
    void *buf,
    size_t buf_capacity
);

TCPStatus tcp_server_send(
    TCPServer *server,
    int client_fd,
    const void *data,
    size_t len
);

TCPStatus tcp_server_disconnect(
    TCPServer *server,
    int client_fd
);

void tcp_client_registry_close(TCPClientRegistry *reg);

void tcp_server_shutdown(
    TCPServer *server
);

const char *tcp_result_string(TCPResult result);
#endif
