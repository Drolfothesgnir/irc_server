#include "tcp_server.h"

TCPServerConfig tcp_server_default_config(void)
{
    return (TCPServerConfig) {
        .max_pending_bytes_per_client = 16 * 1024,
        .max_message_size = 4 * 1024,

        .block_arena_block_size = 4 * 1024,
        .block_arena_capacity = 512,          // 2 MiB initially
        .block_arena_max_capacity = 16 * 1024, // max 64 MiB raw blocks

        .stream_pool_capacity = 256,
        .stream_pool_max_capacity = 8 * 1024,

        .ref_pool_capacity = 2048,
        .ref_pool_max_capacity = 64 * 1024,

        .client_registry_clients_capacity = 512,
        .client_registry_active_capacity = 256,
        .client_registry_max_clients = 1024,

        .events_events_capacity = 128,
        .events_events_max_capacity = 2048,

        .events_data_capacity = 8 * 1024,
        .events_data_max_capacity = 8 * 1024 * 1024,

        .read_queue_capacity = 128,
        .read_queue_max_capacity = 1024,

        .write_queue_capacity = 128,
        .write_queue_max_capacity = 1024,

        .send_failure_report_capacity = 128,
        .send_failure_report_max_capacity = 1024,

        .send_targets_capacity = 128,
        .send_targets_max_capacity = 1024,

        .max_send_bytes_per_client_per_step = 4 * 1024,
        .max_read_bytes_per_client_per_step = 4 * 1024,

        .max_epoll_events = 512

        .port = 3002
    };
}}
