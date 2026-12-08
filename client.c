#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <signal.h>


int send_all(int fd, const char *buffer, size_t length)
{
    size_t total_sent = 0;

    while (total_sent < length) {

        ssize_t n = send(fd,
                         buffer + total_sent,
                         length - total_sent,
                         0);

        if (n > 0) {
            total_sent += (size_t)n;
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
            printf("No sending progress.\n");
            return -1;
        }
    }

    return 0;
}


int main(void)
{
    /* Ignore SIGPIPE */

    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal failed");
        exit(EXIT_FAILURE);
    }

    char client_buffer[1024];
    char message[1024];
    char reply[1024];

    /* Create socket */

    int client_socket = socket(AF_INET, SOCK_STREAM, 0);

    if (client_socket == -1) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    printf("Socket created successfully!\n");

    /* Define server address */

    struct sockaddr_in server_addr = {0};

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    /* Connect */

    if (connect(client_socket,
                (struct sockaddr *)&server_addr,
                sizeof(server_addr)) == -1) {

        perror("Connection failed");
        close(client_socket);
        exit(EXIT_FAILURE);
    }

    printf("Connected to server successfully!\n");

    /* Communication */

    size_t total_recv = 0;
    int stop = 0;

    while (!stop) {

        /* Read keyboard input */

        printf("Enter a message: ");
        fflush(stdout);

        if (fgets(message, sizeof(message), stdin) == NULL ||
            strcmp(message, "exit\n") == 0) {

            break;
        }

        /* Send complete message */

        if (send_all(client_socket, message,
                     strlen(message)) == -1) {

            break;
        }

        /* Receive complete reply */

        while (!stop) {

            /* Search existing bytes first */

            char *newline = memchr(client_buffer,
                                   '\n', total_recv);

            if (newline != NULL) {

                /* Calculate message boundaries */

                size_t start =
                    (size_t)(newline - client_buffer) + 1;

                size_t remaining = total_recv - start;

                /* Extract complete reply */

                memcpy(reply, client_buffer, start);
                reply[start] = '\0';

                printf("Server: %s", reply);

                /* Preserve remaining bytes */

                memmove(client_buffer,
                        client_buffer + start,
                        remaining);

                total_recv = remaining;
                client_buffer[total_recv] = '\0';

                break;
            }

            /* Check buffer capacity */

            if (total_recv == sizeof(client_buffer) - 1) {

                printf("Message too long.\n");
                stop = 1;
                break;
            }

            /* Receive additional bytes */

            ssize_t n = recv(
                client_socket,
                client_buffer + total_recv,
                sizeof(client_buffer) - 1 - total_recv,
                0
            );

            if (n > 0) {

                total_recv += (size_t)n;
                client_buffer[total_recv] = '\0';

            }
            else if (n == 0) {

                printf("Server disconnected.\n");
                stop = 1;
                break;

            }
            else {

                if (errno == EINTR) {
                    continue;
                }

                perror("recv failed");
                stop = 1;
                break;
            }
        }
    }

    close(client_socket);

    return 0;
}