#include "common.h"
#include "store.h"
#include <strings.h>
#include <inttypes.h>

const char *execute(char *line, int64_t now) {
    static char number[32];
    const char *error = "ERR comando ou argumentos inválidos";
    char *save;
    char *cmd = strtok_r(line, " \t", &save);
    if (!cmd) return error;
    char *key = strtok_r(NULL, " \t", &save);
    if (!strcasecmp(cmd, "PING") && !key) return "PONG";
    if (!key) return error;
    if (!strcasecmp(cmd, "SET")) {
        if (!save) return error;
        char *value = save + strspn(save, " \t");
        if (!*value) return error;
        return store_set(key, value) ? "OK" : "ERR memória insuficiente";
    }
    char *arg = strtok_r(NULL, " \t", &save);
    if (!strcasecmp(cmd, "EXPIRE")) {
        if (!arg || strtok_r(NULL, " \t", &save)) return error;
        char *end;
        errno = 0;
        long long seconds = strtoll(arg, &end, 10);
        if (errno || *end || seconds > (INT64_MAX - now) / 1000) return error;
        return store_expire(key, seconds, now) ? "1" : "0";
    }
    if (arg) return error;
    if (!strcasecmp(cmd, "GET")) {
        const char *value = store_get(key, now);
        return value ? value : "(nil)";
    }
    if (!strcasecmp(cmd, "DEL")) return store_del(key, now) ? "1" : "0";
    if (!strcasecmp(cmd, "TTL")) {
        snprintf(number, sizeof number, "%" PRId64, store_ttl(key, now));
        return number;
    }
    return error;
}
