#ifndef SEVENKTEL_CLIENT_H
#define SEVENKTEL_CLIENT_H

#include <stddef.h>
#include "7ktel/apn.h"

#define KTEL_CLIENT_SOCKET_DEFAULT "/run/7ktel/modemd.sock"
#define KTEL_CLIENT_RESPONSE_MAX 4096u
#define KTEL_CLIENT_TIMEOUT_MS 2000

/*
 * Send one API v1 command to 7ktel-modemd.
 *
 * command is the command name without the "7KTEL/1 " prefix, for example
 * "status" or "events-next". The response buffer receives one JSON line,
 * including its terminating NUL but excluding the newline.
 *
 * Returns 0 on success or a negative errno value on failure.
 */
int ktel_client_request(const char *socket_path,
                        const char *command,
                        char *response,
                        size_t response_capacity);

#endif

int ktel_client_apn_save(const char *socket_path,
                         const struct ktel_apn_profile *profile,
                         char *response, size_t response_capacity);
