#include <assert.h>
#include <stdio.h>

#include "../src/tcp_server.h"
#include "tcp_server_tests.h"

void tcp_server_init_NULLServer_Fail(void) {
    TCPStatus status = tcp_server_init(NULL, 0, 0, 0);
    assert(status.code == TCP_ERR_INVALID_ARGUMENT);
}

void lifecycle_test_all(void) {
    tcp_server_init_NULLServer_Fail();

    printf("[TCP Server]: all tests passed\n");
}
