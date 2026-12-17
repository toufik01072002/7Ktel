#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>
#include "7ktel/client.h"

static int read_request(int fd, char *buffer, size_t capacity)
{
    size_t used = 0;
    while (used + 1u < capacity) {
        ssize_t n = recv(fd, buffer + used, 1u, 0);
        if (n != 1)
            return -1;
        if (buffer[used++] == '\n') {
            buffer[used] = '\0';
            return 0;
        }
    }
    buffer[used] = '\0';
    return -1;
}

static int send_reply(int fd, const char *reply)
{
    size_t length = strlen(reply);
    return send(fd, reply, length, MSG_NOSIGNAL) == (ssize_t)length ? 0 : -1;
}

int main(void)
{
    char path[sizeof(((struct sockaddr_un *)0)->sun_path)];
    char response[KTEL_CLIENT_RESPONSE_MAX];
    struct sockaddr_un address;
    int server;
    pid_t child;
    int status;
    int n;

    n = snprintf(path, sizeof(path), "/tmp/7ktel-client-%ld.sock",
                 (long)getpid());
    assert(n > 0 && (size_t)n < sizeof(path));

    server = socket(AF_UNIX, SOCK_STREAM, 0);
    assert(server >= 0);
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    memcpy(address.sun_path, path, strlen(path) + 1u);
    assert(bind(server, (struct sockaddr *)&address, sizeof(address)) == 0);
    assert(listen(server, 2) == 0);

    child = fork();
    assert(child >= 0);
    if (child == 0) {
        int client;
        char request[512];
        const char events_reply[] =
            "{\"api_version\":\"1\",\"empty\":true}\n";
        const char apn_reply[] =
            "{\"api_version\":\"1\",\"saved\":true,\"credentials_exposed\":false}\n";
        const char expected_apn[] =
            "7KTEL/1 apn-save\n"
            "Test profile\n"
            "internet.example\n"
            "pap\n"
            "user\n"
            "secret\n"
            ".\n";

        client = accept(server, NULL, NULL);
        if (client < 0 || read_request(client, request, sizeof(request)) != 0 ||
            strcmp(request, "7KTEL/1 events-next\n") != 0 ||
            send_reply(client, events_reply) != 0)
            _exit(2);
        close(client);

        client = accept(server, NULL, NULL);
        if (client < 0)
            _exit(3);
        {
            size_t used = 0;
            int complete = 0;
            while (used + 1u < sizeof(request)) {
                ssize_t got = recv(client, request + used, 1u, 0);
                if (got != 1)
                    break;
                ++used;
                if (used >= 3u &&
                    memcmp(request + used - 3u, ".\n", 2u) == 0) {
                    complete = 1;
                    break;
                }
            }
            request[used] = '\0';
            if (!complete || strcmp(request, expected_apn) != 0 ||
                send_reply(client, apn_reply) != 0)
                _exit(4);
        }
        close(client);
        close(server);
        _exit(0);
    }

    assert(ktel_client_request(path, "events-next", response,
                               sizeof(response)) == 0);
    assert(strcmp(response,
                  "{\"api_version\":\"1\",\"empty\":true}") == 0);
    assert(ktel_client_request(path, "events-next\nstatus", response,
                               sizeof(response)) == -EINVAL);
    assert(ktel_client_request("relative.sock", "status", response,
                               sizeof(response)) == -ENAMETOOLONG);
    assert(ktel_client_request(path, "status", response, 1u) == -EINVAL);
    {
        struct ktel_apn_profile profile = {0};
        strcpy(profile.name, "Test profile");
        strcpy(profile.apn, "internet.example");
        profile.auth = KTEL_APN_AUTH_PAP;
        strcpy(profile.username, "user");
        strcpy(profile.password, "secret");

        strcpy(profile.name, "bad\nname");
        assert(ktel_client_apn_save(path, &profile, response,
                                    sizeof(response)) == -EINVAL);
        strcpy(profile.name, "Test profile");

        assert(ktel_client_apn_save(path, &profile, response,
                                    sizeof(response)) == 0);
        assert(strcmp(response,
                      "{\"api_version\":\"1\",\"saved\":true,\"credentials_exposed\":false}") == 0);
        assert(strstr(response, "user") == NULL);
        assert(strstr(response, "secret") == NULL);
        ktel_apn_profile_clear_secrets(&profile);
    }

    assert(waitpid(child, &status, 0) == child);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    close(server);
    unlink(path);
    puts("7Ktel client API tests: PASS");
    return 0;
}
