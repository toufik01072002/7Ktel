#include "7ktel/data_controller.h"
#include "7ktel/data_backend.h"

#include <errno.h>

int ktel_data_controller_status(struct ktel_data_control_status *status)
{
    bool enabled = false;

    if (!status)
        return -EINVAL;

    status->backend_available = ktel_data_backend_available() != 0;
    status->state = KTEL_DATA_CONTROL_UNAVAILABLE;

    if (!status->backend_available)
        return 0;

    if (ktel_data_backend_get_enabled(&enabled) != 0)
        return -EIO;

    status->state = enabled ? KTEL_DATA_CONTROL_ENABLED :
                              KTEL_DATA_CONTROL_DISABLED;
    return 0;
}

int ktel_data_controller_set_enabled(bool enabled)
{
    bool actual = false;
    int rc;

    if (!ktel_data_backend_available())
        return -ENOTSUP;

    rc = ktel_data_backend_set_enabled(enabled);
    if (rc != 0)
        return rc;

    rc = ktel_data_backend_get_enabled(&actual);
    if (rc != 0)
        return rc;

    return actual == enabled ? 0 : -EIO;
}

const char *ktel_data_control_state_name(enum ktel_data_control_state state)
{
    switch (state) {
    case KTEL_DATA_CONTROL_UNAVAILABLE: return "unavailable";
    case KTEL_DATA_CONTROL_DISABLED: return "disabled";
    case KTEL_DATA_CONTROL_ENABLED: return "enabled";
    default: return "unavailable";
    }
}
