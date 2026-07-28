/*
 * bench_client.c -- Mini-KV concurrent benchmark client
 *
 * Project 2, CprE 3080, Spring 2026
 *
 * YOU write this file. The scaffolding here is intentionally minimal:
 * an argument parser and nothing else. Your job is to fill in the rest.
 *
 * Usage:
 * ./bench_client <host> <port> <num_clients> <ops_per_client> <read_pct>
 *
 * Requirements (from the spec):
 * - Spawn <num_clients> threads.
 * - Each thread opens its own TCP connection to <host>:<port>.
 * - Each thread issues <ops_per_client> operations.
 * - <read_pct> percent of ops are GETs; the rest are PUTs.
 * - Keys drawn from a small pool (~1000 keys) so GETs actually hit.
 * - Report total wall-clock time and overall throughput (ops/sec).
 *
 * Hints:
 * - Use clock_gettime(CLOCK_MONOTONIC, ...) to measure elapsed time.
 * - Each thread needs its own rand_r() seed to avoid serialization on
 * the global rand() lock.
 * - Read the server's reply line-by-line; don't assume one TCP packet
 * per command.
 */
   /* TODO:
     * 1. Spawn num_clients pthreads.
     * 2. Each thread: connect to <host>:<port>, run ops_per_client
     * operations mixing GETs and PUTs per read_pct.
     * 3. Join all threads.
     * 4. Compute and print total elapsed time and total ops/sec.
     */
#define _POSIX_C_SOURCE 200809L // Auto added by VSCode
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/socket.h>
#include <netdb.h>

#define MAX_LINE 512
#define KEY_POOL 1000

typedef struct {
    const char *host;
    int port;
    int ops;
    int read_pct;
    int id;
} t_args_t;

static int connect_srv(const char *host, int port) {
    struct addrinfo hints, *res;
    char p_str[16];
    snprintf(p_str, sizeof(p_str), "%d", port);

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;       
    hints.ai_socktype = SOCK_STREAM; 

    if (getaddrinfo(host, p_str, &hints, &res) != 0) exit(1);

    int sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sock < 0) exit(1);
    if (connect(sock, res->ai_addr, res->ai_addrlen) < 0) exit(1);

    freeaddrinfo(res);
    return sock;
}

static void *client_worker(void *arg) {
    t_args_t *args = (t_args_t *)arg;
    
    int sock = connect_srv(args->host, args->port);
    FILE *f = fdopen(sock, "r+");
    if (!f) return NULL;

    unsigned int seed = time(NULL) ^ args->id ^ (unsigned int)pthread_self();
    char line[MAX_LINE];

    for (int i = 0; i < args->ops; i++) {
        int is_get = (rand_r(&seed) % 100) < args->read_pct;
        int k_id = rand_r(&seed) % KEY_POOL;

        if (is_get) {
            fprintf(f, "GET k_%d\n", k_id);
        } else {
            fprintf(f, "PUT k_%d v_%d_%d\n", k_id, args->id, i);
        }
        
        fflush(f);

        if (fgets(line, sizeof(line), f) == NULL) break;
    }

    fprintf(f, "QUIT\n");
    fflush(f);
    if (fgets(line, sizeof(line), f) != NULL) {} 

    fclose(f); 
    return NULL;
}

int main(int argc, char **argv) {
    if (argc != 6) {
        printf("usage: %s <host> <port> <clients> <ops> <read_pct>\n", argv[0]);
        return 1;
    }

    const char *host = argv[1];
    int port = atoi(argv[2]);
    int clients = atoi(argv[3]);
    int ops = atoi(argv[4]);
    int read_pct = atoi(argv[5]);

    printf("running bench %d clients doing %d ops\n", clients, ops);

    pthread_t *threads = malloc(clients * sizeof(pthread_t));
    t_args_t *args = malloc(clients * sizeof(t_args_t));

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < clients; i++) {
        args[i].host = host;
        args[i].port = port;
        args[i].ops = ops;
        args[i].read_pct = read_pct;
        args[i].id = i;
        pthread_create(&threads[i], NULL, client_worker, &args[i]);
    }

    for (int i = 0; i < clients; i++) {
        pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    double sec = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    long total_ops = (long)clients * ops;
    double thr = total_ops / sec;

    printf("done. %ld total ops in %.4f secs.\n", total_ops, sec);
    printf("throughput: %.2f ops/sec\n", thr);

    free(threads);
    free(args);
    return 0;
}
