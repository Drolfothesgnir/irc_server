#include <assert.h>
#include <stddef.h>

#include "tcp_server.h"
#include "tcp_events.h"
#include "send_failure_report.h"
#include "tcp_server_internals.h"

void tcp_server_disconnect(
    TCPServer *server,
    int cfd
)
{
    drop_client_silent(server, cfd);
}

TCPEventList tcp_server_get_const_events_unchecked(
    const TCPServer *server
)
{
    assert(server != NULL);

    return tcp_events_get_const_event_list_unchecked(
        &server->events
    );
}

TCPSendFailureList tcp_server_get_const_send_failures_unchecked(
    const TCPServer *server
)
{
    assert(server != NULL);

    return send_failure_report_get_const_failures_unchecked(
        &server->send_report
    );
}
