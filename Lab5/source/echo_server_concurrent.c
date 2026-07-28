#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>

#define PORT 8080
#define BUFLEN 1024

void serve_client(int conn_fd) {
    char buf[BUFLEN];
    ssize_t n;
    while ((n = read(conn_fd, buf, BUFLEN)) > 0) {
        write(conn_fd, buf, n);
    }
}

void reap_children(int sig) {
    // TODO 1: Call waitpid in a loop with WNOHANG to reap all finished children
    while (waitpid(-1, NULL, WNOHANG) > 0) {
        // Reaping silently
    }
}

int main() {
    // TODO 2: Register reap_children as the handler for SIGCHLD
    signal(SIGCHLD, reap_children);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = INADDR_ANY
    };
    bind(server_fd, (struct sockaddr *)&addr, sizeof(addr));
    listen(server_fd, 5);

    printf("Concurrent echo server on port %d (PID=%d)\n", PORT, getpid());

    while(1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        int conn_fd = accept(server_fd, (struct sockaddr *)&client_addr, &len);

        printf("Accepted: %s:%d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        pid_t pid = fork();
        if (pid == 0) {
            close(server_fd); // child doesn't need listen socket
            serve_client(conn_fd);
            close(conn_fd);
            exit(0);
        } else {
            close(conn_fd);   // parent doesn't talk to this client
        }
    }
}
