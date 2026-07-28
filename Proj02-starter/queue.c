#define _POSIX_C_SOURCE 200809L // Auto added by VSCode
#include <stdlib.h>
#include <unistd.h>
#include "kv.h"

work_queue_t* queue_create(int capacity) {
    work_queue_t *q = malloc(sizeof(work_queue_t));
    q->fds = malloc(sizeof(int) * capacity);
    q->capacity = capacity;
    q->head = 0;
    q->tail = 0;
    q->count = 0;
    q->shutdown = 0;
    
    pthread_mutex_init(&q->lock, NULL);
    pthread_cond_init(&q->cv_not_full, NULL);
    pthread_cond_init(&q->cv_not_empty, NULL);
    return q;
}

// frees everything
void queue_destroy(work_queue_t *q) {
    if (!q) return;
    
    while (q->count > 0) {
        close(q->fds[q->head]);
        q->head = (q->head + 1) % q->capacity;
        q->count--;
    }
    
    pthread_mutex_destroy(&q->lock);
    pthread_cond_destroy(&q->cv_not_full);
    pthread_cond_destroy(&q->cv_not_empty);
    free(q->fds);
    free(q);
}

// wakes up all workers so they can die
void queue_shutdown(work_queue_t *q) {
    pthread_mutex_lock(&q->lock);
    q->shutdown = 1;
    pthread_cond_broadcast(&q->cv_not_empty);
    pthread_cond_broadcast(&q->cv_not_full);
    pthread_mutex_unlock(&q->lock);
}

// main thread pushes accepted fds here
void queue_enqueue(work_queue_t *q, int fd) {
    pthread_mutex_lock(&q->lock);
    
    // wait if full
    while (q->count == q->capacity && !q->shutdown) {
        pthread_cond_wait(&q->cv_not_full, &q->lock);
    }
    
    if (!q->shutdown) {
        q->fds[q->tail] = fd;
        q->tail = (q->tail + 1) % q->capacity;
        q->count++;
        pthread_cond_signal(&q->cv_not_empty);
    } else {
        close(fd); // throw it away if shutting down
    }
    
    pthread_mutex_unlock(&q->lock);
}

// workers pull fds from here
int queue_dequeue(work_queue_t *q) {
    pthread_mutex_lock(&q->lock);
    
    // wait if empty
    while (q->count == 0 && !q->shutdown) {
        pthread_cond_wait(&q->cv_not_empty, &q->lock);
    }
    
    // time to exit
    if (q->count == 0 && q->shutdown) {
        pthread_mutex_unlock(&q->lock);
        return -1; 
    }
    
    int fd = q->fds[q->head];
    q->head = (q->head + 1) % q->capacity;
    q->count--;
    
    pthread_cond_signal(&q->cv_not_full);
    pthread_mutex_unlock(&q->lock);
    
    return fd;
}
