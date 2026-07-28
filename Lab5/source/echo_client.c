#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT   8080
#define BUFLEN 1024

int main() {
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) { perror("socket"); exit(1); }

    struct sockaddr_in server_addr = {
        .sin_family      = AF_INET,
        .sin_port        = htons(PORT),
        .sin_addr.s_addr = inet_addr("127.0.0.1")
    };

    if (connect(sock_fd, (struct sockaddr *)&server_addr,
                sizeof(server_addr)) < 0) {
        perror("connect"); exit(1);
    }

    printf("Connected to server at 127.0.0.1:%d\n", PORT);
    printf("Type messages and press Enter. Press Ctrl+D to quit.\n\n");

    char buf[BUFLEN];
    while (fgets(buf, BUFLEN, stdin)) {
        ssize_t sent = write(sock_fd, buf, strlen(buf));
        if (sent < 0) { perror("write"); break; }

        ssize_t n = read(sock_fd, buf, BUFLEN);
        if (n <= 0) { printf("Server closed connection.\n"); break; }
        buf[n] = '\0';
        printf("Echo: %s", buf);
    }

    close(sock_fd);
    printf("Connection closed.\n");
    return 0;
}
