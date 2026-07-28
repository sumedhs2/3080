/*
 * kv.h -- Mini-KV server: shared declarations
 *
 * Project 2, CprE 3080, Spring 2026
 *
 * You may modify this file. It is provided as a starting point, not a rigid
 * interface. If your design benefits from additional fields or types, add them.
 *
 * [S1] = Stage 1  Sequential & Hash Table
 * [S2] = Stage 2  Thread Pool & Bounded Queue
 * [S3] = Stage 3  Reader-Writer Locks
 * [S4] = Stage 4  TTL & Sweeper
 */
#ifndef KV_H
#define KV_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <pthread.h>

/* -------- Protocol constants (do NOT change) ---------------------------- */

#define MAX_KEY_LEN    256
#define MAX_VAL_LEN    256
#define MAX_LINE_LEN   (MAX_KEY_LEN + MAX_VAL_LEN + 64)  /* + command + ttl */

/* Response strings. Each response is one line ending in '\n'. */
#define RESP_OK        "OK\n"
#define RESP_BYE       "BYE\n"
#define RESP_NOTFOUND  "NOT_FOUND\n"
#define RESP_ERROR     "ERROR\n"

/* -------- Your types go here -------------------------------------------- */

typedef struct kv_entry {
    char key[MAX_KEY_LEN];
    char val[MAX_VAL_LEN];
    time_t expires_at;
    struct kv_entry *next;
} kv_entry_t;

typedef struct kv_table {
    kv_entry_t **buckets;
    int num_buckets;
    pthread_rwlock_t table_rwlock; 
    
    unsigned long stat_gets;
    unsigned long stat_puts;
    unsigned long stat_dels;
    unsigned long stat_hits;
    unsigned long stat_misses;
    pthread_mutex_t stat_lock;    
} kv_table_t;

typedef struct {
    int *fds;
    int capacity;
    int head;
    int tail;
    int count;
    int shutdown;
    pthread_mutex_t lock;
    pthread_cond_t cv_not_full;
    pthread_cond_t cv_not_empty;
} work_queue_t;

void handle_client(int conn_fd);
void init_table(int num_buckets);
void free_table(void);
int  kv_get(const char *key, char *out_val);
int  kv_put(const char *key, const char *val, int ttl);
int  kv_del(const char *key);
void kv_stats(char *out_buf);
void kv_sweep(void);

work_queue_t* queue_create(int capacity);
void queue_destroy(work_queue_t *q);
void queue_enqueue(work_queue_t *q, int fd);
int  queue_dequeue(work_queue_t *q);
void queue_shutdown(work_queue_t *q);

#endif /* KV_H */
