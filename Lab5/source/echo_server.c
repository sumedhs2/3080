#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT   8080
#define BUFLEN 1024

void serve_client(int conn_fd) {
    char buf[BUFLEN];
    ssize_t n;
    while ((n = read(conn_fd, buf, BUFLEN)) > 0) {
        write(conn_fd, buf, n);  /* echo it back */
    }
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); exit(1); }

    /* Allow reuse of port --- avoids "Address already in use" after restart */
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {
        .sin_family      = AF_INET,
        .sin_port        = htons(PORT),
        .sin_addr.s_addr = INADDR_ANY
    };

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); exit(1);
    }
    listen(server_fd, 5);

    printf("Echo server listening on port %d (PID=%d)\n", PORT, getpid());
    printf("Mode: SEQUENTIAL --- one client at a time.\n\n");

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        int conn_fd = accept(server_fd, (struct sockaddr *)&client_addr, &len);
        if (conn_fd < 0) { perror("accept"); continue; }

        printf("Accepted connection from %s:%d\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port));
        fflush(stdout);

        serve_client(conn_fd);
        close(conn_fd);
        printf("Client disconnected.\n\n");
        fflush(stdout);
    }
}
