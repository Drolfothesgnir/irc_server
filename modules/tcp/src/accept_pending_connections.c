#include <assert.h>
#include <stddef.h>
#include <stdbool.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"
#include "client_registry.h"
#include "tcp_events.h"

TCPError accept_pending_connections(TCPServer *server)
{
    assert(server != NULL);

    AccConnResult res;
    TCPError err = tcp_error_ok();

    while (1) {
        res = accept_connection(server);

        switch (res.status) {
            case ACC_CONN_NO_CONN:
                return tcp_error_ok();

            case ACC_CONN_OK:
                continue;

            case ACC_CONN_ERR_SYS:
                err = tcp_error_sys(
                    TCP_SUBM_NONE,
                    TCP_OP_STEP,
                    res.sys_err
                );
                break;

            case ACC_CONN_ERR_CLIENT_REGISTRY:
                err = tcp_error_client_registry_err(
                    server,
                    res.cr_status
                );
                break;

            case ACC_CONN_ERR_TCP_EVENTS:
                err = tcp_error_tcp_events_err(
                    server,
                    res.tcpev_status
                );
                break;

            case ACC_CONN_ERR_INTERNAL:
            default:
                assert(!"accept_connection(): internal invariant failure");
                // err = tcp_error_internal(server);
                break;
        }

        int sys_err = drop_pending_connections(server);
        if (sys_err != 0)
            return tcp_error_sys(
                TCP_SUBM_NONE,
                TCP_OP_STEP,
                sys_err
            );

        return err;
    }
}
