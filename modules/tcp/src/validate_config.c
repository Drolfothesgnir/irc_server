#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <sys/resource.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"

TCPError validate_config(TCPServerConfig *config)
{
    assert(config != NULL);

    /*
     * max_pending_bytes_per_client
     */
    if (config->max_pending_bytes_per_client == 0)
        /*
         * usage of tcp_error_config_err implies that
         * operation is TCP_OP_INIT
         */
        return tcp_error_config_err(
            TCP_ERR_ZERO_MAX_PENDING_BYTES_PER_CLIENT
        );

    // Should i define different range than 0 < mpbpc < SIZE_MAX?
    if (config->max_pending_bytes_per_client == SIZE_MAX)
        return tcp_error_config_err(
            TCP_ERR_TOO_BIG_MAX_PENDING_BYTES_PER_CLIENT
        );
        
    /*
     * max_message_size
     */
    if (config->max_message_size == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_MAX_MESSAGE_SIZE
        );

    if ((config->max_pending_bytes_per_client /
        config->max_message_size) < 2)
        return tcp_error_config_err(
            TCP_ERR_MAX_MESSAGE_SIZE_DISPROPORTIONAL
        );

    /*
     * block_arena_block_size
     */
    if (config->block_arena_block_size == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_BA_BLOCK_SIZE
        );
        
    if (config->block_arena_block_size == SIZE_MAX)
        return tcp_error_config_err(
            TCP_ERR_TOO_BIG_BA_BLOCK_SIZE
        );

    // i don't know what else to check about the block size

    /*
     * block_arena_max_capacity
     */
    if (config->block_arena_max_capacity >
        (SIZE_MAX / config->block_arena_block_size))
        return tcp_error_config_err(
            TCP_ERR_TOO_BIG_BA_MAX_CAPACITY
        );

    size_t ba_max_bytes = config->block_arena_max_capacity *
        config->block_arena_block_size;

    if (ba_max_bytes == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_BA_MAX_CAPACITY
        );

    if (config->block_arena_max_capacity <
        config->block_arena_capacity)
        return tcp_error_config_err(
            TCP_ERR_BA_MAX_CAP_LT_CAP
        );

    if (ba_max_bytes < config->max_pending_bytes_per_client)
        return tcp_error_config_err(
            TCP_ERR_BA_TOTAL_BYTE_COUNT_TOO_SMALL
        );

    /*
     * stream_pool_max_capacity
     */
    if (config->stream_pool_max_capacity == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_SP_MAX_CAPACITY
        );
        
    // do i need to define stricter higher limit?
    if (config->stream_pool_max_capacity == SIZE_MAX)
        return tcp_error_config_err(
            TCP_ERR_TOO_BIG_SP_MAX_CAPACITY
        );

    if (config->stream_pool_max_capacity <
        config->stream_pool_capacity)
        return tcp_error_config_err(
            TCP_ERR_SP_MAX_CAP_LT_CAP
        );

    /*
     * ref_pool_max_capacity
     */
    if (config->ref_pool_max_capacity == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_RP_MAX_CAPACITY
        );

    if (config->ref_pool_max_capacity <
        config->stream_pool_max_capacity)
        return tcp_error_config_err(
            // naming always hard for me
            TCP_ERR_RP_MAX_CAP_LT_SP_MAX_CAP
        );

    if (config->ref_pool_max_capacity <
        config->ref_pool_capacity)
        return tcp_error_config_err(
            TCP_ERR_RP_MAX_CAP_LT_CAP
        );
        
    if (config->ref_pool_max_capacity == SIZE_MAX)
        return tcp_error_config_err(
            TCP_ERR_TOO_BIG_RP_MAX_CAPACITY
        );

    /*
     * client_registry_clients_capacity
     */
    if (config->client_registry_clients_capacity == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_CR_CLIENTS_CAP
        );

    // is RLIMIT_NOFILE a right higher limit
    if (config->client_registry_clients_capacity >
        RLIMIT_NOFILE);
        return tcp_error_config_err(
            TCP_ERR_CR_CLIENTS_CAP_TOO_BIG
        );

    /*
     * client_registry_max_clients
     */
    if (config->client_registry_max_clients == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_CR_MAX_CLIENTS
        );
        
    if (config->client_registry_max_clients >= (size_t)INT_MAX)
        return tcp_error_config_err(
            TCP_ERR_CR_MAX_CLIENTS_TOO_BIG
        );

    if (config->client_registry_max_clients <
        config->client_registry_active_clients)
        return tcp_error_config_err(
            TCP_ERR_CR_MAX_CLIENTS_LT_ACTIVE_CLIENTS
        );

    /*
     * max_epoll_events
     */
    if (config->max_epoll_events == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_MAX_EPOLL_EVENTS
        );

    if (config->max_epoll_events >= (size_t)INT_MAX)
        return tcp_error_config_err(
            TCP_ERR_MAX_EPOLL_EVENTS_TOO_BIG
        );

    /*
     * max_send_bytes_per_client_per_step
     */
    if (config->max_send_bytes_per_client_per_step == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_SEND_BYTE_LIMIT
        );

    if (config->max_send_bytes_per_client_per_step >=
        config->max_pending_bytes_per_client)
        return tcp_error_config_err(
            TCP_ERR_//... How to name it?
        );

    // ...
    
    /*
     * events_events_max_capacity
     */
    if (config->events_events_max_capacity == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_EVENTS_EVENTS_MAX_CAPACITY
        );

    if (config->events_events_max_capacity <
        config->max_epoll_events)
        return tcp_error_config_err(
            TCP_ERR_EV_EV_MAX_CAP_LT_MAX_EP_EV
        );

    if (config->events_events_max_capacity <
        config->events_events_capacity)
        return tcp_error_config_err(
            TCP_ERR_EV_EV_MAX_CAP_LT_EV_EV_CAP
        );
    
    if (config->events_events_max_capacity == SIZE_MAX)
        return tcp_error_config_err(
            TCP_ERR_EVENTS_EVENTS_MAX_CAPACITY_TOO_BIG
        );

    /*
     * events_data_max_capacity
     */
    if (config->events_data_max_capacity == 0)
        return tcp_error_config(
            TCP_ERR_ZERO_EVENTS_DATA_CAPACITY
        );

    if (config->events_data_max_capacity
