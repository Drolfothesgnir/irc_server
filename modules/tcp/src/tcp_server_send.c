#include <stddef.h>
#include <stdbool.h>

#include "tcp_server.h"
#include "tcp_server_internals.h"
#include "tcp_errors_internals.h"
#include "client_registry.h"
#include "ref_pool.h"
#include "stream_pool.h"
#include "block_arena.h"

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

    ClientData *client_data = client_registry_find(&server->reg, cfd);
    if (client_data == NULL)
        return tcp_error_client_not_found(TCP_OP_SEND);

    /*  
     * preventing client's output overflow.
     * notice how there is a substraction instead of addition because it prevents size_t overflow
     */
    size_t byte_limit = server->config.max_pending_bytes_per_client; 
    if (len > byte_limit - &client_data->output.bytes_pending)
        return tcp_error_client_output_overflow(TCP_OP_SEND);

    /*
     * PREPARE
     */
    TCPError err = send_prepare(
        server,
        1,
        len,
        TCP_OP_SEND
    );
    if (tcp_error_is(err))
        return err;

    /*
     * CONSTRUCT
     */
    size_t head_block;
    size_t tail_block;
    size_t stream_i;
    send_construct(
            server,
            data,
            len,
            &head_block,
            &tail_block,
            &stream_i,
            );

    bool was_empty =
        client_data->output.bytes_pending == 0;
    send_publish(
            server,
            client_data,
            was_empty,
            stream_i,
            head_block
            );

    /*
     * ARM
     *
     * We only need to modify epoll interest when the queue
     * transitions from empty -> non-empty.
     */
    if (!was_empty)
        return tcp_error_no_err();

    int sys_err = enable_epollout(server, cfd);

    if (sys_err != 0) {
        drop_client_silent(server, cfd);

        return tcp_error_sys_err(server, TCP_OP_SEND, sys_err);
    }

    return tcp_error_no_err();
}
