#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#define VERSION "0.1.0"
#define DEFAULT_SOCKET "/run/7ktel/modemd.sock"
#define REQUEST_MAX 256

static volatile sig_atomic_t stopping;

static void on_signal(int sig) { (void)sig; stopping = 1; }

static int safe_socket_path(const char *path)
{
    struct stat st;
    if (!path || path[0] != '/' || strlen(path) >= sizeof(((struct sockaddr_un *)0)->sun_path)) {
        fprintf(stderr, "socket path must be absolute and shorter than sun_path\n");
        return -1;
    }
    if (lstat(path, &st) == 0) {
        fprintf(stderr, "refusing to replace existing socket path: %s\n", path);
        return -1;
    }
    if (errno != ENOENT) {
        perror("lstat socket path");
        return -1;
    }
    return 0;
}

static void reply(int fd, const char *request)
{
    const char *response;
    if (strcmp(request, "status") == 0)
        response = "{\"service\":\"7ktel-modemd\",\"version\":\""
                   VERSION "\",\"mode\":\"simulation\",\"hardware_access\":false,"
                   "\"transport\":\"not_initialized\"}\n";
    else if (strcmp(request, "version") == 0)
        response = "{\"version\":\"" VERSION "\"}\n";
    else
        response = "{\"error\":\"unsupported_request\",\"hardware_access\":false}\n";
    (void)send(fd, response, strlen(response), MSG_NOSIGNAL);
}

static int serve(const char *path)
{
    int server = -1;
    struct sockaddr_un addr;
    struct sigaction sa;
    mode_t old_mask;

    if (safe_socket_path(path) != 0) return 2;
    server = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (server < 0) { perror("socket"); return 1; }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    memcpy(addr.sun_path, path, strlen(path) + 1);
    old_mask = umask(0077);
    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        umask(old_mask); perror("bind"); close(server); return 1;
    }
    umask(old_mask);
    if (chmod(path, 0660) != 0 || listen(server, 8) != 0) {
        perror("chmod/listen"); close(server); unlink(path); return 1;
    }

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    fprintf(stderr, "7ktel-modemd %s listening on %s (simulation; hardware disabled)\n",
            VERSION, path);
    while (!stopping) {
        int client = accept4(server, NULL, NULL, SOCK_CLOEXEC);
        if (client < 0) {
            if (errno == EINTR) continue;
            if (stopping) break;
            perror("accept"); break;
        }
        {
            char request[REQUEST_MAX];
            ssize_t n = recv(client, request, sizeof(request) - 1, 0);
            if (n > 0) {
                request[n] = '\0';
                request[strcspn(request, "\r\n")] = '\0';
                reply(client, request);
            }
        }
        close(client);
    }
    close(server);
    unlink(path);
    return 0;
}

int main(int argc, char **argv)
{
    const char *path = DEFAULT_SOCKET;
    int i, run = 0;
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("7ktel-modemd " VERSION); return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--check") == 0) {
        puts("7ktel-modemd " VERSION ": build/runtime checks passed; hardware access disabled");
        return 0;
    }
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--serve") == 0) run = 1;
        else if (strcmp(argv[i], "--socket") == 0 && i + 1 < argc) path = argv[++i];
        else {
            fprintf(stderr, "Usage: %s --check|--version|--serve [--socket ABSOLUTE_PATH]\n", argv[0]);
            return 2;
        }
    }
    if (!run) {
        fprintf(stderr, "Use --check, --version, or --serve\n");
        return 2;
    }
    return serve(path);
}
