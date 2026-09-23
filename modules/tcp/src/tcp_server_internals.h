#ifndef TCP_SERVER_INTERNALS_H
#define TCP_SERVER_INTERNALS_H

#include <stddef.h>
#include <stdbool.h>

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
 * and returns stream index.
 *
 * Should be used only inside other TCP methods.
 */
size_t send_construct(
        TCPServer *server,
        const unsigned char *data,
        size_t len
        );

/*
 * send_publish append reference to a stream to the client's ref chain and
 * returns true if client's output queue was empty.
 *
 * Should be used only inside other TCP methods.
 */
bool send_publish(
        TCPServer *server,
        ClientData *client_data,
        size_t stream_i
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
