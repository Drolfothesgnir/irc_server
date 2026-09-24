#include <stddef.h>
#include <assert.h>
#include <unistd.h>

#include "client_registry.h"
#include "stream_pool.h"
#include "ref_pool.h"
#include "block_arena.h"
#include "tcp_server_internals.h"

/*
 * NOTE: parts of this function will likely be extracted into helpers, since
 * other functions, like consume() for example, might perform similar actions.
 */
void drop_client_silent(TCPServer *server, int cfd)
{
    assert(server != NULL);

    ClientData *client_data = client_registry_find(
        &server->client_registry,
        cfd
    );

    if (client_data == NULL)
        return;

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
        size_t ref_next;
        OutputStream *stream;
        OutputRef *ref;
        while (ref_i != NO_REF) {
            /*
             * FREEING STREAMS
             */
            ref = ref_pool_get_unchecked(&server->ref_pool, ref_i);
            assert(ref != NULL);

            ref_next = ref->next;

            stream = stream_pool_get_unchecked(&server->stream_pool, ref->stream_index);
            assert(stream != NULL);
            assert(stream->head_block != NO_BLOCK);
            assert(stream->tail_block != NO_BLOCK);

            stream->ref_count--;

            if (stream->ref_count == 0) {
                /*
                 * FREEING DATA BLOCKS
                 */
                block_arena_free_unchecked(&server->block_arena, stream->head_block);

                stream_pool_free_unchecked(&server->stream_pool, ref->stream_index);
            }

            ref_pool_free_unchecked(&server->ref_pool, ref_i);
            ref_i = ref_next;
        }
    }

    /*
     * CLOSING FILE DESCRIPTOR
     */
    close(cfd);

    /*
     * REMOVING CLIENT DATA
     */
    client_registry_remove_unchecked(&server->client_registry, cfd);
}
