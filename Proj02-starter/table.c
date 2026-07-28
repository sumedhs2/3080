#define _POSIX_C_SOURCE 200809L // Auto added by VSCode
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "kv.h"

static kv_table_t *global_table = NULL;

static unsigned long hash_string(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}

// malloc everything and init locks
void init_table(int num_buckets) {
    global_table = malloc(sizeof(kv_table_t));
    global_table->num_buckets = num_buckets;
    global_table->buckets = calloc(num_buckets, sizeof(kv_entry_t *));
    
    pthread_rwlock_init(&global_table->table_rwlock, NULL);
    pthread_mutex_init(&global_table->stat_lock, NULL);
    
    global_table->stat_gets = 0;
    global_table->stat_puts = 0;
    global_table->stat_dels = 0;
    global_table->stat_hits = 0;
    global_table->stat_misses = 0;
}

// walk the lists and free nodes
void free_table(void) {
    if (!global_table) return;
    for (int i = 0; i < global_table->num_buckets; i++) {
        kv_entry_t *curr = global_table->buckets[i];
        while (curr) {
            kv_entry_t *next = curr->next;
            free(curr);
            curr = next;
        }
    }
    pthread_rwlock_destroy(&global_table->table_rwlock);
    pthread_mutex_destroy(&global_table->stat_lock);
    free(global_table->buckets);
    free(global_table);
}

// add or update a key
int kv_put(const char *key, const char *val, int ttl) {
    pthread_mutex_lock(&global_table->stat_lock);
    global_table->stat_puts++;
    pthread_mutex_unlock(&global_table->stat_lock);
    unsigned long idx = hash_string(key) % global_table->num_buckets;
    time_t exp = ttl > 0 ? time(NULL) + ttl : 0;
    
    pthread_rwlock_wrlock(&global_table->table_rwlock); 
    
    kv_entry_t *curr = global_table->buckets[idx];
    while (curr) {
        if (strcmp(curr->key, key) == 0) {
            strncpy(curr->val, val, MAX_VAL_LEN - 1);
            curr->val[MAX_VAL_LEN - 1] = '\0';
            curr->expires_at = exp;
            pthread_rwlock_unlock(&global_table->table_rwlock);
            return 0;
        }
        curr = curr->next;
    }
    
    kv_entry_t *new_entry = malloc(sizeof(kv_entry_t));
    strncpy(new_entry->key, key, MAX_KEY_LEN - 1);
    new_entry->key[MAX_KEY_LEN - 1] = '\0';
    strncpy(new_entry->val, val, MAX_VAL_LEN - 1);
    new_entry->val[MAX_VAL_LEN - 1] = '\0';
    new_entry->expires_at = exp;
    new_entry->next = global_table->buckets[idx];
    global_table->buckets[idx] = new_entry;
    
    pthread_rwlock_unlock(&global_table->table_rwlock);
    return 0;
}
int kv_get(const char *key, char *out_val) {
    pthread_mutex_lock(&global_table->stat_lock);
    global_table->stat_gets++;
    pthread_mutex_unlock(&global_table->stat_lock);

    unsigned long idx = hash_string(key) % global_table->num_buckets;
    
    pthread_rwlock_rdlock(&global_table->table_rwlock); 
    
    kv_entry_t *curr = global_table->buckets[idx];
    while (curr) {
        if (strcmp(curr->key, key) == 0) {
            if (curr->expires_at > 0 && time(NULL) >= curr->expires_at) {
                break;
            }
            strcpy(out_val, curr->val);
            
            pthread_mutex_lock(&global_table->stat_lock);
            global_table->stat_hits++;
            pthread_mutex_unlock(&global_table->stat_lock);

            pthread_rwlock_unlock(&global_table->table_rwlock);
            return 0;
        }
        curr = curr->next;
    }
    
    pthread_mutex_lock(&global_table->stat_lock);
    global_table->stat_misses++;
    pthread_mutex_unlock(&global_table->stat_lock);

    pthread_rwlock_unlock(&global_table->table_rwlock);
    return -1;
}

int kv_del(const char *key) {
    pthread_mutex_lock(&global_table->stat_lock);
    global_table->stat_dels++;
    pthread_mutex_unlock(&global_table->stat_lock);

    unsigned long idx = hash_string(key) % global_table->num_buckets;
    
    pthread_rwlock_wrlock(&global_table->table_rwlock);
    
    kv_entry_t *curr = global_table->buckets[idx];
    kv_entry_t *prev = NULL;
    
    while (curr) {
        if (strcmp(curr->key, key) == 0) {
            if (prev) {
                prev->next = curr->next;
            } else {
                global_table->buckets[idx] = curr->next;
            }
            free(curr);
            pthread_rwlock_unlock(&global_table->table_rwlock);
            return 0;
        }
        prev = curr;
        curr = curr->next;
    }
    
    pthread_rwlock_unlock(&global_table->table_rwlock);
    return -1;
}

void kv_sweep(void) {
    time_t now = time(NULL);
    pthread_rwlock_wrlock(&global_table->table_rwlock);
    for (int i = 0; i < global_table->num_buckets; i++) {
        kv_entry_t *curr = global_table->buckets[i];
        kv_entry_t *prev = NULL;
        while (curr) {
            if (curr->expires_at > 0 && now >= curr->expires_at) {
                kv_entry_t *to_free = curr;
                if (prev) prev->next = curr->next;
                else global_table->buckets[i] = curr->next;
                curr = curr->next;
                free(to_free);
            } else {
                prev = curr;
                curr = curr->next;
            }
        }
    }
    pthread_rwlock_unlock(&global_table->table_rwlock);
}

void kv_stats(char *out_buf) {
    sprintf(out_buf, "STATS hits=%lu misses=%lu puts=%lu dels=%lu\n",
            global_table->stat_hits,
            global_table->stat_misses,
            global_table->stat_puts,
            global_table->stat_dels);
   
}
