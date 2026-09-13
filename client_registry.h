#include <stddef.h>
#include <stdint.h>
#include <netinet/in.h>

#include "output_arena.h"
#define CLIENT_INACTIVE_INDEX SIZE_MAX

typedef enum {
    CLNT_REG_OK
    // ...
} ClientRegistryResult;

typedef struct {
    OutputChain output_meta; // i still don't know if i should store this data inside ClientRegistry
    struct sockaddr_in addr;
    size_t active_idx;
} ClientData;

typedef struct {
    ClientData *clients;
    size_t clients_capacity;

    int *active_clients;
    size_t active_capacity;
    size_t n_active_clients;

    size_t max_clients;
} ClientRegistry;

ClientRegistryResult client_registry_init(ClientRegistry *reg, size_t cap, size_t max_cap);
ClientRegistryResult client_registry_add(ClientRegistry *reg, int cfd, struct sockaddr_in addr);
ClientRegistryResult client_registry_remove(ClientRegistry *reg, int cfd);

/* client_registry_clear discards all active clients */
void client_registry_clear(ClientRegistry *reg);

void client_registry_destroy(ClientRegistry *reg);
