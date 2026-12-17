#ifndef SEVENKTEL_NET_COLLECTOR_H
#define SEVENKTEL_NET_COLLECTOR_H
#include "7ktel/data_state.h"
#include <stddef.h>

/* Read only Linux sysfs telemetry. root is normally /sys/class/net. */
int ktel_net_collect(const char *root, struct ktel_data_state *state);
int ktel_net_read_addresses(const char *ifname, char *ipv4, size_t ipv4_size,
                            char *ipv6, size_t ipv6_size);

#endif
