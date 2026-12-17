#ifndef SEVENKTEL_SIM_H
#define SEVENKTEL_SIM_H

#include <stdint.h>

enum ktel_sim_status {
    KTEL_SIM_UNKNOWN = 0,
    KTEL_SIM_ABSENT,
    KTEL_SIM_NOT_READY,
    KTEL_SIM_PIN_REQUIRED,
    KTEL_SIM_PUK_REQUIRED,
    KTEL_SIM_READY,
    KTEL_SIM_ERROR,
    KTEL_SIM_STATUS_COUNT
};

struct ktel_sim_state {
    enum ktel_sim_status status;
    uint64_t sequence;
};

void ktel_sim_state_init(struct ktel_sim_state *state);
int ktel_sim_state_set(struct ktel_sim_state *state,
                       enum ktel_sim_status status);
const char *ktel_sim_status_name(enum ktel_sim_status status);

#endif
