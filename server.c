#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include <errno.h>
#include <string.h>
#include <signal.h>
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
    }
           if (errno == EINTR) {
        continue;
           }
        else if (errno == EPIPE) {
        perror("Connection failure");
    }
         else {
        perror("send failed");
    }
}

    return 0;
}



int main(void) {

    signal(SIGPIPE, SIG_IGN); 

    char buffer[1024];
    char message[1024];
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

int client;

do {
    client = accept(server_socket, NULL, NULL);

} while (errno == EINTR);

if (client < 0) {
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

            while (!stop) {
                     // 1. Receive additional bytes
                     ssize_t n = recv(client,buffer + total,sizeof(buffer) - 1 - total, 0);

                 // 2. Handle recv() result
                    if (n > 0) {

                         total += (size_t)n;
                        buffer[total] = '\0';

                    } else if (n == 0) {

                         printf("Client disconnected.\n");
                         break;

                     } else {

                             if (errno == EINTR) {
                             continue;
                            }

                 if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    continue;
                             }

                     perror("recv failed");
                 break;
                 }

    // 3. Process every complete message
    while (1) {

        char *newline = strchr(buffer, '\n');

        if (newline == NULL) {
            break;
        }

        // 4. Calculate message boundaries
        size_t newline_index = (size_t)(newline - buffer);
        size_t start = newline_index + 1;
        size_t remaining = total - start;

        // 5. Extract complete message
        memcpy(message, buffer, newline_index + 1);
        message[newline_index + 1] = '\0';

        // 6. Process message
        printf("Received: %s", message);

        // 7. Preserve remaining bytes
        memmove(buffer, buffer + start, remaining);

        // 8. Update buffer bookkeeping
        total = remaining;
        buffer[total] = '\0';
    }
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
        size_t len = strlen(buffer);

       if (send_all(client, message, strlen(message)) == -1)
                {
                     stop = 1;
                    break;
                }

    close(client);
    close(server_socket);
    return 0;
}
