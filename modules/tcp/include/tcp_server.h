/*
 * TCP server is a part of the IRC server which is responsible for receiving
 * data from clients and writing data to clients.
 *
 * Features:
 *  - Data can be sent to one, multiple or all clients
 *    using tcp_server_send, tcp_server_send_multiple and
 *    tcp_server_send_all respectively.
 *
 *  - Each client has read/write budget for one server step to ensure fairness.
 *
 *  - Slow clients can't block other clients.
 *
 *  - Data to be sent is stored until all recepients either receive it or disconnect.
 *
 *  - After one server step, new clients, disconnected clients and sent client data is
 *    stored as TCPEvent list inside events field of the server instance,
 *    but only until the next step.
 *
 *  How it works:
 *  - This server is single-threaded edge-triggered epoll-based. It also maintains
 *    read and write budgets for clients to prevent one or few clients to occupy
 *    all CPU time. Since it's edge-triggered and fair it has its own read and write
 *    queues, where scheduled jobs are listed.
 *
 *  - Core buisness logic is handled inside tcp_server_step. It uses epoll to accept
 *    new clients, schedule reading and writing and append corresponding events to
 *    the server's event list.
 *
 *  - Data sent by client is stored inside of arena of chained byte blocks of same size.
 *    That way each message is stored in proper order and clients to whom that message
 *    is addressed receives everything in proper order. This helps to avoid allocating too
 *    much or too little space and helps to avoid complex flow-control logic. 
 *
 *  - Each data chain is owned by a OutputStream instance. It controls start/end block
 *    index, length of the data and number of clients referencing to it. When stream's
 *    ref count becomes 0, the stream and its data blocks are freed from memory.
 *
 *  - Particular clients own chains of OutputRef instances, with each ref owning an index
 *    to some OutputStream.
 *
 * ...
 *
 */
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
    size_t max_message_size;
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
    size_t read_queue_capacity;
    size_t read_queue_max_capacity;
    size_t write_queue_capacity;
    size_t write_queue_max_capacity;
    size_t send_failure_report_capacity;
    size_t send_failure_report_max_capacity;
    size_t send_targets_capacity;
    size_t send_targets_max_capacity;
    size_t err_desc_capacity;
    size_t err_desc_max_capacity;
    size_t max_send_bytes_per_client_per_step;
    size_t max_read_bytes_per_client_per_step;
    size_t max_message_size;
    size_t max_client_output_size;
    size_t max_epoll_events;
} TCPServerConfig;

typedef struct {
    TCPServerConfig config;
    BlockArena block_arena;
    StreamPool stream_pool;
    RefPool ref_pool;
    ClientRegistry client_registry;
    TCPEvents events;
    SendFailureReport send_report;
    SendTargets send_targets;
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
 *  - If len > 0, data points to at least len readable bytes.
 *
 *  - data may be NULL when len == 0.
 *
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
 *  - If len > 0, data points to at least len readable bytes.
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
 * tcp_server_send_all puts message data into the output queues of the all active clients.
 *
 * It uses current active-client set and therefore can't report CLIENT_NOT_FOUND during
 * normal filtering.
 *
 * For clients whose output limit would be exceeded, no output is
 * enqueued and a SendFailure is pushed into server->send_report instead.
 *
 * The send failure report is considered valid ONLY if this function returns without
 * a TCPError.
 *
 * Clients for which enabling EPOLLOUT fails are reported with SEND_FAILURE_TYPE_EPOLLOUT_FAILED
 * and dropped silently, since their connection is considered unusable.
 *
 * Preconditions:
 *  - server points to a successfully initialized TCPServer whose internal invariants hold.
 *
 *  - If len > 0, data points to at least len readable bytes.
 *
 *  - For every client:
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
TCPError tcp_server_send_all(
        TCPServer *server,
        const unsigned char *data,
        size_t len
        );

void tcp_server_disconnect(
        TCPServer *server,
        int cfd
        );

/*
 * tcp_server_step performs one-time check for pending clients, available reads
 * and writes using epoll.
 * 
 * In case of new client connection, available read from a client or client disconnect
 * due to an epoll error, there will be corresponding TCPEvent added to the server.events list.
 *
 * Every call of tcp_server_step clears current TCPEvent list.
 *
 * In case of TCPError returned, server's event list - server->events - still can contain
 * valid but probably incomplete set of events.
 *
 * Important: Events list contain only valid events and none of them are affected in case
 * error is returned.
 *
 * In case server's IO job queues run out of space or fail to allocate space,
 * corresponding TCPError will be returned.
 *
 * In case of a fatal epoll error during accepting pending connections, corresponding
 * TCPError will be returned.
 *
 * Preconditions:
 *  - server points to a successfully initialized TCPServer whose internal invariants hold.
 *
 *  - server->config.max_epoll_events is greater than 0.
 *
 *  - server->config.max_epoll_events is less than or equal to INT_MAX.
 *
 *  - No other execution context may modify server, the client registry, client output queues,
 *    ref pool, stream pool or block arena while this function is executing.
 */
TCPError tcp_server_step(
        TCPServer *server
        );

void tcp_server_shutdown(
        TCPServer *server
        );

#endif
