#include <assert.h>
#include <stddef.h>

#include "tcp_server_internals.h"
#include "tcp_error_internals.h"

TCPError tcp_server_step(TCPServer *server)
{
    assert(server != NULL);

/*
 *   * IS THAT ORDER CORRECT - QUEUES FIRST AND THEN EPOLL?
 *
 *  // can't loop while queue is not empty because it will probably enqueue some cfds
 *  // whose budget is spent again.
 *  size_t n_reads = read_queue_len();
 *  size_t i = 0;
 *   * FIRST ATTEMPT TO PROCESS ALL PENDING READS
 *  while (i < n_reads) {
 *      int cfd = read_queue_pop_front_unchecked(&server->read_queue);
 *      bool read_all = read_into_tcp_events(server, cfd);
 *      if (!read_all)
 *           * SINCE CLIENT'S INCOMING DATA HAS BEEN PROCESSED IN THIS STEP
 *           * IT WON"T BE PROCESSED AGAIN LATER IN EPOLL
 *          read_bit_set_add_unchecked(&server->read_bit_set, cfd);
 *          read_queue_push_unchecked(&server->read_queue, cfd);
 *      i++;
 *  }
 *
 *  size_t n_writes = write_queue_len();
 *  i = 0;
 *   * THEN ATTEMPT TO PROCESS ALL PENDING WRITES
 *  while (i < n_writes) {
 *      int cfd = write_queue_pop_front_unchecked(&server->write_queue);
 *      bool write_all = flush_client(server, cfd);
 *      if (!write_all)
 *           * SAME AS WITH READS
 *          write_bit_set_add(&server->write_bit_set, cfd);
 *          write_queue_push_unchecked(&server->write_queue, cfd);
 *           * ACTUALLY MAYBY IT'S WORTH COMBINE QUEUES AND SETS INTO ONE STRUCTURE?
 *      i++;
 *  }
 *
 *   * THEN PROCESS ACTUAL EPOLL EVENTS
 *  struct epoll_event events[MAX_EVENTS];
 *  // possibly we will need a timeout for epoll
 *  int n_events = epoll_wait(server->ep_fd, &events, MAX_EVENTS, -1);
 *  if (n < 0) {
 *      if (errno == EINTR) continue;
 *      return tcp_error_epoll_err(server, errno);
 *  }
 *  for (int i = 0; i < n_events; i++) {
 *      TCPError err;
 *      int fd = events[i].data.fd;
 *       * ACCEPTING CONNECTIONS
 *      if (fd == server->server_fd) {
 *          // accept_pending_connections will probably update TCPEvents too.
 *          err = accept_pending_connections(server);
 *          if (tcp_error_is_err(err))
 *              return err;
 *          continue;
 *      }
 *       * HANDLING FAILED CONNECTION
 *      if (events[i].events & EPOLLERR) {
 *          drop_client_silent(server, fd);
 *          tcp_events_push_unchecked(
 *              &server->events,
 *              fd,
 *              TCP_CLIENT_DISCONNECTED,
 *              NULL, // no data for client
 *              0 // zero data len for client
 *          );
 *          continue;
 *      }
 *       * HANDLING INCOMING DATA
 *      if (events[i].events & EPOLLIN) {
 *           * NO SECOND READS FOR CLIENTS
 *          if (read_bit_set_has(&server->read_bit_set, fd))
 *              continue;
 *          bool read_all = read_into_tcp_events(server, fd);
 *          if (!read_all) {
 *              read_bit_set_add_unchecked(&server->read_bit_set, cfd);
 *              read_queue_push_unchecked(&server->read_queue, cfd);
 *          }
 *          continue;
 *      }
 *       * HANDLING DATA SENDING
 *      if (events[i].events & EPOLLOUT) {
 *           * NO SECOND WRITE FOR CLIENTS
 *          if (write_bit_set_has(&server->write_bit_set, fd))
 *              continue;
 *           * BUT COULD IT BE THE CASE WHEN EDGE-TRIGGERED MODE HAS TWO EPOLLOUT EVENTS
 *           * BEFORE CLIENT'S DATA FLUSHED UNTIL EAGAIN?
 *          bool write_all = flush_client(server, fd);
 *          if (!write_all) {
 *              write_bit_set_add(&server->write_bit_set, cfd);
 *              write_queue_push_unchecked(&server->write_queue, cfd);
 *          } 
 *      }
 *  }
 */
 }
