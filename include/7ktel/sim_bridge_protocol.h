#ifndef SEVENKTEL_SIM_BRIDGE_PROTOCOL_H
#define SEVENKTEL_SIM_BRIDGE_PROTOCOL_H

#include <stddef.h>
#include "7ktel/sim.h"

/*
 * Parse exactly one newline-terminated Android SIM bridge frame.
 * Returns 0 for a recognized frame and -1 for malformed or unknown input.
 */
int ktel_sim_bridge_parse(const char *frame, size_t length,
                          enum ktel_sim_status *status);

#endif
