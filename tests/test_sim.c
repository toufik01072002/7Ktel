#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "7ktel/sim.h"

int main(void)
{
    struct ktel_sim_state state;

    ktel_sim_state_init(&state);
    assert(state.status == KTEL_SIM_UNKNOWN);
    assert(state.sequence == 0);
    assert(ktel_sim_status_name(state.status)[0] == 'u');

    assert(ktel_sim_state_set(&state, KTEL_SIM_ABSENT) == 0);
    assert(state.status == KTEL_SIM_ABSENT);
    assert(state.sequence == 1);

    assert(ktel_sim_state_set(&state, KTEL_SIM_ABSENT) == 0);
    assert(state.sequence == 1);

    assert(ktel_sim_state_set(&state, KTEL_SIM_PIN_REQUIRED) == 0);
    assert(state.sequence == 2);
    assert(ktel_sim_status_name(state.status)[0] == 'p');

    assert(ktel_sim_state_set(&state, KTEL_SIM_PUK_REQUIRED) == 0);
    assert(ktel_sim_state_set(&state, KTEL_SIM_READY) == 0);
    assert(ktel_sim_state_set(&state, KTEL_SIM_ERROR) == 0);
    assert(state.sequence == 5);

    assert(ktel_sim_state_set(&state, (enum ktel_sim_status)99) == -EINVAL);
    assert(state.status == KTEL_SIM_ERROR);
    assert(state.sequence == 5);
    assert(ktel_sim_state_set(NULL, KTEL_SIM_READY) == -EINVAL);
    assert(strcmp(ktel_sim_status_name((enum ktel_sim_status)99), "invalid") == 0);

    puts("SIM state tests: PASS");
    return 0;
}
