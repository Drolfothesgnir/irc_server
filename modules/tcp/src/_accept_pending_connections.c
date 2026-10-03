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
    TCPError err = tcp_error_no_err();
    bool drop_pending = false;

    while (1) {
        res = accept_connection(server);

        switch (res.status) {
            case ACC_CONN_NO_CONN:
                return tcp_error_no_err();

            case ACC_CONN_OK:
                continue;

            case ACC_CONN_ERR_SYS:
                drop_pending = true;
                err = tcp_error_sys_err(
                    server,
                    res.sys_err
                );
                break;

            case ACC_CONN_ERR_CLIENT_REGISTRY:
                drop_pending = true;
                err = tcp_error_client_registry_err(
                    server,
                    res.cr_status
                );
                break;

            case ACC_CONN_ERR_TCP_EVENTS:
                drop_pending = true;
                err = tcp_error_tcp_events_err(
                    server,
                    res.tcpev_status
                );
                break;

            default:
                drop_pending = true;
                err = tcp_error_unknown_err(
                    server
                );
                break;
        }
    }

    if (drop_pending) {
        int sys_err = drop_pending_connections(server);
        if (sys_err != 0)
            return tcp_error_sys_err(server, sys_err);
    }

    return err;
}
