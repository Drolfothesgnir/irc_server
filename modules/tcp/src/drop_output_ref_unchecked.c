#include <stddef.h>
#include <assert.h>

#include "tcp_server_internals.h"
#include "ref_pool.h"
#include "stream_pool.h"
#include "block_arena.h"

size_t drop_output_ref_unchecked(TCPServer *server, size_t ref_i)
{
    assert(server != NULL);

    OutputRef *ref = ref_pool_get_unchecked(
            &server->ref_pool,
            ref_i
            );

    size_t next = ref->next_ref;
    size_t stream_i = ref->stream_index;

    OutputStream *stream = stream_pool_get_unchecked(
            &server->stream_pool,
            stream_i
            );

    assert(stream->head_block != NO_BLOCK);
    assert(stream->tail_block != NO_BLOCK);
    assert(stream->ref_count > 0);

    stream->ref_count--;

    if (stream->ref_count == 0) {
        block_arena_discard_unchecked(
                &server->block_arena,
                stream->head_block,
                stream->tail_block,
                block_arena_len_to_block_count(stream->len)
                );

        stream_pool_free_unchecked(
                &server->stream_pool,
                stream_i
                );
    }

    ref_pool_free_unchecked(
            &server->ref_pool,
            ref_i
            );

    return next;
}
