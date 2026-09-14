#ifndef TCP_SERVER_INTERNALS_H
#define TCP_SERVER_INTERNALS_H

#include <stddef.h>

#include "tcp_server.h"
#include "client_registry.h"

TCPError enqueue_data(
    TCPServer *server,
    ClientData *client,
    const unsigned char *data,
    size_t len
);

TCPError enable_epollout(
    TCPServer *server,
    int cfd
);

void drop_client(
    TCPServer *server,
    int cfd
);

#endif
