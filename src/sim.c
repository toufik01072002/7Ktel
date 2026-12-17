#include <errno.h>
#include "7ktel/sim.h"

void ktel_sim_state_init(struct ktel_sim_state *state)
{
    if (!state)
        return;
    state->status = KTEL_SIM_UNKNOWN;
    state->sequence = 0;
}

int ktel_sim_state_set(struct ktel_sim_state *state,
                       enum ktel_sim_status status)
{
    if (!state || status < KTEL_SIM_UNKNOWN ||
        status >= KTEL_SIM_STATUS_COUNT)
        return -EINVAL;
    if (state->status != status) {
        state->status = status;
        ++state->sequence;
    }
    return 0;
}

const char *ktel_sim_status_name(enum ktel_sim_status status)
{
    switch (status) {
    case KTEL_SIM_UNKNOWN: return "unknown";
    case KTEL_SIM_ABSENT: return "absent";
    case KTEL_SIM_NOT_READY: return "not_ready";
    case KTEL_SIM_PIN_REQUIRED: return "pin_required";
    case KTEL_SIM_PUK_REQUIRED: return "puk_required";
    case KTEL_SIM_READY: return "ready";
    case KTEL_SIM_ERROR: return "error";
    default: return "invalid";
    }
}
