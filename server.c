#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include <errno.h>

int main(void) {
    char buffer[1024];
    int server_socket;
                                                    /*socket*/
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }
                                                    /*defining sock_addr*/
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;
                                                    /*bind*/
    if (bind(server_socket,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) == -1) {
        perror("bind failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }
                                                    /*listen*/
    if (listen(server_socket, 5) == -1) {
        perror("listen failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }
    printf("Server listening on port 8080...\n");

                                                    /*accept*/
    int client = accept(server_socket, NULL, NULL);
    if (client == -1) {
        perror("accept failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }
    printf("Client connected!\n");

                                                    /*timeout*/
    struct timeval timeout;
    timeout.tv_sec = 10;
    timeout.tv_usec = 0;

    if (setsockopt(client, SOL_SOCKET, SO_RCVTIMEO,
                   &timeout, sizeof(timeout)) == -1) {
        perror("setsockopt failed");
        close(client);
        close(server_socket);
        exit(EXIT_FAILURE);
    }
                                                    /*receiving*/
    while (1) {
        /* 1. Receive a full '\n'-delimited message (handles partial reads) */
        size_t total = 0;
        int stop = 0;

        while (total < sizeof(buffer) - 1) {
            ssize_t n = recv(client, buffer + total, sizeof(buffer) - 1 - total, 0);

            if (n > 0) {
                total += n;
                if (buffer[total - 1] == '\n') {
                    break;
                }
            } else if (n == 0) {
                printf("Client disconnected.\n");
                stop = 1;
                break;
            } else {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    printf("Client timed out.\n");
                } else {
                    perror("recv failed");
                }
                stop = 1;
                break;
            }
        }

        if (stop) {
            break;
        }
                                     /*actually prinitng out the received message*/
        buffer[total] = '\0';
        printf("Client: %s", buffer);

                                 /* Read reply from keyboard and sending  */
        printf("Enter a message: ");
        if (fgets(buffer, sizeof(buffer), stdin) == NULL ||
            strcmp(buffer, "exit\n") == 0) {
            break;
        }

                                            /* Send the full reply (handles partial writes) */
        size_t total_sent = 0;
        size_t len = strlen(buffer);

        while (total_sent < len) {
            ssize_t n = send(client, buffer + total_sent, len - total_sent, 0);

            if (n > 0) {
                total_sent += n;
            } else {
                perror("send failed");
                stop = 1;
                break;
            }
        }

        if (stop) {
            break;
        }
    }

    close(client);
    close(server_socket);
    return 0;
}