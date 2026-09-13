#ifndef TCP_ERRORS_H
#define TCP_ERRORS_H

#include <stddef.h>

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
    CLIENT_REGISTRY_ADD
} TCPOperation;

typedef enum {
    TCP_ERR_NONE = 0,
    TCP_ERR_NULL_ARGUMENT,
    TCP_ERR_OUT_OF_MEMORY
} TCPErrorCode;

typedef struct {
    TCPSubmodule submodule;
    TCPOperation operaion;
    TCPErrorCode code;
    char *description;
    size_t desc_len;
    int sys_errno;
} TCPError;

#endif
