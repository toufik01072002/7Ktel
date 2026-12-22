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
    assert(ktel_ofono_map_registration("registered") == KTEL_REG_REGISTERED);
    assert(ktel_ofono_map_registration("roaming") == KTEL_REG_ROAMING);
    assert(ktel_ofono_map_registration("searching") == KTEL_REG_SEARCHING);
    assert(ktel_ofono_map_registration("denied") == KTEL_REG_DENIED);
    assert(ktel_ofono_map_registration("unregistered") == KTEL_REG_NOT_REGISTERED);
    assert(ktel_ofono_map_registration("unknown") == KTEL_REG_UNKNOWN);
    assert(ktel_ofono_map_technology("gprs") == KTEL_RAT_GPRS);
    assert(ktel_ofono_map_technology("edge") == KTEL_RAT_EDGE);
    assert(ktel_ofono_map_technology("umts") == KTEL_RAT_UMTS);
    assert(ktel_ofono_map_technology("hspa") == KTEL_RAT_HSPA);
    assert(ktel_ofono_map_technology("lte") == KTEL_RAT_LTE);
    assert(ktel_ofono_map_technology("nr") == KTEL_RAT_NR);
    assert(ktel_ofono_map_technology("unknown") == KTEL_RAT_UNKNOWN);
    return 0;
}
