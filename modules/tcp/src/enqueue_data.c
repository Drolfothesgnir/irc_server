#include <stddef.h>

#include "tcp_errors.h"
#include "tcp_errors_internals.h"
#include "tcp_server.h"
#include "tcp_server_internals.h"
#include "client_registry.h"
#include "ref_pool.h"
#include "stream_pool.h"
#include "block_arena.h"
#include "output.h" // contains shared OutputStream and OutputRef

TCPError enqueue_data(
        TCPServer *server,
        ClientData *client,
        const unsigned char *data,
        size_t len
        )
{
    size_t head_block;
    size_t tail_block;
    size_t ref_i;
    size_t stream_i;
    OutputRef *ref;
    OutputStream *stream;
    RefPoolResult rp_res;
    StreamPoolResult sp_res;
    BlockArenaResult ba_res;

    // PREPARE
    rp_res = ref_pool_ensure_available(&server->ref_pool, 1);
    if (rp_res != REF_POOL_OK)
        return tcp_error_ref_pool_err(server, TCP_OP_SEND, rp_res);

    sp_res = stream_pool_ensure_available(&server->stream_pool, 1);
    if (sp_res != STREAM_POOL_OK)
        return tcp_error_stream_pool_err(server, TCP_OP_SEND, sp_res);

    ba_res = block_arena_ensure_available_bytes(&server->block_arena, len);
    if (ba_res != BLOCK_ARENA_OK)
        return tcp_error_block_arena_err(server, TCP_OP_SEND, ba_res);

    // CONSTRUCT
    rp_res = ref_pool_alloc(&server->ref_pool, &ref_i);
    if (rp_res != REF_POOL_OK)
        return tcp_error_ref_pool_err(server, TCP_OP_SEND, rp_res);

    sp_res = stream_pool_alloc(&server->stream_pool, &stream_i);
    if (sp_res != STREAM_POOL_OK)
        return tcp_error_stream_pool_err(server, TCP_OP_SEND, sp_res);

    ba_res = block_arena_write(&server->block_arena, data, len, &head_block, &tail_block);
    if (ba_res != BLOCK_ARENA_OK)
        stream_pool_free(&server->stream_pool, stream_i);
        ref_pool_free(
        return tcp_error_block_arena_err(server, TCP_OP_SEND, ba_res);

    sp_res = stream_pool_get(&server->stream_pool, stream_i, &stream);
    if (sp_res != STREAM_POOL_OK)
        return tcp_error_stream_pool_err(server, TCP_OP_SEND, sp_res);

    stream->head_block = head_block;
    stream->tail_block = tail_block;
    stream->len = len;
    stream->ref_count = 1;

    rp_res = ref_pool_get(&server->ref_pool, ref_i, &ref);
    if (rp_res != REF_POOL_OK)
        return tcp_error_ref_pool_err(server, TCP_OP_SEND, rp_res);

    ref->stream_i = stream_i;
    ref->offset = 0;
    ref->next = NO_REF;

    // PUBLISH
    rp_res = ref_pool_append(&server->ref_pool, &client->output_data, ref_i);
    if (rp_res != REF_POOL_OK)
        return tcp_error_ref_pool_err(server, TCP_OP_SEND, rp_res);

    client->output_data.bytes_pending += len;

    return tcp_error_no_err();
}
