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
    assert(listen(server, 1) == 0);

    child = fork();
    assert(child >= 0);
    if (child == 0) {
        int client = accept(server, NULL, NULL);
        char request[80];
        size_t used = 0;
        const char reply[] =
            "{\"api_version\":\"1\",\"empty\":true}\n";
        if (client < 0)
            _exit(2);
        while (used + 1u < sizeof(request)) {
            ssize_t got = recv(client, request + used, 1u, 0);
            if (got != 1)
                _exit(3);
            if (request[used++] == '\n')
                break;
        }
        request[used] = '\0';
        if (strcmp(request, "7KTEL/1 events-next\n") != 0)
            _exit(4);
        if (send(client, reply, sizeof(reply) - 1u, MSG_NOSIGNAL) !=
            (ssize_t)(sizeof(reply) - 1u))
            _exit(5);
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
        assert(ktel_client_apn_save(path, &profile, response,
                                    sizeof(response)) == -EINVAL);
        strcpy(profile.name, "bad\\nname");
        assert(ktel_client_apn_save(path, &profile, response,
                                    sizeof(response)) == -EINVAL);
        ktel_apn_profile_clear_secrets(&profile);
    }


    assert(waitpid(child, &status, 0) == child);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    close(server);
    unlink(path);
    puts("7Ktel client API tests: PASS");
    return 0;
}
