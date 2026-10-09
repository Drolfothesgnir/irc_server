#include <assert.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <string.h>
#include <errno.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"
#include "client_registry.h"
#include "ref_pool.h"
#include "block_arena.h"

#define SEND_IOV_MAX 64

static void advance_iovec(
    struct iovec **iov_ptr,
    size_t *iovlen_ptr,
    size_t bytes_sent
);

TCPError process_write_job(
    TCPServer *server,
    ClientData *client,
    int cfd
)
{
    assert(server != NULL);
    assert(client != NULL);
    assert(client->output.bytes_pending > 0);
    
    size_t bytes_pending = client->output.bytes_pending;
    size_t send_limit = server->config.max_send_bytes_per_client_per_step;
    assert(send_limit > 0);

    size_t byte_limit = (bytes_pending > send_limit) ? send_limit : bytes_pending;

    struct iovec iov[SEND_IOV_MAX];
    
    int iov_n = build_iovec(
        server,
        client,
        iov,
        byte_limit
    );
        
    size_t total_sent = 0;
    struct msghdr msg;

    memset(&msg, 0, sizeof(msg));
    msg.msg_iov = iov;
    msg.msg_iovlen = iov_n;

    while (total_sent < byte_limit) {
        ssize_t bytes_sent = sendmsg(cfd, &msg, MSG_NOSIGNAL);

        if (bytes_sent > 0) {
            consume_output(
                server,
                client,
                cfd,
                (size_t)bytes_sent
            );

            advance_iovec(
                &msg.msg_iov,
                &msg.msg_iovlen,
                (size_t)bytes_sent
            );

            total_sent += (size_t)bytes_sent;

            continue;
        }

        assert(bytes_sent != 0);
        
        int sys_err = errno;
        if (sys_err == EAGAIN || sys_err == EWOULDBLOCK) {
            return tcp_error_no_err();
        }

        switch (sys_err) {
            case EINTR:
                continue;

            case EPIPE:
            case ECONNRESET:
                drop_client_silent(server, cfd);

                tcp_events_push_unchecked(
                    &server->events,
                    cfd,
                    TCP_CLIENT_ERR_CONN,
                    NULL,
                    0
                );

                return tcp_error_no_err();

            case ENOMEM:
                return tcp_error_sys_err(server, sys_err);

            case EBADF:
            case EFAULT:
            case EINVAL:
            default:
            /*
             * This should not happen.
             */
            assert(!"process_write_job: internal invariat violation");
        }
    }

    if (client->output.bytes_pending == 0) {
        int sys_err = disable_epollout(server, cfd);
        if (sys_err != 0)
            return tcp_error_sys_err(server, sys_err);

        return tcp_error_no_err();
    }

    schedule_write(server, client, cfd);
    return tcp_error_no_err();
}

static void advance_iovec(
    struct iovec **iov_ptr,
    size_t *iovlen_ptr,
    size_t bytes_sent
)
{
    struct iovec *iov = *iov_ptr;
    int iovlen = *iovlen_ptr;
    int i = 0;

    while (bytes_sent > 0 && i < iovlen) {
        if (bytes_sent >= iov[i].iov_len) {
            bytes_sent -= iov[i].iov_len;
            i++;
        } else {
            iov[i].iov_base = (char *)iov[i].iov_base + bytes_sent;
            iov[i].iov_len -= bytes_sent;
            bytes_sent = 0;
        }
    }

    *iov_ptr = &iov[i];
    *iovlen_ptr = iovlen - i; 
}
