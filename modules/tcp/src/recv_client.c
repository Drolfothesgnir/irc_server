#include <assert.h>
#include <sys/types.h>
#include <errno.h>
#include <sys/socket.h>

#include "tcp_server_internals.h"

ReadResult recv_client(
    int cfd,
    unsigned char *buf,
    size_t limit
)
{
    assert(buf != NULL);

    size_t total = 0;

    while (total < limit) {
        ssize_t n = recv(
            cfd,
            buf + total,
            limit - total,
            0
        );

        if (n > 0) {
            total += (size_t)n;
            continue;
        }

        if (n == 0)
            return (ReadResult) {
                .status = READ_CLOSED,
                .bytes_read = total,
                .sys_err = 0
            };

        int err = errno;

        if (err == EINTR)
            continue;

        if (err == EAGAIN || err == EWOULDBLOCK)
            return (ReadResult) {
                .status = READ_DRAINED,
                .bytes_read = total,
                .sys_err = 0
            };

        if (err == ECONNRESET || err == ETIMEDOUT)
            return (ReadResult) {
                .status = READ_ERR_CLIENT,
                .bytes_read = total,
                .sys_err = err
            };

        return (ReadResult) {
            .status = READ_ERR_SYS,
            .bytes_read = total,
            .sys_err = err
        };
    }

    return (ReadResult) {
        .status = READ_BUDGET_EXHAUSTED,
        .bytes_read = total,
        .sys_err = 0
    };
}
