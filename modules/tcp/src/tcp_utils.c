#include <fcntl.h>
#include <stddef.h>
#include <assert.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"

int reopen_reserve_fd(TCPServer *server)
{
    assert(server != NULL);
    assert(server->reserve_fd == -1);

    int reserve_fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
    if (reserve_fd < 0)
        return tcp_error_sys_err(server, reserve_fd);

    server->reserve_fd = reserve_fd;

    return 0;
}
