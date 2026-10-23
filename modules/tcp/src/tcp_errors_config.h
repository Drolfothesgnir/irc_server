#ifndef TCP_ERRORS_CONFIG_H
#define TCP_ERRORS_CONFIG_H

typedef enum {
    TCP_CONFIG_NONE = 0,
    TCP_CONFIG_MAX_PENDING_BYTES_PER_CLIENT,
    TCP_CONFIG_MAX_MESSAGE_SIZE,
    TCP_CONFIG_MAX_SEND_BYTES_PER_CLIENT_PER_STEP,
    TCP_CONFIG_MAX_READ_BYTES_PER_CLIENT_PER_STEP,
    TCP_CONFIG_MAX_EPOLL_EVENTS,
    TCP_CONFIG_PORT
} TCPConfigField;

typedef enum {
    TCP_CONFIG_REASON_ZERO_VALUE = 0,
    TCP_CONFIG_REASON_GT,
    TCP_CONFIG_REASON_NEGATIVE
} TCPConfigReason;

typedef struct {
    TCPConfigField field;
    TCPConfigField related_field;
    TCPConfigReason reason;

    size_t value;
    size_t related_value;
} TCPConfigErrorContext;

#endif
