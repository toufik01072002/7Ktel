#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "7ktel/client.h"

static void usage(const char *program)
{
    fprintf(stderr,
        "Usage: %s [--socket ABSOLUTE_PATH] COMMAND\n"
        "Commands: status version sim-status sim-identity event-stats "
        "events-next route-stats dispatch-stats data-status data-preflight data-control-status "
        "data-enable data-disable apn-status\n",
        program);
}

int main(int argc, char **argv)
{
    const char *socket_path = NULL;
    const char *command = NULL;
    char response[KTEL_CLIENT_RESPONSE_MAX];
    int i;
    int rc;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--socket") == 0) {
            if (socket_path || i + 1 >= argc) {
                usage(argv[0]);
                return 2;
            }
            socket_path = argv[++i];
        } else if (!command) {
            command = argv[i];
        } else {
            usage(argv[0]);
            return 2;
        }
    }

    if (!command) {
        usage(argv[0]);
        return 2;
    }

    rc = ktel_client_request(socket_path, command, response,
                             sizeof(response));
    if (rc != 0) {
        fprintf(stderr, "7ktelctl: request failed: %s (%d)\n",
                strerror(-rc), rc);
        return 1;
    }

    puts(response);
    return 0;
}
