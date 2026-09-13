typedef enum {
    TCP_SUBM_CLNT_REG,
    TCP_SUBM_OUT_AR,
    TCP_SUBM_EVENTS,
    MAX_SUBMS
} TCPSubmodule;

static const char *submod_names[] = {
    [TCP_SUBM_CLNT_REG] = "client_registry",
    [TCP_SUBM_OUT_AR] = "output_arena",
    [TCP_SUBM_EVENTS] = "events"
};
    
