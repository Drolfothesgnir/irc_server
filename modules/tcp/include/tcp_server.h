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
 *  - Events like "client send data" or "client disconnected" are stored inside the
 *    `events` field of the server instance. The list refreshes on each `tcp_server_step`
 *    call.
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
 *  - Send target FDs are stored inside internal queue. After a send method call
 *    failed send descriptors are stored inside send failure report.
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
#include <sys/epoll.h>

#include "block_arena.h"
#include "stream_pool.h"
#include "ref_pool.h"
#include "client_registry.h"
#include "tcp_events.h"
#include "send_targets.h"
#include "send_failure_report.h"
#include "tcp_errors.h"
#include "io_queue.h"
#include "send_failure_report.h"
#include "send_targets.h"

// TODO: doc field size constraints.
// TODO: doc default values.
typedef struct {
    /*
     * max_pending_bytes_per_client means the maximum number of bytes
     * which can be stored inside the client's output queue.
     * Trying to send data to a client whose output queue has reached
     * its size limit will fail.
     *
     * The value must be greater than 0.
     *
     * Default value is 16 * 1024 = 16384 bytes.
     */
    size_t max_pending_bytes_per_client;

    /*
     * max_message_size means the maximum number of bytes which can be
     * send in one call of tcp_server_send, tcp_server_send_multiple and
     * tcp_server_send_all.
     *
     * The value must be greater than 0.
     * The value must not be greater than max_pending_bytes_per_client.
     *
     * Default value is 4 * 1024 = 4096 bytes.
     */
    size_t max_message_size;

    /*
     * block_arena_block_size is the number of bytes which can be stored
     * inside one block of the output queue.
     *
     * The value must be greater than 0 and less than SIZE_MAX.
     *
     * Default values is 4 * 1024 = 4096 bytes.
     */
    size_t block_arena_block_size;

    /*
     * block_arena_capacity means initial number of data blocks allocated
     * inside the output queue after the sever start.
     *
     * Default value is 512 blocks.
     */
    size_t block_arena_capacity;

    /*
     * block_arena_max_capacity means maximum number of data blocks
     * that can be allocated inside the output queue at the same time.
     *
     * This value must be greater than 0. 
     * Total max number of bytes in the arena, that is
     * block_arena_block_size * block_arena_max_capacity, should be
     * at least as large as max_pending_bytes_per_client, otherwise
     * tcp_server_init call will return
     * TCP_ERR_BA_TOTAL_BYTE_COUNT_TOO_SMALL.
     * This value must be greater or equal to block_arena_capacity,
     * otherwilse tcp_server_init call will return
     * TCP_ERR_BA_MAX_CAP_LT_CAP.
     *
     * Default value is 16 * 1024 = 16384 blocks;
     */
    size_t block_arena_max_capacity;

    /*
     * stream_pool_capacity means initial number of data streams 
     * allocated inside the output queue after the server start.
     *
     * Default value is 256 streams;
     */
    size_t stream_pool_capacity;

    /*
     * stream_pool_max_capacity means maximum number of data streams
     * that can be allocated inside the output queue at the same time.
     *
     * This value must be greater than 0 and less than SIZE_MAX.
     * Also this must be greater than or equal to stream_pool_capacity,
     * otherwise tcp_server_init call will return
     * TCP_ERR_SP_MAX_CAP_LT_CAP.
     *
     * Default value is 8 * 1024 = 8192 streams.
     */
    size_t stream_pool_max_capacity;

    /*
     * ref_pool_capacity means the initial number of stream references
     * allocated inside the output queue after the server start.
     *
     * Default values is 2048 refs.
     */
    size_t ref_pool_capacity;

    /*
     * ref_pool_max_capacity means maximum number of stream references
     * that can be allocated inside the output queue at the same time.
     *
     * This value must be greater than 0 and less than SIZE_MAX.
     * It must be greater or equal to stream_pool_max_capacity,
     * otherwise tcp_server_init will return
     * TCP_ERR_RP_MAX_CAP_LT_SP_MAX_CAP. 
     * It must be greater or equal to ref_pool_capacity, otherwise
     * tcp_server_init will return TCP_ERR_RP_MAX_CAP_LT_CAP.
     *
     * Default value is 64 * 1024 = 65536 refs.
     */
    size_t ref_pool_max_capacity;

    /* The client registry is a direct-access table with client file
     * descriptors as keys which means that the total number of slots
     * inside the registry must be greater than or equal to the largest
     * file descriptor the kernel assignes to the one of the accepted
     * clients. client_registry_clients_capacity means the number of
     * client slots allocated after the start of the server, that is
     * the largest file descriptor integer which can be assigned to
     * a client object without resizing the table.
     *
     * This value must be greater than 0.
     * This value must less than RLIMIT_NOFILE, otherwise
     * tcp_server_init will return TCP_ERR_CR_CLIENTS_TOO_BIG.
     *
     * Default value is 512.
     */
    size_t client_registry_clients_capacity;

    /*
     * The client registry also maintains list of active client FDs
     * for faster lookup. client_registry_active_capacity means the 
     * number of allocated such FDs after the server start.
     *
     * Default values is 256 clients.
     */
    size_t client_registry_active_capacity;

    /*
     * client_registry_max_clients means maximum number of active
     * clients on the server.
     *
     * This value must be greater than 0.
     * This value must be less than INT_MAX, otherwise tcp_server_init
     * will return TCP_ERR_CR_MAX_CLIENTS_TOO_BIG.
     * This value must be greater than or equal to 
     * clients_registry_active_clients, otherwise tcp_server_init
     * will return TCP_ERR_CR_MAX_CLIENTS_LT_ACTIVE_CLIENTS.
     *
     * Default value is 1024 clients.
     */
    size_t client_registry_max_clients;

    /*
     * events_events_capacity means the initial number of TCP events
     * allocated after the server start.
     *
     * Default value is 128.
     */
    size_t events_events_capacity;

    /*
     * events_events_max_capacity means the maximum number of events
     * allocated at the same time.
     *
     * This value must be greater than 0.
     * This value must be greater or equal to events_events_capacity.
     * This value must be greater or equal to max_epoll_events,
     * otherwise tcp_server_init will return
     * TCP_ERR_EV_EV_MAX_CAP_LT_MAX_EP_EV.
     *
     * Default value is 2048 events.
     */
    size_t events_events_max_capacity;

    /*
     * events_data_capacity means initial number of allocated bytes,
     * used to store the data sent by clients, inside
     * the TCP events field.
     */
    size_t events_data_capacity;

    /*
     * events_data_max_capacity means the maximum number of allocated
     * bytes, used to store the data sent by clients, inside
     * the TCP events field at the same time.
     */
    size_t events_data_max_capacity;

    /*
     * read_queue_capacity means the initial number of job slots
     * allocated inside internal read queue after the server start.
     */
    size_t read_queue_capacity;

    /*
     * read_queue_max_capacity means the maximum number of FDs the
     * internal read queue can hold at the same time.
     */
    size_t read_queue_max_capacity;

    /*
     * write_queue_capacity means the initial number of write job
     * slots allocated inside internal write queue after the
     * server start.
     */
    size_t write_queue_capacity;

    /*
     * write_queue_max_capacity means the maximum number of write
     * job slots the internal write queue can hold at the same time.
     */
    size_t write_queue_max_capacity;

    /*
     * send_failure_report_capacity is the number of allocated send 
     * failure slots after the server start.
     */
    size_t send_failure_report_capacity;

    /*
     * send_failure_report_max_capacity means the maximum number of
     * allocated failure report slots at the same time.
     */
    size_t send_failure_report_max_capacity;

    /*
     * send_targets_capacity means the initial number of send targets
     * allocated inside internal target list after the server start.
     */
    size_t send_targets_capacity;

    /*
     * send_targets_max_capacity means the maximum number of
     * allocated send targets inside internal target list at the same
     * time.
     */
    size_t send_targets_max_capacity;

    /*
     * max_send_bytes_per_client_per_step is used for fairness. It means
     * the maximum number of bytes that can be send to one client per one
     * server step - `tcp_server_step()` call.
     *
     * The value must be greater than 0.
     *
     * Default value is 4 * 1024 = 4096 bytes.
     */
    size_t max_send_bytes_per_client_per_step;

    /*
     * max_read_bytes_per_client_per_step is used for fairness. It means
     * the maximum number of bytes that can be read from one client per one
     * server step - `tcp_server_step()` call.
     *
     * The value must be greater than 0.
     *
     * Default value is 4 * 1024 = 4096 bytes.
     */
    size_t max_read_bytes_per_client_per_step;

    /*
     * max_epoll_events means the maximum number of IO events which server
     * asks OS to observe.
     *
     * The value must be greater than 0.
     * The value must be less than or equal to INT_MAX.
     * Total size of the allocated events must not be greater than SIZE_MAX.
     *
     * Default value is 512 events.
     */
    size_t max_epoll_events;

    /*
     * port is just a network port assigned to a server instance.
     *
     * The value must be greater or equal than 0.
     * The value must be less than or equal to UINT16_MAX.
     *
     * Default value is 3148.
     */
    int port;
} TCPServerConfig;

typedef struct {
    TCPServerConfig config;
    BlockArena block_arena;
    StreamPool stream_pool;
    RefPool ref_pool;
    ClientRegistry client_registry;
    TCPEvents events;
    IOQueue read_queue;
    IOQueue write_queue;
    SendFailureReport send_report;
    SendTargets send_targets;
    struct epoll_event *epoll_events;
    int epoll_fd;
    int server_fd;
    int reserve_fd;
} TCPServer;

/*
 * tcp_server_default_config creates a default version of the TCPServerConfig.
 */
TCPServerConfig tcp_server_default_config(void);

/*
 * tcp_server_init initializes all server's submodule instances and starts an actual
 * IPv4 TCP server.
 * After the call the server immediately starts accepting connections.
 *
 * In case of config issues, submodule initialization failures or system errors
 * a corresponding TCPError will be returned.
 *
 * Preconditions:
 *  - server is not NULL.
 */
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

/*
 * tcp_server_disconnect closes client's file descriptor `cfd`, removes the client from the
 * registry and clears their output queue.
 *
 * In case of invalid server pointer or missing client the function won't raise any errors,
 * it's always silent.
 */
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

/*
 * tcp_server_get_const_events_unchecked returns a descriptor of the list of the TCP events
 * which were created during the latest call of `tcp_server_step`.
 *
 * Important: the list described is only valid if the latest call of `tcp_server_step` didn't
 * return an error AND until the next call of the step function.
 *
 * Preconditions:
 *  - server points to a successfully initialized TCPServer whose internal invariants hold.
 *
 *  - tcp_server_step didn't return an error on latest call.
 *
 *  - No other execution context may modify server, the client registry, client output queues,
 *    ref pool, stream pool or block arena while this function is executing.
 */
TCPEventList tcp_server_get_const_events_unchecked(
    const TCPServer *server
);

/*
 * tcp_server_get_const_send_failures_unchecked returns a descriptor of the list of the
 * issues occured during the latest call of `tcp_server_send_multiple` or `tcp_server_send_all`.
 *
 * Important: the list described is only valid if the latest call of `tcp_server_send_multiple`
 * or `tcp_server_send_all` didn't return an error AND until the next call of one of the send
 * functions mentioned above.
 *
 * Preconditions:
 *  - server points to a successfully initialized TCPServer whose internal invariants hold.
 *
 *  - tcp_server_send_multiple or tcp_server_send_all didn't return an error on latest call.
 *
 *  - No other execution context may modify server, the client registry, client output queues,
 *    ref pool, stream pool or block arena while this function is executing.
 */
TCPSendFailureList tcp_server_get_const_send_failures_unchecked(
    const TCPServer *server
);

/*
 * tcp_server_shutdown releases all resources owned by
 * a successfully initialized TCPServer.
 *
 * All active client connections are closed and pending
 * output is discarded.
 *
 * Preconditions:
 *  - server is NULL or points to a successfully
 *    initialized TCPServer.
 *  - No other execution context accesses server.
 *
 * Calling this function more than once on the same
 * initialized instance is not supported.
 */
void tcp_server_shutdown(
        TCPServer *server
        );

#endif
