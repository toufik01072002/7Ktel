#ifndef SEVENKTEL_NET_COLLECTOR_H
#define SEVENKTEL_NET_COLLECTOR_H
#include "7ktel/data_state.h"

/* Read only Linux sysfs telemetry. root is normally /sys/class/net. */
int ktel_net_collect(const char *root, struct ktel_data_state *state);

#endif
