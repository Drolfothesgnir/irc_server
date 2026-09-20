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

    ListResult list_res = SendTargets_ensure_available(
        &server->send_targets,
        n_fds
    );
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
            TCP_OP_SEND_MULTIPLE,
            list_res
        );

    /*
     * FILTERING
     */
    int cfd;
    ClientData *client_data;
    for (size_t i = 0; i < n_fds; i++) {
        cfd = *(fds + i);
        client_data = client_registry_find(&server->reg, cfd);

        if (client_data == NULL) {
            SendFailureReport_push_failure_unchecked(
                &server->send_report,
                SEND_FAILURE_TYPE_CLIENT_NOT_FOUND,
                cfd,
                0
            );
            continue;
        }

        assert(client_data->output.bytes_pending <= server->config.max_pending_bytes_per_client);

        if (len > server->config.max_pending_bytes_per_client - client_data->output.bytes_pending) {
            SendFailureReport_push_failure_unchecked(
                &server->send_report,
                SEND_FAILURE_TYPE_CLIENT_OUTPUT_OVERFLOW,
                cfd,
                0
            );
            continue;
        }
            
        SendTargets_push_target_unchecked(
            &server->send_targets,
            cfd,
            false
        );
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
     * CONSTRUCT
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
        &server->stream_pool,
        stream_i
    );

    stream->head_block = head_block;
    stream->tail_block = tail_block;
    stream->len = len;
    stream->next_free = NO_STREAM;

    /*
     * PUBLISH
     */
    size_t ref_i;
    OutputRef *ref;
    OutputRef *tail_ref;
    int sys_err;
    SendTarget *target;
    for (size_t i = 0; i < n_targets; i++) {
        target = SendTargets_get_unchecked(
            &server->send_targets,
            i
        );
        cfd = target->cfd;
        client_data = client_registry_find(
            &server->reg,
            cfd
        );
        assert(client_data != NULL);

        target->was_empty = client_data->output.bytes_pending == 0;
        ref_i = ref_pool_alloc_unchecked(&server->ref_pool);
        ref = ref_pool_get_unchecked(&server->ref_pool, ref_i);

        ref->stream_index = stream_i;
        ref->block_index = head_block;
        ref->bytes_offset = 0;
        ref->next = NO_REF;
    
        if (target->was_empty) {
            assert(client_data->output.ref_head == NO_REF);
            assert(client_data->output.ref_tail == NO_REF);

            client_data->output.ref_head = ref_i;
            client_data->output.ref_tail = ref_i;
        } else {
            assert(client_data->output.ref_tail != NO_REF);
            assert(client_data->output.ref_head != NO_REF);

            tail_ref = ref_pool_get_unchecked(
                &server->ref_pool,
                client_data->output.ref_tail
            );

            tail_ref->next = ref_i;
            client_data->output.ref_tail = ref_i;
        }

        client_data->output.bytes_pending += len;
        stream->ref_count++;
    }

    /*
     * ARM
     */
    for (size_t i = 0; i < n_targets; i++) {
        target = SendTargets_get_unchecked(
            &server->send_targets,
            i
        );
    
        if (target->was_empty) {
            sys_err = enable_epollout(server, target->cfd);
            if (sys_err != 0) {
                SendFailureReport_push_failure_unchecked(
                    &server->send_report,
                    SEND_FAILURE_TYPE_EPOLLOUT_FAILED,
                    target->cfd,
                    sys_err
                );
                drop_client_silent(server, target->cfd);
            }
        }
    }

    return tcp_error_no_err();
}
