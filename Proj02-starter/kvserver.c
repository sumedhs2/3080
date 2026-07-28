/*
 * kvserver.c -- Mini-KV server entry point
 *
 * Project 2, CprE 3080, Spring 2026
 *
 * Starter scaffolding: this file gives you a working TCP listener and an
 * argument parser. Everything else -- accept loop, protocol, hash table,
 * thread pool, RW locking, TTL sweeper -- is yours to write.
 *
 * Build: run `make` in this directory. See the provided Makefile.
 */

#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <pthread.h>
#include "kv.h"

static volatile sig_atomic_t g_shutdown = 0;
static work_queue_t *g_queue = NULL;

// catch ctrl-c
static void sigint_handler(int sig) {
    (void)sig;
    g_shutdown = 1;
}

// open a listening port
static int make_listen_socket(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) return -1;
    if (listen(fd, 64) < 0) return -1;
    
    return fd;
}

// thread loops
static void* worker_main(void* arg) {
    (void)arg;
    while (!g_shutdown) {
        int conn_fd = queue_dequeue(g_queue);
        if (conn_fd < 0) break; // queue shutting down
        handle_client(conn_fd);
    }
    return NULL;
}

static void* sweeper_main(void* arg) {
    int interval_ms = *(int*)arg;
    
    struct timespec ts;
    ts.tv_sec = interval_ms / 1000;
    ts.tv_nsec = (interval_ms % 1000) * 1000000L;

    while (!g_shutdown) {
        nanosleep(&ts, NULL); 
        if (g_shutdown) break;
        kv_sweep();
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc < 4 || argc > 5) {
        fprintf(stderr, "usage: %s <port> <workers> <buckets> [sweep_ms]\n", argv[0]);
        return 1;
    }
    
    int port = atoi(argv[1]);
    int num_workers = atoi(argv[2]);
    int num_buckets = atoi(argv[3]);
    int sweeper_ms = (argc == 5) ? atoi(argv[4]) : 500;

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGPIPE, SIG_IGN); // dont crash on broken pipes

    int listen_fd = make_listen_socket(port);
    if (listen_fd < 0) {
        perror("port binding failed");
        return 1;
    }

    printf("server up. port %d. workers %d. press ctrl-c to stop.\n", port, num_workers);

    init_table(num_buckets);
    g_queue = queue_create(num_workers * 2);

    pthread_t *workers = malloc(sizeof(pthread_t) * num_workers);
    for (int i = 0; i < num_workers; i++) {
        pthread_create(&workers[i], NULL, worker_main, NULL);
    }

    pthread_t sweeper;
    pthread_create(&sweeper, NULL, sweeper_main, &sweeper_ms);

    // throw connections into queue until ctrl-c
    while (!g_shutdown) {
        int conn = accept(listen_fd, NULL, NULL);
        if (conn < 0) {
            if (errno == EINTR && g_shutdown) break;
            continue;
        }
        queue_enqueue(g_queue, conn);
    }

    printf("\nshutting down\n");
    queue_shutdown(g_queue);

    for (int i = 0; i < num_workers; i++) {
        pthread_join(workers[i], NULL);
    }
    pthread_join(sweeper, NULL);

    free(workers);
    queue_destroy(g_queue);
    free_table();
    close(listen_fd);
    
    return 0;
}

// read socket lines and parse commands
void handle_client(int conn_fd) {
    FILE *f = fdopen(conn_fd, "r+");
    if (!f) { close(conn_fd); return; }
    
    char line[MAX_LINE_LEN];
    while (fgets(line, sizeof(line), f) != NULL) {
        line[strcspn(line, "\r\n")] = 0; // strip newline
        
        char cmd[16] = {0}, key[MAX_KEY_LEN] = {0}, val[MAX_VAL_LEN] = {0};
        int ttl = 0;
        
        int n_parsed = sscanf(line, "%15s %255s %255s %d", cmd, key, val, &ttl);
        if (n_parsed < 1) continue;
        
        if (strcmp(cmd, "QUIT") == 0) {
            fputs(RESP_BYE, f); 
            fflush(f); 
            break;
        } else if (strcmp(cmd, "GET") == 0 && n_parsed == 2) {
            char out_val[MAX_VAL_LEN];
            if (kv_get(key, out_val) == 0) {
                fprintf(f, "VALUE %s\n", out_val);
            } else {
                fputs(RESP_NOTFOUND, f);
            }
        } else if (strcmp(cmd, "PUT") == 0 && n_parsed >= 3) {
            if (kv_put(key, val, ttl) == 0) {
                fputs(RESP_OK, f);
            } else {
                fputs(RESP_ERROR, f);
            }
        } else if (strcmp(cmd, "DEL") == 0 && n_parsed == 2) {
            if (kv_del(key) == 0) {
                fputs(RESP_OK, f);
            } else {
                fputs(RESP_NOTFOUND, f);
            }
        } else if (strcmp(cmd, "STATS") == 0) {
            char stats_buf[256];
            kv_stats(stats_buf);
            fputs(stats_buf, f);
        } else {
            fputs(RESP_ERROR, f);
        }
        
        fflush(f);
    }
    
    fclose(f); 
}
