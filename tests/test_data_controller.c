#include "7ktel/data_controller.h"

#include <assert.h>
#include <errno.h>

int main(void)
{
    struct ktel_data_control_status status;

    assert(ktel_data_controller_status(&status) == 0);
    assert(status.backend_available == false);
    assert(status.state == KTEL_DATA_CONTROL_UNAVAILABLE);

    assert(ktel_data_controller_set_enabled(true) == -ENOTSUP);
    assert(ktel_data_controller_set_enabled(false) == -ENOTSUP);

    assert(ktel_data_controller_status(0) == -EINVAL);
    assert(ktel_data_control_state_name(KTEL_DATA_CONTROL_UNAVAILABLE)[0] == 'u');
    assert(ktel_data_control_state_name(KTEL_DATA_CONTROL_DISABLED)[0] == 'd');
    assert(ktel_data_control_state_name(KTEL_DATA_CONTROL_ENABLED)[0] == 'e');

    return 0;
}
