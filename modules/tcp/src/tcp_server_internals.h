#ifndef TCP_SERVER_INTERNALS_H
#define TCP_SERVER_INTERNALS_H

#include <stddef.h>
#include <stbool.h>

#include "tcp_server.h"
#include "tcp_errors.h"
#include "client_registry.h"

/*
 * send_prepare ensures there are enough space inside
 * ref pool, stream_pool and block arena for n_targets clients
 * data_len bytes of data.
 *
 * Should be used only inside other TCP methods.
 */
TCPError send_prepare(
    TCPServer *server,
    size_t n_targets,
    size_t data_len,
    TCPOperation op
);

/*
 * send_construct writes data into block arena and stream pool
 * and fills corresponding metadata pointers.
 *
 * Should be used only inside other TCP methods.
 */
void send_construct(
    TCPServer *server,
    const unsigned char *data,
    size_t len,
    size_t *phead_block,
    size_t *ptail_block,
    size_t *pstream_i
);

/*
 * send_publish append reference to a stream to the client's ref chain.
 *
 * Should be used only inside other TCP methods.
 */
void send_publish(
    TCPServer *server,
    ClientData *client_data,
    bool was_empty,
    size_t stream_i,
    size_t head_block
);

int enable_epollout(
    TCPServer *server,
    int cfd
);

void drop_client_silent(
    TCPServer *server,
    int cfd
);

#endif
