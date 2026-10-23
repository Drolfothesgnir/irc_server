#include "tcp_errors_internals.h"
#include "tcp_errors_config.h"

static TCPError top_level_op(
    TCPOperation operation,
    TCPErrorCode code
);

TCPError tcp_error_ok(void)
{
    return top_level_op(TCP_OP_NONE, TCP_ERR_NONE);
}

TCPError tcp_error_config(
    TCPConfigField field,
    TCPConfigField related_field,
    TCPConfigReason reason,
    size_t value,
    size_t related_value
)
{
    return (TCPError) {
        .submodule = TCP_SUBM_NONE,
        .operation = TCP_OP_INIT,
        .code = TCP_ERR_INVALID_CONFIG,
        .context_type = TCP_ERROR_CONTEXT_CONFIG,

        .context.config = (TCPConfigErrorContext) {
            .field = field,
            .related_field = related_field,
            .reason = reason,
            .value = value,
            .related_value = related_value
        }

        .sys_err = 0
    };
}

TCPError tcp_error_alloc(
    TCPSubmodule submodule,
    TCPOperation operation
)
{
    TCPError err = top_level_op(
        operation,
        TCP_ERR_ALLOC_FAIL
    );

    err.submodule = submodule;

    return err;
}

TCPError tcp_error_sys(
    TCPSubmodule submodule,
    TCPOperation operation,
    int sys_err
)
{
    return (TCPError) {
        .submodule = submodule,
        .operation = operation,
        .code = TCP_ERR_SYS,
        .context_type = TCP_ERROR_CONTEXT_NONE,
        .sys_err = sys_err
    };
}

TCPError tcp_error_null_data(
    TCPOperation operation
)
{
    return top_level_op(
        operation,
        TCP_ERR_NULL_DATA
    );
}

TCPError tcp_error_message_too_long(
    TCPOperation operation
)
{
    return top_level_op(
        operation,
        TCP_ERR_MESSAGE_TOO_LONG
    );
}

TCPError tcp_error_client_not_found(
    TCPOperation operation
)
{
    return top_level_op(
        operation,
        TCP_ERR_CLIENT_NOT_FOUND
    );
}

static TCPError top_level_op(
    TCPOperation operation,
    TCPErrorCode code
)
{
    return (TCPError) {
        .submodule = TCP_SUBM_NONE,
        .operation = operation,
        .code = code,
        .context_type = TCP_ERROR_CONTEXT_NONE,
        .sys_err = 0
    };
}
