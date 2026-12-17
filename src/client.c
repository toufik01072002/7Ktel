#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>
#include "7ktel/client.h"

static int valid_command(const char *command)
{
    size_t i;
    if (!command || !command[0])
        return 0;
    for (i = 0; command[i]; ++i) {
        char c = command[i];
        if (i >= 64u)
            return 0;
        if (!((c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '-'))
            return 0;
    }
    return 1;
}

static int send_request(int fd, const char *request, size_t length)
{
    size_t sent = 0;
    while (sent < length) {
        ssize_t n = send(fd, request + sent, length - sent, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -errno;
        }
        if (n == 0)
            return -EPIPE;
        sent += (size_t)n;
    }
    return 0;
}

int ktel_client_request(const char *socket_path,
                        const char *command,
                        char *response,
                        size_t response_capacity)
{
    const char *path = socket_path ? socket_path : KTEL_CLIENT_SOCKET_DEFAULT;
    struct sockaddr_un address;
    struct timeval timeout;
    char request[80];
    int request_length;
    int fd;
    size_t used = 0;
    int rc;

    if (!valid_command(command) || !response || response_capacity < 2u)
        return -EINVAL;
    if (path[0] != '/' || strlen(path) >= sizeof(address.sun_path))
        return -ENAMETOOLONG;

    request_length = snprintf(request, sizeof(request), "7KTEL/1 %s\n",
                              command);
    if (request_length < 0 || (size_t)request_length >= sizeof(request))
        return -EINVAL;

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0)
        return -errno;

    timeout.tv_sec = KTEL_CLIENT_TIMEOUT_MS / 1000;
    timeout.tv_usec = (KTEL_CLIENT_TIMEOUT_MS % 1000) * 1000;
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout,
                   sizeof(timeout)) != 0 ||
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout,
                   sizeof(timeout)) != 0) {
        rc = -errno;
        close(fd);
        return rc;
    }

    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    memcpy(address.sun_path, path, strlen(path) + 1u);
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) != 0) {
        rc = -errno;
        close(fd);
        return rc;
    }

    rc = send_request(fd, request, (size_t)request_length);
    if (rc != 0) {
        close(fd);
        return rc;
    }

    while (used + 1u < response_capacity) {
        char c;
        ssize_t n = recv(fd, &c, 1u, 0);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            rc = -errno;
            close(fd);
            return rc;
        }
        if (n == 0) {
            close(fd);
            return -EPROTO;
        }
        if (c == '\n') {
            response[used] = '\0';
            close(fd);
            return 0;
        }
        if (c == '\0' || c == '\r') {
            close(fd);
            return -EPROTO;
        }
        response[used++] = c;
    }

    response[used] = '\0';
    close(fd);
    return -EMSGSIZE;
}


static int safe_field(const char *value)
{
    return value && !strchr(value, '\n') && !strchr(value, '\r');
}

int ktel_client_apn_save(const char *socket_path,
                         const struct ktel_apn_profile *profile,
                         char *response, size_t response_capacity)
{
    const char *path = socket_path ? socket_path : KTEL_CLIENT_SOCKET_DEFAULT;
    struct sockaddr_un address;
    struct timeval timeout;
    char request[512];
    const char *auth;
    int length, fd, rc;
    size_t used = 0;
    if (!profile || !response || response_capacity < 2u ||
        ktel_apn_profile_validate(profile) != 0 ||
        !safe_field(profile->name) || !safe_field(profile->apn) ||
        !safe_field(profile->username) || !safe_field(profile->password))
        return -EINVAL;
    auth = ktel_apn_auth_name(profile->auth);
    if (!auth) return -EINVAL;
    length = snprintf(request, sizeof(request),
        "7KTEL/1 apn-save\n%s\n%s\n%s\n%s\n%s\n.\n",
        profile->name, profile->apn, auth, profile->username, profile->password);
    if (length < 0 || (size_t)length >= sizeof(request)) return -EMSGSIZE;
    if (path[0] != '/' || strlen(path) >= sizeof(address.sun_path))
        return -ENAMETOOLONG;
    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -errno;
    timeout.tv_sec = KTEL_CLIENT_TIMEOUT_MS / 1000;
    timeout.tv_usec = (KTEL_CLIENT_TIMEOUT_MS % 1000) * 1000;
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) ||
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout))) {
        rc = -errno; close(fd); return rc;
    }
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    memcpy(address.sun_path, path, strlen(path) + 1u);
    if (connect(fd, (struct sockaddr *)&address, sizeof(address))) {
        rc = -errno; close(fd); return rc;
    }
    rc = send_request(fd, request, (size_t)length);
    memset(request, 0, sizeof(request));
    if (rc) { close(fd); return rc; }
    while (used + 1u < response_capacity) {
        char c;
        ssize_t n = recv(fd, &c, 1u, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            rc = -errno; close(fd); return rc;
        }
        if (!n) { close(fd); return -EPROTO; }
        if (c == '\n') {
            response[used] = '\0'; close(fd); return 0;
        }
        if (c == '\0' || c == '\r') { close(fd); return -EPROTO; }
        response[used++] = c;
    }
    response[used] = '\0';
    close(fd);
    return -EMSGSIZE;
}
