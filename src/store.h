#ifndef STORE_H
#define STORE_H
#include <stdint.h>

int store_set(const char *key, const char *value);
const char *store_get(const char *key, int64_t now);
int store_del(const char *key, int64_t now);
int store_expire(const char *key, int64_t seconds, int64_t now);
int64_t store_ttl(const char *key, int64_t now);
void store_sweep(int64_t now);
void store_clear(void);
#endif
