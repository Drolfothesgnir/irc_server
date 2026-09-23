#include <stddef.h>

#include "tcp_server_internals.h"
#include "tcp_errors_internals.h"
#include "ref_pool.h"
#include "stream_pool.h"
#include "block_arena.h"

TCPError send_prepare(
    TCPServer *server,
    size_t n_targets,
    size_t data_len,
    TCPOperation op)
{
    // i believe i don't need assertions inside this function since
    // it's for internal use only

    RefPoolResult rp_res = ref_pool_ensure_available(
        &server->ref_pool,
        n_targets
    );
    if (rp_res != REF_POOL_OK)
        return tcp_err_ref_pool_err(
            server,
            op,
            rp_res
        );

    StreamPoolResult sp_res = stream_pool_ensure_available(
        &server->stream_pool,
        1
    );
    if (sp_res != STREAM_POOL_OK)
        return tcp_err_stream_pool(
            server,
            op,
            sp_res
        );

    BlockArenaResult ba_res = block_arena_ensure_available_bytes(
        &server->block_arena,
        data_len
    );
    if (ba_res != BLOCK_ARENA_OK)
        return tcp_error_block_arena_err(
            server,
            op,
            ba_res
        );

    return tcp_error_no_err();
}
