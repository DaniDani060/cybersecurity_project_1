#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

int send_all(int fd, const char *buffer, size_t length)
{
    size_t total_sent = 0;

    while (total_sent < length)
    {
        ssize_t n = send(fd, buffer + total_sent,
                         length - total_sent, 0);

        if (n > 0)
        {
            total_sent += n;
        }
     else if (n < 0) {

        if (errno == EINTR) {
        continue;
        }
        else if (errno == EPIPE) {
        perror("Connection failure");
    }
         else {
        perror("send failed");
    }

    return -1;
}
else {
    printf("No sending progress\n");
    return -1;
}

    return 0;
}
}

int main(void) {

    signal(SIGPIPE, SIG_IGN);

    int client_socket;
    char client_buffer[1024];
    char message[1024];

    client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket == -1) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    printf("Socket created successfully!\n");

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(client_socket,
                (struct sockaddr *)&server_addr,
                sizeof(server_addr)) == -1) {
        perror("Connection failed");
        close(client_socket);
        exit(EXIT_FAILURE);
    }

    printf("Connected to server successfully!\n");

    while (1) {
        int stop = 0;

        /* 1. Read user input */
        printf("Enter a message: ");
        if (fgets(message, sizeof(message), stdin) == NULL ||
            strcmp(message, "exit\n") == 0) {
            break;
        }

        /* 2. Send the full message (handles partial writes) */
        size_t len = strlen(message);

        if (send_all(client_socket, message, strlen(message)) == -1)
            {
                stop = 1;
                break;
            }

        /* 3. Receive a full '\n'-delimited reply (handles partial reads) */
        size_t total_recv = 0;

        while (total_recv < sizeof(client_buffer) - 1) {
            ssize_t n = recv(client_socket, client_buffer + total_recv,
                             sizeof(client_buffer) - 1 - total_recv, 0);

            if (n > 0) {
                total_recv += n;
                if (client_buffer[total_recv - 1] == '\n') {
                    break;
                }
            } else if (n == 0) {
                printf("Server disconnected.\n");
                stop = 1;
                break;
            } else {
                perror("recv failed");
                stop = 1;
                break;
            }
        }

        if (total_recv > 0) {
            client_buffer[total_recv] = '\0';
            printf("Server: %s", client_buffer);
        }

        if (stop) {
            break;
        }
    }

    close(client_socket);
    return 0;
}