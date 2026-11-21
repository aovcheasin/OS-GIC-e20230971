/* server.c — TCP server (Socket Communication)
 * Class Activity 3, Task 1   — AOV CHEASIN (e20230971)
 *
 * Sequence: socket() -> setsockopt(SO_REUSEADDR) -> bind() -> listen()
 *           -> accept() -> read() -> send() -> close()
 *
 * PORT NOTE: the handout uses 8080, but on this shared host 8080 is already
 * LISTENing for another user (verified with ss / /proc/net/tcp), so bind()
 * fails with EADDRINUSE. The handout's own tip says to change the port in
 * both programs — I use 9090. See README Task 1, Q1.
 *
 * Compile: gcc -Wall -Wextra -o server server.c
 * Run:     ./server
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT        9090
#define BUFFER_SIZE 1024

int main(void) {
    int                server_fd, client_fd;
    struct sockaddr_in address;
    socklen_t          addrlen = sizeof(address);
    char               buffer[BUFFER_SIZE] = {0};
    const char        *response = "Hello from server!";

    /* 1. Create the listening socket (SOCK_STREAM = TCP). */
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    printf("Server: socket created (fd=%d)\n", server_fd);

    /* Allow immediate rebinding while old connections sit in TIME_WAIT. */
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        perror("setsockopt");

    /* 2. Bind to INADDR_ANY:PORT — this reserves the port for us. */
    address.sin_family      = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port        = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("Server: bound to port %d\n", PORT);

    /* 3. Mark the socket passive with a backlog of 1 pending connection. */
    if (listen(server_fd, 1) < 0) {
        perror("listen");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("Server: listening... waiting for a client to connect.\n");
    fflush(stdout);

    /* 4. accept() BLOCKS here until a client completes the handshake and
     *    returns a NEW descriptor for that one connection. */
    client_fd = accept(server_fd, (struct sockaddr *)&address, &addrlen);
    if (client_fd < 0) {
        perror("accept");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("Server: client connected! (new fd=%d)\n", client_fd);

    /* 5. Read the client's message. */
    ssize_t bytes_read = read(client_fd, buffer, BUFFER_SIZE - 1);
    if (bytes_read > 0) {
        buffer[bytes_read] = '\0';
        printf("Server: received from client: \"%s\"\n", buffer);
    } else if (bytes_read == 0) {
        printf("Server: client closed the connection without sending data.\n");
    } else {
        perror("read");
    }

    /* 6. Reply on the connected socket. */
    if (send(client_fd, response, strlen(response), 0) < 0)
        perror("send");
    printf("Server: sent response: \"%s\"\n", response);

    /* 7. Tear down both descriptors. */
    close(client_fd);
    close(server_fd);
    printf("Server: connection closed.\n");

    return 0;
}
