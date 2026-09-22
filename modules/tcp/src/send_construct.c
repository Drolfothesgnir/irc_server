#include <stddef.h>

#include "tcp_server_internals.h"
#include "ref_pool.h"
#include "stream_pool.h"
#include "block_arena.h"

void send_construct(
        TCPServer *server,
        const unsigned char *data,
        size_t len,
        size_t *phead_block,
        size_t *ptail_block,
        size_t *pstream_i,
        size_t *pref_i)
{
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

    *phead_block = head_block;
    *ptail_block = tail_block;
    *pstream_i = stream_i;
}
