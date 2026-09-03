#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include <stddef.h>
#include <netinet/in.h>

#define MAX_SEND_QUEUE_BYTES (1 << 16)

typedef enum {
    TCP_OK,

    TCP_ERR_INVALID_ARGUMENT,
    TCP_ERR_INTERNAL_ALLOC
} TCPResult;

typedef struct {
    TCPResult code;

    /* 
    value of errno in the moment of failure. 
    Will not be set in some cases, like invalid arguments provided to a function.
    */
    int sys_errno;
} TCPStatus;

typedef struct {
    struct sockaddr_in addr;
    int fd; // 0 value means that TCPClient instance is not a valid TCP client, that is empty.
} TCPClient;

/* TCPClientRegistry is responsible for saving new TCP clients data and close current TCP client connections */
typedef struct {
    /* 
    clients is a dynamic direct-address table with client FDs as keys and TCPClient as values.
    Currently it will be resized if the new client's FD will be larger than n_clients and new size will be
    calculated as follows: max(2 * (FD + 1), max_clients). 
    */
    TCPClient *clients;

    /* max_cap is maximum number of connections this server can accept. It can be at most _SO_OPEN_MAX */
    size_t max_cap;

    /* n_clients is current number of connected clients */
    size_t n_clients;
} TCPClientRegistry;

/* 
    tcp_client_reg_init initializes reg with zeroed clients array (client FD = 0) and max_clients.
    RETURNS:
        - TCP_OK
        - TCP_ERR_INVALID_ARGUMENT
        - TCP_ERR_INTERNAL_ALLOC
*/
TCPStatus tcp_client_reg_init(
    TCPClientRegistry *reg, 
    size_t max_clients
);

TCPStatus tcp_client_reg_shutdown(
    TCPClientRegistry *reg
);

struct msg_metadata {
    size_t bytes_to_write;
    int client_fd;
};

/*
    SendQueue is a FIFO storage for bytes, which were not accepted
    by an OS internal TCP send queue and are pending to be sent
*/
typedef struct {
    unsigned char buf[MAX_SEND_QUEUE_BYTES];
    size_t len; // number of written bytes in the queue
    size_t head; // index of the first item in the queue
} SendQueue;
    
typedef struct {
    // ...
    TCPClientRegistry reg;
    struct sockaddr_in addr;
    int fd;
    int backlog; // maximum number of pending connections
} TCPServer;

#endif
