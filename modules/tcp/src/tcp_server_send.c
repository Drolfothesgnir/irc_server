#include <stddef.h>
#include <stdbool.h>

#include "tcp_server.h"
#include "tcp_server_internals.h"
#include "tcp_errors_internals.h"
#include "client_registry.h"

TCPError tcp_server_send(
    TCPServer *server,
    int cfd,
    const unsigned char *data,
    size_t len)
{
    if (server == NULL)
        return tcp_error_null_server(TCP_OP_SEND);

    /*
     * Sending zero bytes is a valid no-op.
     * data may therefore be NULL when len == 0.
     */
    if (len == 0)
        return tcp_error_no_err();

    if (data == NULL)
        return tcp_error_null_data(TCP_OP_SEND);

    /*
     * preventing output overflow
     */
    if (len > &server->config.max_message_size)
        return tcp_error_message_too_long(TCP_OP_SEND);
    /*
     * Resolve the fd once.
     *
     * Contract:
     *   CLIENT_REGISTRY_OK        -> client is valid and non-NULL
     *   CLIENT_REGISTRY_NOT_FOUND -> cfd is not an active client
     *   anything else             -> actual registry failure
     */
    ClientData *client = NULL;

    ClientRegistryResult cr =
        client_registry_get(
            &server->reg,
            cfd,
            &client
        );

    if (cr == CLIENT_REGISTRY_NOT_FOUND)
        return tcp_error_client_not_found(TCP_OP_SEND);

    if (cr != CLIENT_REGISTRY_OK)
        return tcp_error_client_registry_err(
            cr,
            TCP_OP_SEND
        );

    /*
     * Registry guarantees this on CLIENT_REGISTRY_OK.
     * Could later be an assert() in debug builds.
     */
    if (client == NULL)
        return tcp_error_internal(
            server,
            TCP_OP_SEND,
            "client_registry_get() returned OK with NULL client"
        );

    /*  
     * preventing client's output overflow.
     * notice how there is a substraction instead of addition because it prevents size_t overflow
     */
    size_t byte_limit = server->config.max_pending_bytes_per_client; 
    if (len > byte_limit - &client->output.bytes_pending)
        return tcp_error_client_output_overflow(TCP_OP_SEND);
        
    /*
     * We only need to modify epoll interest when the queue
     * transitions from empty -> non-empty.
     */
    bool was_empty =
        client->output.bytes_pending == 0;

    /*
     * enqueue_data() is atomic:
     *
     * success:
     *     the entire stream belongs to TCP
     *
     * failure:
     *     client's logical output remains unchanged
     */
    TCPError err =
        enqueue_data(
            server,
            client,
            data,
            len
        );

    if (tcp_is_error(err))
        return err;

    /*
     * A previously non-empty output queue should already
     * have EPOLLOUT enabled.
     */
    if (!was_empty)
        return tcp_error_no_err();

    int sys_err = enable_epollout(server, cfd);

    if (sys_err != 0) {
        /*
         * The stream has been enqueued, but TCP can no longer
         * safely rely on epoll to make progress for this client.
         *
         * Restore the server to a valid state by dropping the
         * affected client.
         *
         * IMPORTANT:
         * drop_client_silent() must NOT write server->err_desc,
         * because err.description may point to that buffer.
         */
        drop_client_silent(server, cfd);

        return tcp_error_sys_err(server, TCP_OP_SEND, sys_err;
    }

    return tcp_error_no_err();
}
