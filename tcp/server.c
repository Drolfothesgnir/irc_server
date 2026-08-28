#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 6667
#define BUFFER_SIZE 1024

int send_all(int fd, const void *buf, size_t len);

int main(void)
{
    int server_fd; // server file descriptor
    int client_fd; // client file descriptor

    // this struct is an IPv4 address descriptor
    struct sockaddr_in server_addr;

    server_fd = socket(
            AF_INET, // Address Family Internet - telling OS our socket will use IPv4 addresses
            SOCK_STREAM, // telling OS we will use TCP
            0
            );
    if (server_fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    // setting up server address
    memset(&server_addr, 0, sizeof(server_addr)); // filling server_addr with zeroes

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT); // rearranging PORT bytes to be usable by net stack - little-big endian stuff
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY); // rearranging IPv4 bytes to be usable by network stack. // INADDR_ANY means receive connection from each network interface - WLAN, Ethernet, etc.

    // binding socket to server address
    if (bind(server_fd,
                (struct sockaddr *)&server_addr,
                sizeof(server_addr)) == -1)
    {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    // start listening
    if (listen(server_fd, 10) == -1) { // 10 means maximum length of queue of pending connections
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("Listening on port %d...\n", PORT);

    struct sockaddr_in client_addr;
    socklen_t client_addr_len = sizeof(client_addr);

    // setting dedicated client port after client reached
    client_fd = accept(
            server_fd, 
            (struct sockaddr *)&client_addr, 
            &client_addr_len
            );

    printf("Client connected from %s:%u\n",
            inet_ntoa(client_addr.sin_addr),
            ntohs(client_addr.sin_port));

    char buffer[BUFFER_SIZE];

    while (1) {

        ssize_t n = recv(client_fd, buffer, sizeof(buffer), 0);
        if (n == -1) {
            perror("recv");
            break;
        } 

        if (n == 0) {
            printf("client disconnected\n");
            break;
        } 
        printf("Received %zd bytes\n", n);

        int sent = send_all(client_fd, buffer, n);

        if (sent == -1) {
            perror("sent");
            break;
        }
    }

    close(client_fd);
    close(server_fd);

    return EXIT_SUCCESS;
}

int send_all(int fd, const void *buf, size_t len) {
    const char *p = buf;

    while (len > 0) {
        ssize_t n = send(fd, p, len, 0);

        if (n == -1) {
            return -1;
        }

        p += n;
        len -= (size_t)n;
    }

    return 0;
}
