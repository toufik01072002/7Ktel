#define _POSIX_C_SOURCE 200809L
#include "7ktel/net_collector.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int read_text(const char *path, char *out, size_t capacity)
{
    FILE *file;
    size_t length;
    if (!path || !out || capacity < 2u) return -EINVAL;
    file = fopen(path, "r");
    if (!file) return -errno;
    if (!fgets(out, (int)capacity, file)) {
        int error = ferror(file) ? -EIO : -ENODATA;
        fclose(file);
        return error;
    }
    if (fclose(file) != 0) return -EIO;
    length = strlen(out);
    while (length && (out[length - 1u] == '\n' || out[length - 1u] == '\r' ||
                      out[length - 1u] == ' ' || out[length - 1u] == '\t'))
        out[--length] = '\0';
    return length ? 0 : -ENODATA;
}

static int read_counter(const char *path, uint64_t *value)
{
    char text[64], *end;
    unsigned long long parsed;
    int rc = read_text(path, text, sizeof(text));
    if (rc != 0) return rc;
    if (text[0] == '-') return -EINVAL;
    errno = 0;
    parsed = strtoull(text, &end, 10);
    if (errno || end == text || *end != '\0') return -EINVAL;
    *value = (uint64_t)parsed;
    return 0;
}

int ktel_net_collect(const char *root, struct ktel_data_state *state)
{
    unsigned index;
    char name[KTEL_DATA_IFNAME_MAX + 1u];
    char path[512], operstate[32];
    uint64_t rx, tx;
    enum ktel_interface_state interface_state;
    int n, rc;

    if (!root || root[0] != '/' || !state) return -EINVAL;
    for (index = 0; index < 8u; ++index) {
        n = snprintf(name, sizeof(name), "rmnet%u", index);
        if (n < 0 || (size_t)n >= sizeof(name)) return -EINVAL;
        n = snprintf(path, sizeof(path), "%s/%s", root, name);
        if (n < 0 || (size_t)n >= sizeof(path)) return -ENAMETOOLONG;
        {
            struct stat st;
            if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode))
                continue;
        }
        n = snprintf(path, sizeof(path), "%s/%s/operstate", root, name);
        if (n < 0 || (size_t)n >= sizeof(path)) return -ENAMETOOLONG;
        rc = read_text(path, operstate, sizeof(operstate));
        if (rc != 0) continue;
        if (strcmp(operstate, "up") == 0)
            interface_state = KTEL_IF_UP;
        else if (strcmp(operstate, "down") == 0 ||
                 strcmp(operstate, "dormant") == 0 ||
                 strcmp(operstate, "lowerlayerdown") == 0)
            interface_state = KTEL_IF_DOWN;
        else
            interface_state = KTEL_IF_UNKNOWN;

        n = snprintf(path, sizeof(path), "%s/%s/statistics/rx_bytes", root, name);
        if (n < 0 || (size_t)n >= sizeof(path)) return -ENAMETOOLONG;
        rc = read_counter(path, &rx);
        if (rc != 0) continue;
        n = snprintf(path, sizeof(path), "%s/%s/statistics/tx_bytes", root, name);
        if (n < 0 || (size_t)n >= sizeof(path)) return -ENAMETOOLONG;
        rc = read_counter(path, &tx);
        if (rc != 0) continue;
        return ktel_data_state_set_interface(state, name, interface_state, rx, tx);
    }
    (void)ktel_data_state_set_interface(state, NULL, KTEL_IF_UNKNOWN, 0, 0);
    return -ENOENT;
}
