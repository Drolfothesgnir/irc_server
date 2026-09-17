#ifndef BLOCK_ARENA_H
#define BLOCK_ARENA_H

#include <stdint.h>
#include <stddef.h>

#define NO_BLOCK SIZE_MAX

typedef struct {
    size_t used;
    size_t next;
} BlockMeta;

typedef struct {
    BlockMeta *blocks;
    unsigned char *data;

    size_t block_size;
    size_t capacity;
    size_t max_capacity;
    
    size_t free_head;
    size_t free_count;
} BlockArena;

#endif
