#include <stddef.h>

typedef enum {
    TCP_BYTES_RECEIVED,
    TCP_CLIENT_ACCEPTED,
    TCP_CLIENT_DISCONNECTED
    // ...
} TCPEventType;

typedef struct {
    int cfd;
    TCPEventType event_type;
    size_t data_idx;
    size_t data_len;
} TCPEventDescriptor;

typedef struct {
    TCPEventDescriptor *events;
    unsigned char *data;
    size_t n_events;
    size_t data_byte_offset;
} TCPEvents;
