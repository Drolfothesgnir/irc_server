#include <stddef.h>
#include <assert.h>

#include "client_registry.h"
#include "stream_pool.h"
#include "ref_pool.h"
#include "block_arena.h"
#include "tcp_server_internals.h"

void drop_output(TCPServer *server, ClientData *client_data)
{
    assert(server != NULL);
    assert(client_data != NULL);

    /*
     * FREEING REFS
     */
    if (client_data->output.bytes_pending == 0) {
        assert(client_data->output.ref_head == NO_REF);
        assert(client_data->output.ref_tail == NO_REF);
    } else {
        assert(client_data->output.ref_head != NO_REF);
        assert(client_data->output.ref_tail != NO_REF);

        size_t ref_i = client_data->output.ref_head;
        while (ref_i != NO_REF)
            ref_i = drop_output_ref_unchecked(server, ref_i);
    }

    client_data->output.bytes_pending = 0;
    client_data->output.ref_head = NO_REF;
    client_data->output.ref_tail = NO_REF;
}
