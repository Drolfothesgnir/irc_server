#include <stddef.h>
#include <assert.h>

#include "tcp_server_internals.h"
#include "client_registry.h"
#include "ref_pool.h"
#include "stream_pool.h"
#include "block_arena.h"

void consume_output(
        TCPServer *server,
        size_t n_bytes,
        int cfd
        )
{
    assert(server != NULL);

    if (n_bytes == 0)
        return;

    ClientData *client_data = client_registry_find(
            &server->client_registry,
            cfd
            );

    assert(client_data != NULL);
    assert(n_bytes <= client_data->output.bytes_pending);
    assert(client_data->output.ref_head != NO_REF);
    assert(client_data->output.ref_tail != NO_REF);

    /*
     * CONSUMING WHOLE CLIENT'S OUTPUT
     */
    if (n_bytes == client_data->output.bytes_pending) {
        drop_output(server, client_data);
        return;
    }

    /*
     * CONSUMING PART OF THE OUTPUT
     */
    size_t bytes_to_consume = n_bytes;
    size_t ref_i = client_data->output.ref_head;
    size_t ref_next;
    size_t ref_remaining;
    OutputRef *ref;
    while (bytes_to_consume > 0) {
        ref = ref_pool_get_unchecked(&server->ref_pool, ref_i);

        assert(ref->bytes_remaining > 0);
        ref_remaining = ref->bytes_remaining;

        /*
         * CONSUMING WHOLE REMAINDER OF REF
         */
        if (bytes_to_consume >= ref_remaining) {
            ref_next = drop_output_ref_unchecked(server, ref_i);
            client_data->output.ref_head = ref_next;

            bytes_to_consume -= ref_remaining;

            assert(client_data->output.bytes_pending >= ref_remaining);
            client_data->output.bytes_pending -= ref_remaining;

            if (bytes_to_consume == 0)
                return;

            assert(ref_next != NO_REF);

            ref_i = ref_next;
            continue;
        } 

        /*
         * CONSUMING PART OF THE REF
         */
        // does not modify the arena
        block_arena_calculate_offset_unchecked(
                &server->block_arena,

                /*
                 * block arena will modify these two values in case a block(s) will be consumed
                 */
                &ref->block_index, 
                &ref->bytes_offset,

                bytes_to_consume
                );

        ref->bytes_remaining -= bytes_to_consume;
        client_data->output.bytes_pending -= bytes_to_consume;
        return;
    }
}
