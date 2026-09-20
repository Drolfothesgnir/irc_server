/*
 * TODO: write docs for send_multi; include unique FDs in contract, define precondition,
 * explain results, possible errors and when client is dropped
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

TCPError tcp_server_send(
        TCPServer *server,
        int cfd,
        const unsigned char *stream,
        size_t len
        );

TCPError tcp_server_send_multiple(
        TCPServer *server,
        const int *fds,
        size_t n_fds,
        const unsigned char *data,
        size_t len
        );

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
