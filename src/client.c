#include "common.h"
#include <signal.h>

int main(void) {
    struct sockaddr_in addr = address();
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (connect(fd, (void *)&addr, sizeof addr)) {
        perror("conexão");
        return 1;
    }
    signal(SIGPIPE, SIG_IGN);
    char *line = NULL, reply[LIMIT + 2];
    size_t cap = 0;
    int status = 0;
    FILE *input = fdopen(fd, "r");
    if (!input) { perror("fdopen"); close(fd); return 1; }
    while (1) {
        if (isatty(STDIN_FILENO)) { printf("mini> "); fflush(stdout); }
        ssize_t n = getline(&line, &cap, stdin);
        if (n < 0) break;
        if (n && line[n-1] == '\n') n--;
        if (n && line[n-1] == '\r') n--;
        line[n] = 0;
        if (!strcmp(line, "quit")) break;
        if (n > LIMIT) { fprintf(stderr, "Limite de 4096 bytes\n"); continue; }
        line[n++] = '\n';
        if (send(fd, line, n, 0) != n || !fgets(reply, sizeof reply, input)
            || !strchr(reply, '\n')) {
            fprintf(stderr, "Conexão encerrada\n");
            status = 1;
            break;
        }
        fputs(reply, stdout);
    }
    free(line);
    fclose(input);
    return status;
}
