#include "7ktel/data_control_machine.h"

#include <assert.h>
#include <errno.h>
#include <stdint.h>

int main(void)
{
    struct ktel_data_control_machine m;
    uint64_t first, second;

    ktel_data_control_machine_init(&m);
    assert(m.state == KTEL_DATA_MACHINE_UNKNOWN);
    assert(m.generation == 0);

    assert(ktel_data_control_machine_request(&m, true, &first) == 0);
    assert(m.state == KTEL_DATA_MACHINE_ACTIVATING);
    assert(ktel_data_control_machine_complete(&m, first, 0) == 0);
    assert(m.state == KTEL_DATA_MACHINE_ENABLED);

    assert(ktel_data_control_machine_request(&m, false, &first) == 0);
    assert(m.state == KTEL_DATA_MACHINE_DEACTIVATING);
    assert(ktel_data_control_machine_complete(&m, first, -ETIMEDOUT) == 0);
    assert(m.state == KTEL_DATA_MACHINE_FAILED);
    assert(m.last_error == -ETIMEDOUT);

    assert(ktel_data_control_machine_request(&m, true, &first) == 0);
    assert(ktel_data_control_machine_request(&m, false, &second) == 0);
    assert(second > first);
    assert(ktel_data_control_machine_complete(&m, first, 0) == -ESTALE);
    assert(m.state == KTEL_DATA_MACHINE_DEACTIVATING);
    assert(ktel_data_control_machine_complete(&m, second, 0) == 0);
    assert(m.state == KTEL_DATA_MACHINE_DISABLED);

    assert(ktel_data_control_machine_reconcile(&m, true) == 0);
    assert(m.state == KTEL_DATA_MACHINE_ENABLED);
    assert(ktel_data_control_machine_complete(&m, second, 0) == -ESTALE);
    assert(ktel_data_control_machine_request(&m, true, 0) == -EINVAL);
    assert(ktel_data_control_machine_reconcile(0, false) == -EINVAL);
    assert(ktel_data_machine_state_name(KTEL_DATA_MACHINE_UNKNOWN)[0] == 'u');
    assert(ktel_data_machine_state_name(KTEL_DATA_MACHINE_ACTIVATING)[0] == 'a');
    assert(ktel_data_machine_state_name(KTEL_DATA_MACHINE_DEACTIVATING)[0] == 'd');
    assert(ktel_data_machine_state_name(KTEL_DATA_MACHINE_FAILED)[0] == 'f');

    m.generation = UINT64_MAX;
    assert(ktel_data_control_machine_request(&m, true, &first) == -EOVERFLOW);
    assert(ktel_data_control_machine_reconcile(&m, false) == -EOVERFLOW);
    return 0;
}
