#include <assert.h>
#include <limits.h>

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
    if (config->block_arena_max_capacity == 0)
        return tcp_error_config_err(
            TCP_ERR_ZERO_BA_MAX_CAPACITY
        );

    if (config->block_arena_max_capacity >
        (SIZE_MAX / config->block_arena_block_size))
        return tcp_error_config_err(
            TCP_ERR_TOO_BIG_BA_MAX_CAPACITY
        );

