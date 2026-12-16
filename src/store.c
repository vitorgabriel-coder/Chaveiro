#include "store.h"
#include <stdlib.h>
#include <string.h>

#define BUCKETS 1024

typedef struct Entry {
    char *key, *value;
    int64_t deadline; 
    struct Entry *next;
} Entry;

static Entry *table[BUCKETS];

static size_t bucket(const char *key) {
    uint32_t hash = 2166136261u;
    while (*key) {
        hash ^= (unsigned char)*key++;
        hash *= 16777619u;
    }
    return hash % BUCKETS;
}


static void remove_entry(Entry **link) {
    Entry *entry = *link;
    *link = entry->next;
    free(entry->key);
    free(entry->value);
    free(entry);
}

static Entry **find_link(const char *key) {
    Entry **link = &table[bucket(key)];
    while (*link && strcmp((*link)->key, key))
        link = &(*link)->next;
    return link;
}

static Entry **live_link(const char *key, int64_t now) {
    Entry **link = find_link(key);
    if (*link && (*link)->deadline && (*link)->deadline <= now)
        remove_entry(link);
    return link;
}

int store_set(const char *key, const char *value) {
    Entry **link = find_link(key);
    char *copy = strdup(value);
    if (!copy) return 0;
    if (!*link) {
        Entry *entry = calloc(1, sizeof *entry);
        if (!entry || !(entry->key = strdup(key))) {
            free(entry);
            free(copy);
            return 0;
        }
        *link = entry;
    }
    free((*link)->value);
    (*link)->value = copy;
    (*link)->deadline = 0;
    return 1;
}

const char *store_get(const char *key, int64_t now) {
    Entry *entry = *live_link(key, now);
    return entry ? entry->value : NULL;
}

int store_del(const char *key, int64_t now) {
    Entry **link = live_link(key, now);
    if (!*link) return 0;
    remove_entry(link);
    return 1;
}

int store_expire(const char *key, int64_t seconds, int64_t now) {
    if (seconds <= 0) return store_del(key, now);
    Entry *entry = *live_link(key, now);
    if (!entry || seconds > (INT64_MAX - now) / 1000) return 0;
    entry->deadline = now + seconds * 1000;
    return 1;
}

int64_t store_ttl(const char *key, int64_t now) {
    Entry *entry = *live_link(key, now);
    if (!entry) return -2;
    return entry->deadline ? 1 + (entry->deadline - now - 1) / 1000 : -1;
}

void store_sweep(int64_t now) {
    for (size_t i = 0; i < BUCKETS; i++) {
        Entry **link = &table[i];
        while (*link) {
            if ((*link)->deadline && (*link)->deadline <= now)
                remove_entry(link);
            else
                link = &(*link)->next;
        }
    }
}

void store_clear(void) {
    for (size_t i = 0; i < BUCKETS; i++)
        while (table[i]) remove_entry(&table[i]);
}
