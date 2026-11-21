/* client.c — TCP client (Socket Communication)
 * Class Activity 3, Task 1   — AOV CHEASIN (e20230971)
 *
 * Sequence: socket() -> connect() -> send() -> read() -> close()
 * No bind()/listen()/accept(): the CLIENT lets the kernel pick an ephemeral
 * source port and just connects. See README Task 1, Q1.
 *
 * Compile: gcc -Wall -Wextra -o client client.c
 * Run:     ./client
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT        9090
#define BUFFER_SIZE 1024

int main(void) {
    int                sock_fd;
    struct sockaddr_in server_addr;
    char               buffer[BUFFER_SIZE] = {0};
    const char        *message = "Hello from client!";

    /* 1. Create the socket. */
    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    printf("Client: socket created\n");

    /* 2. Fill in where to connect: 127.0.0.1 (loopback) and PORT. */
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0) {
        perror("inet_pton");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }

    /* 3. connect() performs the TCP three-way handshake. */
    printf("Client: connecting to server on port %d...\n", PORT);
    fflush(stdout);
    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }
    printf("Client: connected!\n");

    /* 4. Send the message. */
    if (send(sock_fd, message, strlen(message), 0) < 0)
        perror("send");
    printf("Client: sent message: \"%s\"\n", message);

    /* 5. Read the server's reply. */
    ssize_t bytes_read = read(sock_fd, buffer, BUFFER_SIZE - 1);
    if (bytes_read > 0) {
        buffer[bytes_read] = '\0';
        printf("Client: received from server: \"%s\"\n", buffer);
    } else if (bytes_read == 0) {
        printf("Client: server closed the connection without replying.\n");
    } else {
        perror("read");
    }

    /* 6. Close. */
    close(sock_fd);
    printf("Client: connection closed.\n");

    return 0;
}
