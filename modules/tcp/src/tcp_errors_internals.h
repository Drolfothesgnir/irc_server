#ifndef TCP_ERRORS_INTERNALS_H
#define TCP_ERRORS_INTERNALS_H

#include "tcp_errors.h"

TCPError tcp_error_no_err();
TCPError tcp_error_null_server(TCPOperation op);
TCPError tcp_error_client_not_found(TCPOperation op);
TCPError tcp_error_null_empty_data(TCPOperation op);

#endif
