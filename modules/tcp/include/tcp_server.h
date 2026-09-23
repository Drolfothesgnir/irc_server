#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include <stddef.h>

#include "block_arena.h"
#include "stream_pool.h"
#include "ref_pool.h"
#include "client_registry.h"
#include "tcp_events.h"
#include "send_targets.h"
#include "send_failure_report.h"
#include "tcp_errors.h"

typedef struct {
    size_t max_pending_bytes_per_client;
    size_t block_arena_block_size;
    size_t block_arena_capacity;
    size_t block_arena_max_capacity;
    size_t stream_pool_capacity;
    size_t stream_pool_max_capacity;
    size_t ref_pool_capacity;
    size_t ref_pool_max_capacity;
    size_t client_registry_clients_capacity;
    size_t client_registry_active_capacity;
    size_t client_registry_max_clients;
    size_t events_events_capacity;
    size_t events_events_max_capacity;
    size_t events_data_capacity;
    size_t events_data_max_capacity;
    size_t err_desc_capacity;
    size_t err_desc_max_capacity;
    size_t max_send_bytes_per_client;
} TCPServerConfig;

typedef struct {
    TCPServerConfig config;
    BlockArena block_arena;
    StreamPool stream_pool;
    RefPool ref_pool;
    ClientRegistry reg;
    TCPEvents events;
    char *err_desc;
    int ep_fd;
    int server_fd;
} TCPServer;

TCPError tcp_server_init(
        TCPServer *server,
        TCPServerConfig config
        );
/*
 * tcp_server_send puts message data into the output queue of the client with file
 * descriptor cfd.
 *
 * If client is missing or client's output limit would be exceeded, no output is
 * enqueued and a corresponding TCPError is returned.
 *
 * If EPOLLOUT enabling fails the client is dropped, since their connection is
 * considered unsuable.
 *
 * Preconditions:
 *  - server points to a successfully initialized TCPServer whose internal invariants hold.
 * 
 *  _ For every registered client:
 *
 *      client->output.bytes_pending <= server->config.max_pending_bytes_per_client
 *
 *  - The client's output queue invariants hold; in particular:
 *
 *      bytes_pending == 0 => ref_head == NO_REF && ref_tail == NO_REF
 *
 *      bytes_pending > 0 => ref_head != NO_REF && ref_tail != NO_REF
 *
 *  - No other execution context may modify server, the client registry, client output queues,
 *    ref pool, stream pool or block arena while this function is executing.
 */
TCPError tcp_server_send(
        TCPServer *server,
        int cfd,
        const unsigned char *data,
        size_t len
        );

/*
 * tcp_server_send_multiple puts message data into the output queues of clients listed
 * in fds.
 *
 * For missing clients and clients whose output limit would be exceeded, no output is
 * enqueued and a SendFailure is pushed into server->send_report instead.
 *
 * The send failure report is considered valid ONLY if this function returns without
 * a TCPError.
 *
 * Clients for which enabling EPOLLOUT fails are reported with SEND_FAILURE_TYPE_EPOLLOUT_FAILED
 * and dropped silently, since their connection is considered unusable.
 *
 * This function does NOT deduplicate fds. The caller must provide unique file descriptors.
 * Passing duplicate descriptors violates the function contract and may cause incorrect
 * output accounting or queue corruption.
 *
 * Preconditions:
 *  - server points to a successfully initialized TCPServer whose internal invariants hold.
 *
 *  - If n_fds > 0, fds points to an array containing at least n_fds readable int objects.
 *
 *  - The first n_fds elements of fds are unique.
 *
 *  _ For every registered client:
 *
 *      client->output.bytes_pending <= server->config.max_pending_bytes_per_client
 *
 *  - The client's output queue invariants hold; in particular:
 *
 *      bytes_pending == 0 => ref_head == NO_REF && ref_tail == NO_REF
 *
 *      bytes_pending > 0 => ref_head != NO_REF && ref_tail != NO_REF
 *
 *  - No other execution context may modify server, the client registry, client output queues,
 *    ref pool, stream pool or block arena while this function is executing.
 *
 * Notes:
 *  - fds may contain descriptors that are not in the client registry.
 *    These are normal per-client failures, not precondition violations.
 *
 *  - fds may be NULL when n_fds == 0.
 *  - data may be NULL when len == 0.
 */
TCPError tcp_server_send_multiple(
        TCPServer *server,
        const int *fds,
        size_t n_fds,
        const unsigned char *data,
        size_t len
        );

/*
 * tcp_server_send_all does exactly what tcp_server_send_multiple but with internal list of
 * active users as fds list.
 */
TCPError tcp_server_send_all(
        TCPServer *server,
        const unsigned char *data,
        size_t len
        );

TCPError tcp_server_disconnect(
        TCPServer *server,
        int cfd
        );

TCPError tcp_server_wait_for_events(
        TCPServer *server
        );

void tcp_server_shutdown(
        TCPError *server
        );

#endif
