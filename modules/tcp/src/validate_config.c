#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <sys/epoll.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"

TCPError validate_config(const TCPServerConfig *config)
{
    assert(config != NULL);

    /*
     * max_pending_bytes_per_client
     */
    if (config->max_pending_bytes_per_client == 0)
        /*
         * usage of tcp_error_config_err implies that
         * operation is TCP_OP_INIT
         *
         * typedef struct {
         *  TCPConfigField field;
         *  TCPConfigField related_field;
         *  TCPConfigReason reason;
         *
         *  size_t value;
         *  size_t related_value;
         * } TCPConfigErrorContext;
         */
        return tcp_error_config_err(
            TCP_CONFIG_MAX_PENDING_BYTES_PER_CLIENT,
            TCP_CONFIG_NONE,
            TCP_CONFIG_REASON_ZERO_VALUE,
            0, 0
        );

    /*
     * max_message_size
     */
    if (config->max_message_size == 0)
        return tcp_error_config_err(
            TCP_CONFIG_MAX_MESSAGE_SIZE,
            TCP_CONFIG_NONE,
            TCP_CONFIG_REASON_ZERO_VALUE,
            0, 0
        );

    if (config->max_message_size >
        config->max_pending_bytes_per_client)
        return tcp_error_config_err(
            TCP_CONFIG_MAX_MESSAGE_SIZE,
            TCP_CONFIG_MAX_PENDING_BYTES_PER_CLIENT,
            TCP_CONFIG_REASON_GT,
            config->max_message_size,
            config->max_pending_bytes_per_client
        );

    /*
     * max_send_bytes_per_client_per_step
     */
    if (config->max_send_bytes_per_client_per_step == 0)
        return tcp_error_config_err(
            TCP_CONFIG_MAX_SEND_BYTES_PER_CLIENT_PER_STEP,
            TCP_CONFIG_NONE,
            TCP_CONFIG_REASON_ZERO_VALUE,
            0, 0
        );
        
    /*
     * max_read_bytes_per_client_per_step
     */
    if (config->max_read_bytes_per_client_per_step == 0)
        return tcp_error_config_err(
            TCP_CONFIG_MAX_READ_BYTES_PER_CLIENT_PER_STEP,
            TCP_CONFIG_NONE,
            TCP_CONFIG_REASON_ZERO_VALUE,
            0, 0
        );

    /*
     * max_epoll_events
     */
    if (config->max_epoll_events == 0)
        return tcp_error_config_err(
            TCP_CONFIG_MAX_EPOLL_EVENTS,
            TCP_CONFIG_NONE,
            TCP_CONFIG_REASON_ZERO_VALUE,
            0, 0
        );

    if (config->max_epoll_events > (size_t)INT_MAX)
        return tcp_error_config_err(
           TCP_CONFIG_MAX_EPOLL_EVENTS,
           TCP_CONFIG_NONE,
           TCP_CONFIG_REASON_GT,
           config->max_epoll_events,
           INT_MAX
        );

    if (config->max_epoll_events >
        SIZE_MAX / sizeof(struct epoll_event))
        return tcp_error_config_err(
           TCP_CONFIG_MAX_EPOLL_EVENTS,
           TCP_CONFIG_NONE,
           TCP_CONFIG_REASON_TOTAL_BYTES_GT,
           config->max_epoll_events,
           SIZE_MAX
        );

    /*
     * port
     */
    if (config->port < 0)
        return tcp_error_config_err(
            TCP_CONFIG_PORT,
            TCP_CONFIG_NONE,
            TCP_CONFIG_REASON_NEGATIVE,
            0, 0
        );

    if (config->port > UINT16_MAX)
        return tcp_error_config_err(
            TCP_CONFIG_PORT,
            TCP_CONFIG_NONE,
            TCP_CONFIG_REASON_GT,
            config->port,
            UINT16_MAX
        );

    return tcp_error_no_err();
}
