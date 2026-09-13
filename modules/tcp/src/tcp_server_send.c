#include <stddef.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>

#include "tcp_server.h"
#include "tcp_errors_internals.h"
#include "client_registry.h"
#include "ref_pool.h"
#include "stream_pool.h"
#include "block_arena.h"

// likely will go into tcp_internals.h
static struct send_result {
    size_t bytes_sent;
    int sys_err;
};

// likely will go into tcp_internals.h
static struct send_result send_data(
    int cfd, 
    const unsigned char *data,
    size_t len,
    size_t send_budget
);

// likely will go into tcp_internals.h
static TCPError enqueue_data(
    TCPServer *server,
    int cfd,
    const unsigned char *data,
    size_t len
);

TCPError tcp_server_send(
        TCPServer *server,
        int cfd,
        const unsigned char *data,
        size_t len
        )
{
    if (server == NULL)
        return tcp_error_null_server(TCP_OP_SEND);

    if (data == NULL || len == 0)
        return tcp_error_null_empty_data(TCP_OP_SEND);

    bool client_active;
    // we haven't discussed this method but it's essentially returns true
    // if cfd is registered without need of expose client registry's internals
    ClientRegistryResult cr_res = client_registry_is_active(&server->reg, cfd, &client_active);
    if (cr_res != CLIENT_REGISTRY_OK)
        // do return TCPError based on result
        // maybe use some helper

    if (!client_active)
        return tcp_error_client_not_found(TCP_OP_SEND);

    // for case when some bytes were sent without enqueuing
    size_t offset = 0;

    // if client's output queue is empty attempt to send the message
    // without storing it first
    if (server->reg.clients[cfd].bytes_pending == 0) {
        struct send_result res = send_data(
            cfd, 
            data, 
            len, 
            server->config.max_send_bytes_per_client
        );

        if (res.sys_err != 0) {
            // actually this is the place to decide what to do next
            // if client connection wasn't shutdown then save bytes
            // in the queue and return an error. 
            // if this was a case then remove client's data from the registry
            // and return an error
        }

        // if all bytes were send the job is - done return success
        if (res.bytes_sent == len)
            return tcp_error_no_err();

        // otherwise enqueue the data remains
        offset = res.bytes_sent;
    }

    return enqueue_data(
        server,
        cfd,
        data + offset,
        len - offset
    );
}

static struct send_result send_data(
    int cfd, 
    const unsigned char *data,
    size_t len,
    size_t send_budget
)
{
    struct send_result res = {0};
    ssize_t result;

    while (res.bytes_sent < len && res.bytes_sent < send_budget) {
        result = send(
            cfd,
            data + res.bytes_sent,
            len - res.bytes_sent
            MSG_NOSIGNAL
        );

        if (result == -1) {
            res.sys_err = errno;
            return res;
        }

        res.bytes_sent += result;
    }

    return res;
}

static TCPError enqueue_data(
TCPServer *server,
int cfd,
const unsigned char *data,
size_t len
) {
    // this method presumed to be internal so i'll skip pionters and
    // some sanity checks there
    // we assume cfd is ok
    
    // 1. check resources availability
    bool ref_available;
    bool stream_available;
    bool blocks_available;

    RefPoolResult rp_res = ref_pool_slots_available(
        &server->ref_pool,
        1,
        &ref_available
    );

    if (rp_res != REF_POOL_OK)
        // handle error - return TCPError based on the result

    StreamPoolResult sp_res = stream_pool_slots_available(
        &server->stream_pool,
        1,
        &stream_available
    );

    if (sp_res != STREAM_POOL_OK)
        // same stuff

    // pay attention that block arena availability is measured in bytes
    // why streams and refs measured in places/slots
    BlockArenaResult ba_res = block_arena_bytes_available(
        &server->block_arena,
        len,
        &blocks_available
    );

    if (ba_res != BLOCK_ARENA_OK)
        // same stuff

    // 2. reserve resources
    if (!ref_available) {
        rp_res = ref_pool_reserve_slots(
            &server->ref_pool,
            1
        );

        if (rp_res != REF_POOL_OK) {
            // handle allocation error...
            // i forgot edge cases
        }
    }

    if (!stream_available) {
        sp_res = stream_pool_reserve_slots(
            &server->stream_pool,
            1
        );

        if (sp_res != STREAM_POOL_OK) {
            // handle allocation error...
            // i forgot edge cases
        }    
    }

    if (!blocks_available) {
        ba_res = block_arena_reserve_bytes(
            &server->block_arena,
            len
        );

        if (ba_res != BLOCK_ARENA_OK) {
            // handle allocation error...
            // i forgot edge cases
        }
    }

    // 3. write acutal data into the output queue
    // 3.1 append stream
    // my head hurts...
