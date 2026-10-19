#ifndef TCP_ERRORS_H
#define TCP_ERRORS_H

#include <stddef.h>
#include <stdbool.h>

typedef enum {
    TCP_SUBM_GLOBAL = 0,
    TCP_SUBM_BLOCK_ARENA,
    TCP_SUBM_STREAM_POOL,
    TCP_SUBM_REF_POOL,
    TCP_SUBM_CLIENT_REGISTRY,
    TCP_SUBM_EVENTS
} TCPSubmodule;

typedef enum {
    TCP_OP_NONE = 0,
    TCP_OP_SEND,
    TCP_OP_CLIENT_REGISTRY_ADD
} TCPOperation;

typedef enum {
    TCP_ERR_NONE = 0,
    TCP_ERR_NULL_ARGUMENT,
    TCP_ERR_OUT_OF_MEMORY
} TCPErrorCode;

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
    TCP_REASON_ZERO_VALUE = 0,
    TCP_REASON_GT,
    TCP_REASON_NEGATIVE
} TCPConfigReason;

typedef struct {
    TCPConfigField field;
    TCPConfigField related_field;
    TCPConfigReason reason;

    size_t value;
    size_t related_value;
} TCPConfigErrorContext;

typedef enum {
    TCP_ERROR_CONTEXT_NONE = 0,
    TCP_ERROR_CONTEXT_CONFIG
    // ...
} TCPErrorContext;

typedef struct {
    TCPSubmodule submodule;
    TCPOperation operaion;
    TCPErrorCode code;
    TCPErrorContextType context_type;

    union {
        TCPConfigErrorContext config;
    } context;

    int sys_errno;
} TCPError;

bool tcp_error_is(TCPError err);

const char *tcp_error_code_string(TCPErrorCode code);

const char *tcp_submodule_string(TCPSubmodule submodule);

const char *tcp_operation_string(TCPOperation operation);

size_t tcp_error_format(
    const TCPError *err,
    char *buf,
    size_t buf_size
);

#endif
