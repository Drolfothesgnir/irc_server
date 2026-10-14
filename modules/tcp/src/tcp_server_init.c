#include <stdlib.h>
#include <sys/epoll.h>

#include "tcp_server.h"
#include "tcp_server_internals.h"
#include "tcp_error_internals.h"
#include "block_arena.h"
#include "stream_pool.h"
#include "ref_pool.h"
#include "typed_list.h"

TCPError tcp_server_init(
    TCPServer *server,
    TCPServerConfig config
)
{
    assert(server != NULL);

    TCPError err;

    /*
     * CONFIG VALIDATION
     */
    err = validate_config(&config);
    if (tcp_error_is(err))
        return err;
    
    /*
     * BLOCK ARENA INIT
     */
    BlockArenaResult ba_res = block_arena_init(
        &server->block_arena,
        config.block_arena_block_size,
        config.block_arena_capacity,
        config.block_arena_max_capacity
    );
    if (ba_res != BLOCK_ARENA_OK)
        return tcp_error_block_arena_err(
            ba_res,
            TCP_OP_INIT
        );

    /*
     * STREAM POOL INIT
     */
    StreamPoolResult sp_res = stream_pool_init(
        &server->stream_pool,
        config.stream_pool_capacity,
        config.stream_pool_max_capacity
    );
    if (sp_res != STREAM_POOL_OK) {
        err = tcp_error_stream_pool_err(
            sp_res,
            TCP_OP_INIT
        );
        goto err_stream_pool;
    }

    /*
     * REF POOL INIT
     */
    RefPoolResult rp_res = ref_pool_init(
        &server->ref_pool,
        config.ref_pool_capacity,
        config.ref_pool_max_capacity
    );
    if (rp_res != REF_POOL_OK) {
        err = tcp_error_ref_pool_err(
            rp_res,
            TCP_OP_INIT
        );
        goto err_ref_pool;
    }

    /*
     * CLIENT REGISTRY INIT
     */
    ClientRegistryResult cr_res = client_registry_init(
        &server->client_registry,
        config.client_registry_clients_capacity,
        config.client_registry_active_capacity,
        config.client_registry_max_clients
    );
    if (cr_res != CLIENT_REGISTRY_OK) {
        err = tcp_error_client_registry_err(
            cr_res,
            TCP_OP_INIT
        );
        goto err_client_registry;
    }

    /*
     * TCP EVENTS INIT
     */
    TCPEventsResult ev_res = tcp_events_init(
        &server->events,
        config.events_events_capacity,
        config.events_events_max_capacity,
        config.events_data_capacity,
        config.events_data_max_capacity
    );
    if (ev_res != TCP_EVENTS_OK) {
        err = tcp_error_tcp_events_err(
            ev_res,
            TCP_OP_INIT
        );
        goto err_tcp_events;
    }

    /*
     * READ QUEUE INIT
     */
    ListResult l_res;
    l_res = io_queue_init(
        &server->read_queue,
        config.read_queue_capacity,
        config.read_queue_max_capacity
    );
    if (l_res != LIST_OK) {
        err = tcp_error_read_queue_err(
            l_res,
            TCP_OP_INIT
        );
        goto err_read_queue;
    }

    /*
     * WRITE QUEUE INIT
     */
    l_res = io_queue_init(
        &server->write_queue,
        config.write_queue_capacity,
        config.write_queue_max_capacity
    );
    if (l_res != LIST_OK) {
        err = tcp_error_write_queue_err(
            l_res,
            TCP_OP_INIT
        );
        goto err_write_queue;
    }

    /*
     * SEND FAILURE REPORT INIT
     */
    l_res = SendFailureReport_init(
        &server->send_report,
        config.send_failure_report_capacity,
        config.send_failure_report_max_capacity
    );
    if (l_res != LIST_OK) {
        err = tcp_error_send_failure_report_err(
            l_res,
            TCP_OP_INIT
        );
        goto err_send_failure_report;
    }

    /*
     * SEND TARGETS INIT
     */
    l_res = SendTargets_init(
        &server->send_targets,
        config.send_targets_capacity,
        config.send_targets_max_capacity
    );
    if (l_res != LIST_OK) {
        err = tcp_error_send_targets_err(
            l_res,
            TCP_OP_INIT
        );
        goto err_send_targets;
    }

    /*
     * EPOLL EVENTS ALLOC
     */
    server->epoll_events = malloc(
        config.max_epoll_events * sizeof(struct epoll_event)
    );
    if (server->epoll_events == NULL) {
        // different name maybe?
        err = tcp_error_alloc(TCP_OP_INIT);
        goto err_send_targets;
    }

    /*
     * OPEN RESERVE FD
     */
    int sys_err = reopen_reserve_fd(server);
    if (sys_err != 0) {
        err = tcp_error_sys_err(
            sys_err,
            TCP_OP_INIT
        );
        goto err_reserve_fd;
    }

    /*
     * ESTABLISH TCP EPOLL SERVER
     */
    sys_err = establish_epoll_server(
        config.port,
        &server->server_fd,
        &server->epoll_fd
    );
    if (sys_err != 0) {
        err = tcp_error_sys_err(
            sys_err,
            TCP_OP_INIT
        );
        goto err_epoll_server;
    }

    return tcp_error_no_err();

    err_epoll_server:
        close(server->reserve_fd);
        server->reserve_fd = -1;
        server->server_fd = -1;
        server->epoll_fd = -1;
    err_reserve_fd:
        free(server->epoll_events);
        server->epoll_events = NULL;
    err_send_targets:
        SendFailureReport_destroy(&server->send-report);
    err_send_failure_report:
        io_queue_destroy(&server->write_queue);
    err_write_queue:
        io_queue_destroy(&server->read_queue);
    err_read_queue:
        tcp_events_destroy(&server->events);
    err_tcp_events:
        client_registry_destroy(&server->client_registry);
    err_client_registry:
        ref_pool_destroy(&server->ref_pool);
    err_ref_pool:
        stream_pool_destroy(&server->stream_pool);
    err_stream_pool:
        block_arena_destroy(&server->block_arena);
    return err;
}
