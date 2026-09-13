#include <stddef.h>

#include "output_arena.h"
#include "client_registry.h"
#include "tcp_events.h"

typedef struct {
    OutputArena out_ar;
    ClientRegistry reg;
} TCPServer;

typedef enum {
    TCP_OK,
    // ...
} TCPResult;

struct tcp_server_config {
    size_t client_registry_n_clients;
    size_t client_registry_max_clients;
    size_t output_arena_block_size;
    size_t output_arena_n_blocks;
    size_t output_arena_max_blocks;
    // ...
};

struct tcp_server_config tcp_server_new_default_config(void);

TCPResult tcp_server_init(TCPServer *server, struct tcp_server_config cfg);
TCPResult tcp_server_send_stream(TCPServer *server, int cfd, const unsigned char *stream, size_t len);
TCPResult tcp_server_disconnect_client(TCPServer *server, int cfd);
TCPResult tcp_server_wait_for_events(TCPServer *server, TCPEvents *events);
void tcp_server_shutdown(TCPServer *server);
