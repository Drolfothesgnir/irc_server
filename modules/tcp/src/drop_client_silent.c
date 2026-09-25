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

    drop_output(server, client_data);

    /*
     * REMOVING CLIENT DATA
     */
    client_registry_remove_unchecked(&server->client_registry, cfd);

    /*
     * CLOSING FILE DESCRIPTOR
     */
    close(cfd);
}
