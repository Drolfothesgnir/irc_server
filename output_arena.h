#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define OUT_AR_MAX_BYTE_CAP (1 << 16)
#define NO_BLOCK SIZE_MAX

typedef struct {
    size_t used;
    size_t next;
} BlockMeta;

typedef enum {
    OUT_AR_OK
    // ...
} OutputArenaResult;

typedef struct {
    BlockMeta *blocks;
    unsigned char *data;

    size_t block_size;
    size_t capacity;
    size_t max_capacity;

    size_t free_head;
    size_t free_count;
} OutputArena;

typedef struct {
    size_t head;
    size_t tail;
    size_t head_offset;
    size_t bytes_pending;
} OutputChain;

/* 
output_data_block represents view of the part of the data.
Example usage:
    // q is already initialized OutputArena
    struct output_data_block dblock = {0};
    OutputArenaResult res = ouput_queue_get_data_block(*ar, 1, 512, &dblock);
    while (res == OUT_Q_OK && dblock.next_block != NO_BLOCK) {
        read_from(dblock.src, dblock.len);
        res = ouput_queue_get_data_block(*ar, dblock.next, 0, &dblock);
    }

    // ---------- sendmsg() ---------- 
    struct output_data_block dblock = {0};
    size_t n_blocks = get_block_count(...);
    size_t i;
    struct iovec iov[n_blocks];

    OutputArenaResult res = ouput_queue_get_data_block(*ar, 1, 512, &dblock);
    for (i = 0; i < n_blocks && res == OUT_AR_OK && dblock.next_block != NO_BLOCK; i++) {
        iov[i].iov_base = dblock.src;
        iov[i].iov_len = dblock.len;
        res = ouput_queue_get_data_block(*ar, dblock.next, 0, &dblock);
    }

    struct msghdr msg;
    msg.msg_iov = iov;
    msg.msg_iovlen = n_blocks;
    ...
    ssize_t bytes_sent = sendmsg(client_fd, &msg, 0);
*/
struct output_data_block {
    /* src is a pointer to the start of the unused data */
    const char *src;

    /* len is a count of unused bytes in this block */
    size_t len;

    /*
    next_block is an index of the next block in the chain.
    It will be equal to NO_BLOCK if the cell is last in the chain.
    */
    size_t next_block;
};

OutputArenaResult output_arena_init(
    OutputArena *ar,
    size_t block_size,
    size_t block_cap,
    size_t max_blocks
);

OutputArenaResult output_arena_push_stream(
    OutputArena *ar,
    OutputChain *chain,
    const unsigned char *stream,
    size_t len
);

OutputArenaResult output_arena_get_data_block(
    const OutputArena *ar,
    const OutputChain *chain,
    struct output_data_chunk *pblock
)

/* 
output_arena_consume exclude first N bytes from the chain where N = bytes_to_consume.
If entire block(s) were excluded *pnew_head will be index of the new chain head.
If all blocks were excluded *pnew_head will equal NO_BLOCK
*/
OutputArenaResult output_arena_consume(
    OutputArena *ar,
    OutputChain *chain,
    size_t bytes_to_consume,
);

/* output_arena_discard frees all blocks in the chain starting at chain_head */
OutputArenaResult output_arena_discard(
    OutputArena *ar,
    OutputChain *chain
);

void output_arena_destroy(OutputArena *ar);
