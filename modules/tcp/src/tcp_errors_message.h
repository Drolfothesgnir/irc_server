#ifndef TCP_ERRORS_MESSAGE_H
#define TCP_ERRORS_MESSAGE_H

#include <stddef.h>

typedef enum {
    TCP_MESSAGE_TOO_LONG
} TCPMessageReason;

typedef struct {
    TCPMessageReason reason;
    size_t value;
    size_t related_value;
} TCPMessageErrorContext;

#endif
