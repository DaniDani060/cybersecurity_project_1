#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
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

    char buffer[1024];
    char message[1024];
    char reply[1024];

    /* Create socket */

    int server_socket = socket(AF_INET, SOCK_STREAM, 0);

    if (server_socket == -1) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    /* Define server address */

    struct sockaddr_in server_addr = {0};

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    /* Bind */

    if (bind(server_socket,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) == -1) {

        perror("bind failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    /* Listen */

    if (listen(server_socket, 5) == -1) {
        perror("listen failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port 8080...\n");

    /* Accept */

    int client;

    do {
        client = accept(server_socket, NULL, NULL);

    } while (client < 0 && errno == EINTR);

    if (client < 0) {
        perror("accept failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    printf("Client connected!\n");

    /* Reception timeout */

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

    /* Communication */

    size_t total = 0;
    int stop = 0;

    while (!stop) {

        /* Check remaining buffer capacity */

        if (total == sizeof(buffer) - 1) {
            printf("Message too long.\n");
            break;
        }

        /* Receive additional bytes */

        ssize_t n = recv(client,
                         buffer + total,
                         sizeof(buffer) - 1 - total,
                         0);

        /* Handle reception result */

        if (n > 0) {

            total += (size_t)n;
            buffer[total] = '\0';

        }
        else if (n == 0) {

            printf("Client disconnected.\n");
            break;

        }
        else {

            if (errno == EINTR) {
                continue;
            }

            if (errno == EAGAIN ||
                errno == EWOULDBLOCK) {

                printf("Client timed out.\n");

            }
            else {
                perror("recv failed");
            }

            break;
        }

        /* Process every complete message */

        while (!stop) {

            char *newline = memchr(buffer, '\n', total);

            if (newline == NULL) {
                break;
            }

            /* Calculate message boundaries */

            size_t newline_index = newline - buffer;
            size_t start = newline_index + 1;
            size_t remaining = total - start;

            /* Extract complete message */

            memcpy(message, buffer, start);
            message[start] = '\0';

            /* Print received message */

            printf("Received: %s", message);

            /* Preserve remaining bytes */

            memmove(buffer, buffer + start, remaining);

            total = remaining;
            buffer[total] = '\0';

            /* Read reply from keyboard */

            printf("Enter a message: ");
            fflush(stdout);

            if (fgets(reply, sizeof(reply), stdin) == NULL ||
                strcmp(reply, "exit\n") == 0) {

                stop = 1;
                break;
            }

            /* Send complete reply */

            if (send_all(client, reply, strlen(reply)) == -1) {

                stop = 1;
                break;
            }
        }
    }

    /* Release resources */

    close(client);
    close(server_socket);

    return 0;
}