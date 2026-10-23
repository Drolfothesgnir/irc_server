#ifndef TCP_ERRORS_INTERNALS_H
#define TCP_ERRORS_INTERNALS_H

#include <stddef.h>

#include "tcp_errors.h"
#include "tcp_errors_config.h"
#include "client_registry.h"

/*
 * tcp_error_no_err returns a TCPError with TCP_ERR_NONE code,
 * which means OK.
 */
TCPError tcp_error_no_err(void);

/*
 * tcp_error_config_err describes an error which occured during validation of the config inside tcp_server_init.
 */
TCPError tcp_error_config_err(
    TCPConfigField field,
    TCPConfigField related_field,
    TCPConfigReason reason,
    size_t value,
    size_t related_value
);

/*
 * tcp_error_alloc_err returns a TCPError which describes
 * a module and an operation in which malloc/calloc/realloc
 * syscall failed.
 */
TCPError tcp_error_alloc_err(
    TCPSubmodule submodule,
    TCPOperation operation
);

/*
 * tcp_error_sys_err describes a system error inside the provided`module` and
 * `operation`.
 */
TCPError tcp_error_sys_err(
    TCPSubmodule submodule,
    TCPOperation operation,
    int sys_err
);

/*
 * tcp_error_null_data describes an error which occures when NULL is passed to
 * one of send methods.
 */
TCPError tcp_error_null_data_err(TCPOperation operation);

/*
 * tcp_error_message_too_long describes an error which occures when the send data
 * provided to one of send methods is longer than allowed.
 */
TCPError tcp_error_message_too_long(TCPOperation operation);

TCPError tcp_error_client_not_found(TCPOperation operation);

/*
 * tcp_error_client_output_overflow describes an error which occures when available
 * space inside client's output queue is not enough to contain the message provided.
 * It's relevant for send methods.
 */
TCPError tcp_error_client_output_overflow(TCPOperation operation);

TCPError tcp_error_client_registry_err(CientRegistryResult res, TCPOperation op);

#endif
