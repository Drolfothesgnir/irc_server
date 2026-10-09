#include <stddef.h>
#include <assert.h>
#include <stdbool.h>

#include "tcp_server_internals.h"
#include "client_registry.h"
#include "ref_pool.h"
#include "stream_pool.h"

bool send_publish(
    TCPServer *server,
    ClientData *client_data,
    size_t stream_i
)
{
    assert(server != NULL);
    assert(client_data != NULL);

    OutputStream *stream = stream_pool_get_unchecked(
        &server->stream_pool,
        stream_i
    );

    bool was_empty = client_data->output.bytes_pending == 0;

    size_t ref_i = ref_pool_alloc_unchecked(&server->ref_pool);
    OutputRef *ref = ref_pool_get_unchecked(&server->ref_pool, ref_i);

    ref->stream_index = stream_i;
    ref->block_index = stream->head_block;
    ref->bytes_offset = 0;
    ref->bytes_remaining = stream->len;
    ref->next_ref = NO_REF;

    if (was_empty) {
        assert(client_data->output.ref_head == NO_REF);
        assert(client_data->output.ref_tail == NO_REF);

        client_data->output.ref_head = ref_i;
        client_data->output.ref_tail = ref_i;
    } else {
        assert(client_data->output.ref_tail != NO_REF);
        assert(client_data->output.ref_head != NO_REF);

        OutputRef *tail_ref = ref_pool_get_unchecked(
                &server->ref_pool,
                client_data->output.ref_tail
                );

        tail_ref->next_ref = ref_i;
        client_data->output.ref_tail = ref_i;
    }

    client_data->output.bytes_pending += stream->len;
    stream->ref_count++;

    return was_empty;
}
