#include <stddef.h>
#include <stdbool.h>

#include "tcp_server.h"
#include "tcp_server_internals.h"
#include "tcp_errors_internals.h"
#include "client_registry.h"
#include "send_failure_report.h"
#include "send_targets.h"
#include "ref_pool.h"
#include "stream_pool.h"
#include "block_arena.h"

TCPError tcp_server_send_multiple(
	TCPServer *server,
	const int *fds,
	size_t n_fds,
	const unsigned char *data,
	size_t len)
{
    if (server == NULL)
        return tcp_error_null_server(TCP_OP_SEND_MULTIPLE);

    SendFailureReport_clear(&server->send_report);
    SendTargets_clear(&server->send_targets);

    /*
     * Sending zero bytes is a valid no-op.
     * data may therefore be NULL when len == 0.
     */
    if (len == 0 || n_fds == 0)
        return tcp_error_no_err();

    if (fds == NULL)
        return tcp_error_null_argument(TCP_OP_SEND_MULTIPLE);

    if (data == NULL)
        return tcp_error_null_data(TCP_OP_SEND_MULTIPLE);

    if (len > server->config.max_message_size)
        return tcp_error_message_too_long(TCP_OP_SEND_MULTIPLE);

    ListResult list_res = SendTargets_ensure_available(server.send_targets, n_fds);
    if (list_res != LIST_OK)
        return tcp_error_send_targets_err(
            server,
            TCP_OP_SEND_MULTIPLE,
            list_res
        );

    list_res = SendFailureReport_ensure_available(
        &server->send_report,
        n_fds
    );
    if (list_res != LIST_OK)
        return tcp_error_send_failure_report(
            server,
            TCP_OP_SEND_MULTIPLE
            sfr_res
        );

    /*
     * FILTERING
     */
    int cfd;
    ClientData *client_data;
    for (size_t i = 0; i < n_fds; i++) {
        cfd = *(fds + i);
        client_data = client_registry_get_unchecked(&server->reg, cfd);

        if (client_data = NULL) {
            SendFailureReport_push_failure_unchecked(
                &server->send_report,
                SEND_FAILURE_TYPE_CLIENT_NOT_FOUND,
                cfd,
                0
            );
            continue;
        }

        if (len > server->config.max_pending_bytes_per_client - client_data->output.bytes_pending) {
            SendFailureReport_push_failure_unchecked(
                &server->send_report,
                SEND_FAILURE_TYPE_CLIENT_OUTPUT_OVERFLOW,
                cfd,
                0
            );
            continue;
        }
            
        SendTargets_push_unchecked(&server->send_targets, cfd);
    }

    size_t n_targets = server->send_targets.len;

    if (n_targets == 0)
        return tcp_error_no_err();

    /*
     * PREPARE
     */
    RefPoolResult rp_res = ref_pool_ensure_available(
        &server->ref_pool,
        n_targets
    );
    if (rp_res != REF_POOL_OK)
        return tcp_err_ref_pool_err(
            server,
            TCP_OP_SEND_MULTIPLE,
            rp_res
        );

    StreamPoolResult sp_res = stream_pool_ensure_available(
        &server->stream_pool,
        1
    );
    if (sp_res != STREAM_POOL_OK)
        return tcp_err_stream_pool(
            server,
            TCP_OP_SEND_MULTIPLE,
            sp_res
        );

    BlockArenaResult ba_res = block_arena_ensure_available_bytes(
        &server->block_arena,
        len
    );
    if (ba_res != BLOCK_ARENA_OK)
        return tcp_error_block_arena_err(
            server,
            TCP_OP_SEND_MULTIPLE,
            ba_res
        );

    /*
     * PUBLISH
     */
    size_t head_block;
    size_t tail_block;
    block_arena_write_unchecked(
        &server->block_arena,
        data,
        len,
        &head_block,
        &tail_block
    );

    size_t stream_i = stream_pool_alloc_unchecked(
        &server->stream_pool
    );

    OutputStream *stream = stream_pool_get_unchecked(
        &server->stream_pool
    );

    stream->head_block = head_block;
    stream->tail_block = tail_block;
    stream->len = len;
    stream->ref_count = n_targets;
    stream->next_free = NO_STREAM;

    
    
       ///////////////////////////////////////////////////////////////////////// 
    SendFailureReportResult sfr_res;

    /* PREPARE */

    rp_res = ref_pool_ensure_available(
        &server->ref_pool,
        n_fds
    );

    if (rp_res != REF_POOL_OK)
        return tcp_error_ref_pool_err(
            server,
            TCP_OP_SEND_MULTIPLE,
            rp_res
        );

    sp_res = stream_pool_ensure_available(
        &server->stream_pool,
        1
    );

    if (sp_res != STREAM_POOL_OK)
        return tcp_error_stream_pool_err(
            server,
            TCP_OP_SEND_MULTIPLE,
            sp_res
        );

    ba_res = block_arena_ensure_available_bytes(
        &server->block_arena,
        len
    );

    if (ba_res != BLOCK_ARENA_OK)
        return tcp_error_block_arena_err(
            server,
            TCP_OP_SEND_MULTIPLE,
            ba_res
        );


    /* CONSTRUCT */

    size_t head_block;
    size_t tail_block;

    block_arena_write_unchecked(
        &server->block_arena,
        data,
        len,
        &head_block,
        &tail_block
    );

    size_t stream_i =
        stream_pool_alloc_unchecked(
            &server->stream_pool
        );

    OutputStream *stream =
        stream_pool_get_unchecked(
            &server->stream_pool,
            stream_i
        );

    stream->head_block = head_block;
    stream->tail_block = tail_block;
    stream->len = len;
    stream->ref_count = n_fds;

    size_t i;
    int cfd;
    size_t ref_i;
    size_t byte_limit = server->config.max_pending_bytes_per_client;
    OutputRef *ref;
    ClientData *client = NULL;
    SendFailureReportResult send_res;
    int sys_err;
    bool was_empty;

    for (i = 0; i < n_fds; i++) {
        cfd = *(fds + i);

        ClientRegistryResult cr =
            client_registry_get(
                &server->reg,
                cfd,
                &client
            );

        if (cr == CLIENT_REGISTRY_NOT_FOUND) {
            stream->ref_count--;
            send_failure_report_push_unchecked(
                &server->send_report,
                SEND_FAILURE_TYPE_CLIENT_NOT_FOUND,
                cfd,
                0
            );
            continue;
        }

        was_empty = client->output.bytes_pending == 0;

        if (len > client->output.bytes_pending) {
            stream->ref_count--;
            send_failure_report_push_unchecked(
                &server->send_report,
                SEND_FAILURE_TYPE_CLIENT_OUTPUT_OVERFLOW
                cfd,
                0
            );
            continue;
        }

        ref_i =
            ref_pool_alloc_unchecked(
                &server->ref_pool
            );

        ref =
            ref_pool_get_unchecked(
                &server->ref_pool,
                ref_i
            );

        ref->stream_i = stream_i;
        ref->offset = 0;
        ref->next = NO_REF;
        
        /* PUBLISH */

        ref_pool_append_unchecked(
            &server->ref_pool,
            &client->output_data,
            ref_i
        );

        client->output_data.bytes_pending += len;
        
        if (!was_empty)
            continue;

        sys_err = enable_epollout(server, cfd);
        
        if (sys_err != 0) {
            // this action assumed to remove an output ref too (probably)
            // and decrement stream's ref count
            drop_client_silent(server, cfd);
            send_failure_report_push_unchecked(
                &server->send_report,
                SEND_FAILURE_TYPE_SYS_EPOLLOUT_ERROR,
                sys_err
            );
        }
    }

    return tcp_error_no_error();
}
