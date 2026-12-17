#define _POSIX_C_SOURCE 200809L
#include "7ktel/net_collector.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <sys/socket.h>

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

static int read_flags(const char *path, unsigned long *value)
{
    char text[64], *end;
    unsigned long parsed;
    int rc = read_text(path, text, sizeof(text));
    if (rc != 0) return rc;
    errno = 0;
    parsed = strtoul(text, &end, 0);
    if (errno || end == text || *end != '\\0') return -EINVAL;
    *value = parsed;
    return 0;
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


int ktel_net_read_addresses(const char *ifname, char *ipv4, size_t ipv4_size,
                            char *ipv6, size_t ipv6_size)
{
    struct ifaddrs *all = NULL, *it;
    int found = 0;
    if (!ifname || !ifname[0] || !ipv4 || !ipv4_size || !ipv6 || !ipv6_size)
        return -EINVAL;
    ipv4[0] = '\0';
    ipv6[0] = '\0';
    if (getifaddrs(&all) != 0) return -errno;
    for (it = all; it; it = it->ifa_next) {
        int family;
        char address[INET6_ADDRSTRLEN];
        const void *source;
        if (!it->ifa_addr || strcmp(it->ifa_name, ifname) != 0) continue;
        family = it->ifa_addr->sa_family;
        if (family == AF_INET && !ipv4[0]) {
            source = &((struct sockaddr_in *)it->ifa_addr)->sin_addr;
            if (!inet_ntop(AF_INET, source, address, sizeof(address))) continue;
            if (strlen(address) >= ipv4_size) continue;
            snprintf(ipv4, ipv4_size, "%s", address);
            found = 1;
        } else if (family == AF_INET6 && !ipv6[0]) {
            source = &((struct sockaddr_in6 *)it->ifa_addr)->sin6_addr;
            if (!inet_ntop(AF_INET6, source, address, sizeof(address))) continue;
            if (strlen(address) >= ipv6_size) continue;
            snprintf(ipv6, ipv6_size, "%s", address);
            found = 1;
        }
    }
    freeifaddrs(all);
    return found ? 0 : -ENOENT;
}

int ktel_net_collect(const char *root, struct ktel_data_state *state)
{
    unsigned index;
    char name[KTEL_DATA_IFNAME_MAX + 1u];
    char path[512], operstate[32];
    uint64_t rx, tx;
    unsigned long flags;
    int carrier, have_flags, have_carrier;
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
        n = snprintf(path, sizeof(path), "%s/%s/flags", root, name);
        if (n < 0 || (size_t)n >= sizeof(path)) return -ENAMETOOLONG;
        have_flags = read_flags(path, &flags) == 0;
        n = snprintf(path, sizeof(path), "%s/%s/carrier", root, name);
        if (n < 0 || (size_t)n >= sizeof(path)) return -ENAMETOOLONG;
        {
            uint64_t carrier_value = 0;
            have_carrier = read_counter(path, &carrier_value) == 0 &&
                           carrier_value <= 1u;
            carrier = have_carrier ? (int)carrier_value : -1;
        }

        /*
         * Some point-to-point drivers report operstate=unknown even while
         * the interface is administratively up and has a lower-layer link.
         * Prefer kernel flags/carrier when available; retain operstate as
         * a compatibility fallback for synthetic/older sysfs trees.
         */
        if (have_flags && !(flags & 0x1UL))
            interface_state = KTEL_IF_DOWN;
        else if (have_flags && (flags & 0x10000UL))
            interface_state = KTEL_IF_UP;
        else if (have_flags && have_carrier)
            interface_state = carrier ? KTEL_IF_UP : KTEL_IF_DOWN;
        else if (strcmp(operstate, "up") == 0)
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
        {
            int set_rc = ktel_data_state_set_interface(state, name, interface_state, rx, tx);
            if (set_rc != 0) return set_rc;
            state->ipv4[0] = '\0';
            state->ipv6[0] = '\0';
            (void)ktel_net_read_addresses(name, state->ipv4, sizeof(state->ipv4),
                                          state->ipv6, sizeof(state->ipv6));
            return 0;
        }
    }
    (void)ktel_data_state_set_interface(state, NULL, KTEL_IF_UNKNOWN, 0, 0);
    state->ipv4[0] = '\0';
    state->ipv6[0] = '\0';
    return -ENOENT;
}
