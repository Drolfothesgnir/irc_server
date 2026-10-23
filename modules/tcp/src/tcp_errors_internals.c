#include "tcp_errors_internals.h"
#include "tcp_errors_config.h"

TCPError tcp_error_no_err(void)
{
    return (TCPError) {
        .submodule = TCP_SUBM_NONE,
        .operation = TCP_OP_NONE,
        .code = TCP_ERR_NONE,
        .context_type = TCP_ERROR_CONTEXT_NONE,
        .sys_err = 0
    };
}

TCPError tcp_error_config_err(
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

TCPError tcp_error_alloc_err(
    TCPSubmodule submodule,
    TCPOperation operation
)
{
    return (TCPError) {
        .submodule = submodule,
        .operation = operation,
        .code = TCP_ERR_ALLOC_FAIL,
        .context_type = TCP_ERROR_CONTEXT_NONE,
        .sys_err = 0
    };
}

TCPError tcp_error_sys_err(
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

TCPError tcp_error_null_data_err(TCPOperation operation)
{
    return (TCPError) {
        .submodule = TCP_SUBM_NONE,
        .operation = operation,
        .code = TCP_ERR_NULL_DATA,
        .context_type = TCP_ERROR_CONTEXT_NONE,
        .sys_err = 0
    };
}
