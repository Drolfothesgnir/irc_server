#include <assert.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/uio.h>

#include "tcp_server_internals.h"
#include "client_registry.h"
#include "ref_pool.h"
#include "block_arena.h"

BuildIOVecResult build_iovec(
    TCPServer *server,
    ClientData *client,
    struct iovec *iov,
    size_t iov_capacity,
    size_t byte_limit
)
{
    OutputRef *ref;
    size_t next_ref = client->output.ref_head;
    size_t total_described = 0;
    size_t i = 0;

    while (
        next_ref != NO_REF &&
        i < iov_capacity &&
        total_described < byte_limit
    ) {
        /*
         * OutputRef represents one client's pending consumption of an
         * entire OutputStream.
         *
         * block_index + bytes_offset identify the first unsent byte.
         * unsent_bytes is the number of bytes remaining from that position
         * to the end of the stream.
         *
         * typedef struct {
         *  size_t stream_index;
         *  size_t block_index;
         *  size_t bytes_offset;
         *  size_t bytes_remaining;
         *  size_t next_ref;
         * } OutputRef;
         */
        ref = ref_pool_get_unchecked(
            &server->ref_pool,
            next_ref
        );
        assert(ref != NULL);
        assert(ref->bytes_remaining > 0);

        /*
         * typedef struct {
         *  const unsigned char *src;
         *
         *  // number of bytes in this block
         *  // starting from src and until
         *  // end of block or end of data.
         *  size_t data_len; 
         *
         *  size_t next_block;
         * } OutputBlock;
         */
        OutputBlock block;
        size_t len;
        size_t next_block = ref->block_index;
        size_t offset = ref->bytes_offset;

        while (
            next_block != NO_BLOCK &&
            i < iov_capacity &&
            total_described < byte_limit
        ) {
            block = block_arena_get_data_block(
                &server->block_arena,
                next_block,
                offset
            );

            assert(block.len > 0);
            assert(block.src != NULL);

            if (total_described + block.data_len > byte_limit) {
                len = byte_limit - total_described;
                total_described = byte_limit;
            } else {
                len = block.data_len;
                total_described += block.data_len;
            }

            iov[i].iov_base = block.src;
            iov[i].iov_len = len;

            next_block = block.next_block;
            offset = 0;
            i++;
        }

        next_ref = ref->next_ref;
    }

    return (BuildIOVecResult) {
        .iov_count = i,
        .bytes_described = total_described
    };
}
