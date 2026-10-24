#ifndef TCP_SERVER_INTERNALS_H
#define TCP_SERVER_INTERNALS_H

#include <stddef.h>
#include <stdbool.h>
#include <sys/epoll.h>

#include "tcp_server.h"
#include "tcp_errors.h"
#include "client_registry.h"

#define CLIENT_EPOLL_BASE (EPOLLIN | EPOLLRDHUP | EPOLLET)

/*
 * SEND_IOV_MAX is the maximum number of IOVecs inside msghdr
 * used in output sending.
 */
#define SEND_IOV_MAX 64

/*
 * AccConnStatus is used internally by accept_pending_connections()
 * to distinguish between results of the accept operation.
 */
typedef enum {
    /*
     * ACC_CONN_OK means individual connection was accepted successfully.
     */
    ACC_CONN_OK = 0,

    /*
     * ACC_CONN_NO_CONN means the pending connections queue is drained.
     */
    ACC_CONN_NO_CONN,

    ACC_CONN_ERR_CLIENT_REGISTRY,
    ACC_CONN_ERR_TCP_EVENTS,
    ACC_CONN_ERR_SYS,
    ACC_CONN_ERR_INTERNAL
} AccConnStatus;

/*
 * AccConnResult is used internally by accept_pending_connections()
 * to deliver status of the individual acceptance operation along
 * with concrete error values.
 */
typedef struct {
    AccConnStatus status;
    ClientRegistryResult cr_status;
    TCPEventsResult tcpev_status; 
    int sys_err;
} AccConnResult;

/*
 * ReadStatus is the outcome of reading received bytes from a client.
 */
typedef enum {
    /*
     * READ_DRAINED means that internal read queue for a client exhausted
     * and there is no need to read from it again.
     */
    READ_DRAINED = 0,

    /*
     * READ_CLOSED means client closed connection from their side.
     * Event can still contain valid data.
     */
    READ_CLOSED,

    /*
     * READ_BUDGET_EXHAUSTED means maximum number of bytes for this
     * user for this server step is reached.
     */
    READ_BUDGET_EXHAUSTED,

    /*
     * READ_ERR_CLIENT means connection has broken and is not usable
     * anymore.
     * Event can still contain valid data.
     */
    READ_ERR_CLIENT,

    /*
     * READ_ERR_SYS means crital system failure.
     * In this case the event can be discarded.
     */
    READ_ERR_SYS
} ReadStatus;

/*
 * ReadResult combines the outcome of the recv_client operation
 * and a possible system error (errno).
 */
typedef struct {
    ReadStatus status;
    size_t bytes_read;
    int sys_err;
} ReadResult;

/*
 * BuildIOVecResult describes the result of building set of
 * `struct iovec` for usage in `sendmsg` inside `proccess_write_job`.
 */
typedef struct {
    size_t iov_count;

    /*
     * build_iovec() can hit the iovec-capacity limit before
     * it reaches the requested byte limit, especially when
     * client output contains many small streams. This is why
     * the function need to return the actual number of bytes
     * to be sent.
     */
    size_t bytes_described;
} BuildIOVecResult;

/*
 * send_prepare ensures there are enough space inside
 * ref pool, stream_pool and block arena for n_targets clients
 * data_len bytes of data.
 *
 * Should be used only inside other TCP methods.
 */
TCPError send_prepare(
        TCPServer *server,
        size_t n_targets,
        size_t data_len,
        TCPOperation op
        );

/*
 * send_construct writes data into block arena and stream pool
 * and returns stream index.
 *
 * Should be used only inside other TCP methods.
 */
size_t send_construct(
        TCPServer *server,
        const unsigned char *data,
        size_t len
        );

/*
 * send_publish append reference to a stream to the client's ref chain and
 * returns true if client's output queue was empty.
 *
 * Should be used only inside other TCP methods.
 */
bool send_publish(
        TCPServer *server,
        ClientData *client_data,
        size_t stream_i
        );

/*
 * enable_epollout registers EPOLLOUT event on file descriptor cfd
 * and returns value of errno if the modofication fails.
 */
int enable_epollout(
        TCPServer *server,
        int cfd
        );

/*
 * disable_epoll removes EPOLLOUT event from the file descriptor cfd
 * and returns value of errno if the modification fails.
 */
int disable_epollout(
        TCPServer *server,
        int cfd
        );

/*
 * drop_client_silent removes client data and output refs and closes it's connection.
 *
 * It also removes streams and data for which the client was the only consumer.
 */
void drop_client_silent(
        TCPServer *server,
        int cfd
        );

/*
 * drop_output_ref_unchecked frees OutputRef at index ref_i.
 *
 * If the ref was the only one referencing a stream, then the stream
 * will be freed too.
 */
void drop_output_ref_unchecked(
    TCPServer *server,
    size_t ref_i
);

/*
 * drop_output frees all OutputRefs of the client and corresponding OtputStreams
 * if neccessary.
 */
void drop_output(
    TCPServer *server,
    ClientData *client_data
);

/*
 * consume_output moves client's output cursor by n_bytes changing next read-from position
 * that way.
 *
 * OutputRefs whose output was used completely will be dropped.
 */
void consume_output(
    TCPServer *server,
    ClientData *client,
    int cfd,
    size_t n_bytes
);

/*
 * accept_pending_connections attempts to accept all pending connections
 * in the pending queueon server socket.
 *
 * In case of critical error, like system-wide limit of opened file descriptors
 * reached (ENFILE/EMFILE), or client registry run out of space, all clients
 * remaining in the queue will be discarded by closing them immediately and
 * draining the queue. TCPError will be returned in this case.
 */
TCPError accept_pending_connections(TCPServer *server);

/*
 * accept_connection performs acceptance of one individual connection.
 */
AccConnResult accept_connection(TCPServer *server);

/*
 * drop_pending_connections attempts to close every pending connection on the
 * server socket.
 *
 * In case of critical system errors or file descriptor issues, value of errno
 * will be returned.
 */
int drop_pending_connections(TCPServer *server);

/*
 * open_reserve_fd attempts to acquire auxilary file descriptor, which can
 * later be closed to free system resources and prevent system from failing to
 * close pending connections because of ENFILE/EMFILE.
 *
 * In case of critical failure, value of errno will be returned.
 */
int open_reserve_fd(TCPServer *server);
 
/*
 * recv_client reads at most `limit` bytes from a socket file descriptor `cfd`
 * into `buf`, stopping when the socket is drained, the peer closes the
 * connection, an error occurs, or the read budget is exhausted.
 *
 * Any result with any status, except READ_ERR_SYS, can contain valid data.
 * The number of valid bytes is stored in `bytes_read` field.
 */
ReadResult recv_client(
    int cfd,
    unsigned char *buf,
    size_t limit
);

/*
 * process_read_job attempts to read bytes from `cfd` and put them into
 * corresponding TCPEvent data.
 *
 * In case of client's read budget for the current server step is exhausted
 * the job will be rescheduled.
 *
 * In case of client related error the client will be dropped
 * and a corresponding event (TCP_CLIENT_ERR_CONN) will be added.
 *
 * In case of critical system error a TCPError will be returned.
 */
TCPError process_read_job(
    TCPServer *server,
    ClientData *client,
    int cfd
);

/*
 * build_iovec maps each data-block inside client's output to the `struct iovec`
 * and returns number of IOVecs and number of bytes described.
 */
BuildIOVecResult build_iovec(
    TCPServer *server,
    ClientData *client,
    struct iovec *iov,
    size_t iov_capacity,
    size_t byte_limit
);

/*
 * process_write_job attempts to send output data to the `cfd`.
 *
 * Since number of IOVecs inside one message header used in `sendmsg`
 * is limited by SEND_IOV_MAX, the output will be sent in batches in case
 * available IOVecs cannot describe all bytes to be sent.
 *
 * In case of client's write budget for the current server step is exhausted
 * the job will be rescheduled.
 *
 * In case of client related error the client will be dropped
 * and a corresponding event (TCP_CLIENT_ERR_CONN) will be added.
 *
 * In case of critical system error a TCPError will be returned.
 */
TCPError process_write_job(
    TCPServer *server,
    ClientData *client,
    int cfd
);

/*
 * schedule_read puts client's FD into the server's internal read queue
 * and updates their job_status.
 */
void schedule_read(
    TCPServer *server,
    ClientData *client,
    int cfd
);

/*
 * schedule_write puts client's FD into the server's internal write queue
 * and updates their job_status.
 */
void schedule_write(
    TCPServer *server,
    ClientData *client,
    int cfd
);

/*
 * validate_config checks if config's fields, which are not related to any 
 * particular server module, like max_message_size, for example, are consistent.
 *
 * In case of issues a TCPError with TCPConfigErrorContext will be returned.
 */
TCPError validate_config(const TCPServerConfig *config);

/*
 * establish_epoll_server starts an actual IPv4 TCP server on the
 * provided `port`.
 * The server uses epoll internally to check state of sockets.
 * After the call the server immediately starts to accept connections.
 *
 * It returns 0 in case of success and value of errno otherwise.
 *
 * In case of success, `pserver_fd` will be equal to the server assigned
 * file descriptor and `pepoll_fd` will be equal to the epoll instance
 * file descriptor.
 */
int establish_epoll_server(
    int port,
    int *pserver_fd,
    int *pepoll_fd
);

#endif
