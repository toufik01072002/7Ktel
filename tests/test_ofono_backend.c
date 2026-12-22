#include <assert.h>
#include <stddef.h>
#include <stddef.h>
#include "7ktel/ofono_backend.h"

int main(void)
{
    assert(ktel_ofono_map_sim_status(0, NULL, NULL) == KTEL_SIM_ABSENT);
    assert(ktel_ofono_map_sim_status(1, "pin", NULL) == KTEL_SIM_PIN_REQUIRED);
    assert(ktel_ofono_map_sim_status(1, "puk", NULL) == KTEL_SIM_PUK_REQUIRED);
    assert(ktel_ofono_map_sim_status(1, "none", NULL) == KTEL_SIM_NOT_READY);
    assert(ktel_ofono_map_sim_status(1, NULL, "213123456789012") == KTEL_SIM_READY);
    assert(ktel_ofono_map_sim_status(1, "none", "213123456789012") == KTEL_SIM_READY);
    return 0;
}
