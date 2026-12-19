#include "common.h"
#include "store.h"
#include <poll.h>
#include <signal.h>
#include <time.h>

#define CLIENTS 64
const char *execute(char *line, int64_t now);

static volatile sig_atomic_t running = 1;
static void stop(int sig) { (void)sig; running = 0; }

static int64_t now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

typedef struct {
    char line[LIMIT + 1];
    size_t used;
} Client;

static int receive_commands(int fd, Client *client) {
    char buf[1024], reply[LIMIT + 2];
    ssize_t n = recv(fd, buf, sizeof buf, 0);
    if (n <= 0) return 0;
    for (ssize_t i = 0; i < n; i++) {
        if (buf[i] == '\n') {
            size_t len = client->used;
            if (len && client->line[len-1] == '\r') len--;
            client->line[len] = 0;
            if (strchr(client->line, '\r')) return 0;
            const char *result = execute(client->line, now_ms());
            int size = snprintf(reply, sizeof reply, "%s\n", result);
            client->used = 0;
            // Desconecta leitores lentos para preservar o loop de eventos.
            if (send(fd, reply, size, MSG_DONTWAIT) != size) return 0;
        } else {
            if (!buf[i] || client->used == LIMIT) return 0;
            client->line[client->used++] = buf[i];
        }
    }
    return 1;
}

int main(void) {
    struct sockaddr_in addr = address();
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    if (bind(listener, (void *)&addr, sizeof addr) || listen(listener, CLIENTS)) {
        perror("servidor");
        return 1;
    }
    signal(SIGPIPE, SIG_IGN);
    signal(SIGINT, stop);
    signal(SIGTERM, stop);
    static Client clients[CLIENTS + 1];
    struct pollfd fds[CLIENTS + 1];
    for (int i = 0; i <= CLIENTS; i++)
        fds[i] = (struct pollfd){.fd = i ? -1 : listener, .events = POLLIN};
    printf("Mini Redis em 127.0.0.1:%u\n", ntohs(addr.sin_port));
    fflush(stdout);
    int64_t next = now_ms() + 1000;
    int status = 0;
    while (running) {
        if (poll(fds, CLIENTS + 1, 500) < 0) {
            if (errno == EINTR) continue;
            perror("poll");
            status = 1;
            break;
        }
        if (fds[0].revents & POLLIN) {
            int fd = accept(listener, NULL, NULL);
            if (fd >= 0) {
                int i = 1;
                while (i <= CLIENTS && fds[i].fd >= 0) i++;
                if (i > CLIENTS) close(fd);
                else {
                    fds[i].fd = fd;
                    clients[i].used = 0;
                }
            }
        }
        for (int i = 1; i <= CLIENTS; i++) {
            if (!fds[i].revents) continue;
            if (!(fds[i].revents & POLLIN) || !receive_commands(fds[i].fd, &clients[i])) {
                close(fds[i].fd);
                fds[i].fd = -1;
            }
        }
        int64_t now = now_ms();
        if (now >= next) {
            store_sweep(now);
            next = now + 1000;
        }
    }
    for (int i = 0; i <= CLIENTS; i++)
        if (fds[i].fd >= 0) close(fds[i].fd);
    store_clear();
    return status;
}
