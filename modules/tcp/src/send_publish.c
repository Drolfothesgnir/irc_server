#include <stddef.h>
#include <assert.h>
#include <stdbool.h>

#include "tcp_server_internals.h"
#include "client_registry.h"
#include "ref_pool.h"
#include "stream_pool.h"

void send_publish(
    TCPServer *server,
    ClientData *client_data,
    bool was_empty,
    size_t stream_i,
    size_t head_block)
{
    size_t ref_i = ref_pool_alloc_unchecked(&server->ref_pool);
    OutputRef *ref = ref_pool_get_unchecked(&server->ref_pool, ref_i);

    ref->stream_index = stream_i;
    ref->block_index = head_block;
    ref->bytes_offset = 0;
    ref->next = NO_REF;

    if (was_empty) {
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
