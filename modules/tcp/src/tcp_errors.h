#ifndef TCP_ERRORS_H
#define TCP_ERRORS_H

#include <stddef.h>
#include <stdbool.h>

#include "tcp_errors_config.h"

typedef enum {
    TCP_SUBM_NONE = 0,
    TCP_SUBM_BLOCK_ARENA,
    TCP_SUBM_STREAM_POOL,
    TCP_SUBM_REF_POOL,
    TCP_SUBM_CLIENT_REGISTRY,
    TCP_SUBM_EVENTS
} TCPSubmodule;

typedef enum {
    TCP_OP_NONE = 0,
    TCP_OP_INIT,
    TCP_OP_SEND,
    TCP_OP_SEND_MULTIPLE,
    TCP_OP_SEND_ALL,
    TCP_OP_STEP,
    TCP_OP_CLIENT_REGISTRY_ADD
} TCPOperation;

typedef enum {
    TCP_ERR_NONE = 0,
    TCP_ERR_NULL_ARGUMENT,
    TCP_ERR_OUT_OF_MEMORY,
    TCP_ERR_INVALID_CONFIG,
    TCP_ERR_ALLOC_FAIL,
    TCP_ERR_SYS,
    TCP_ERR_NULL_DATA,
    TCP_ERR_MESSAGE_TOO_LONG,
    TCP_ERR_CLIENT_NOT_FOUND,
    TCP_ERR_CLIENT_OUTPUT_OVERFLOW
} TCPErrorCode;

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
