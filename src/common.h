#ifndef COMMON_H
#define COMMON_H
#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define LIMIT 4096

static inline struct sockaddr_in address(void) {
    const char *s = getenv("MINI_PORT");
    char *end;
    long port = strtol(s ? s : "6380", &end, 10);
    if (*end || port < 1 || port > 65535) {
        fprintf(stderr, "Porta inválida\n");
        exit(1);
    }
    return (struct sockaddr_in){.sin_family = AF_INET,
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK), .sin_port = htons(port)};
}
#endif
