#ifndef TCP_SERVER_INTERNALS_H
#define TCP_SERVER_INTERNALS_H

#include <stddef.h>
#include <stdbool.h>
#include <sys/epoll.h>

#include "tcp_server.h"
#include "tcp_errors.h"
#include "client_registry.h"

#define CLIENT_EPOLL_BASE (EPOLLIN | EPOLLRDHUP | EPOLLET)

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

/*
 * enable_epollout registers EPOLLOUT event on file descriptor cfd
 * and returns value of errno if the modofication fails.
 */
int enable_epollout(
        TCPServer *server,
        int cfd
        );

/*
 * disable_epoll removes EPOLLOUT event from the file descriptor cfd
 * and returns value of errno if the modification fails.
 */
int disable_epollout(
        TCPServer *server,
        int cfd
        );

/*
 * drop_client_silent removes client data and output refs and closes it's connection.
 *
 * It also removes streams and data for which the client was the only consumer.
 */
void drop_client_silent(
        TCPServer *server,
        int cfd
        );

/*
 * drop_output_ref_unchecked frees OutputRef at index ref_i.
 *
 * If the ref was the only one referencing a stream, then the stream
 * will be freed too.
 */
void drop_output_ref_unchecked(
    TCPServer *server,
    size_t ref_i
);

/*
 * drop_output frees all OutputRefs of the client and corresponding OtputStreams
 * if neccessary.
 */
void drop_output(
    TCPServer *server,
    ClientData *client_data
);

/*
 * consume_output moves client's output cursor by n_bytes changing next read-from position
 * that way.
 *
 * OutputRefs whose output was used completely will be dropped.
 */
void consume_output(
    TCPServer *server,
    int cfd,
    size_t n_bytes
);

#endif
