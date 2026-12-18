#include "7ktel/data_control_machine.h"

#include <errno.h>

void ktel_data_control_machine_init(struct ktel_data_control_machine *m)
{
    if (!m)
        return;
    m->state = KTEL_DATA_MACHINE_UNKNOWN;
    m->generation = 0;
    m->last_error = 0;
}

int ktel_data_control_machine_request(
    struct ktel_data_control_machine *m, bool enabled,
    uint64_t *generation)
{
    if (!m || !generation)
        return -EINVAL;
    if (m->generation == UINT64_MAX)
        return -EOVERFLOW;

    ++m->generation;
    m->state = enabled ? KTEL_DATA_MACHINE_ACTIVATING :
                         KTEL_DATA_MACHINE_DEACTIVATING;
    m->last_error = 0;
    *generation = m->generation;
    return 0;
}

int ktel_data_control_machine_complete(
    struct ktel_data_control_machine *m, uint64_t generation, int result)
{
    if (!m)
        return -EINVAL;
    if (generation != m->generation)
        return -ESTALE;
    if (m->state != KTEL_DATA_MACHINE_ACTIVATING &&
        m->state != KTEL_DATA_MACHINE_DEACTIVATING)
        return -EINVAL;
    if (result > 0)
        return -EINVAL;

    if (result == 0) {
        m->state = m->state == KTEL_DATA_MACHINE_ACTIVATING ?
                   KTEL_DATA_MACHINE_ENABLED : KTEL_DATA_MACHINE_DISABLED;
        m->last_error = 0;
    } else {
        m->state = KTEL_DATA_MACHINE_FAILED;
        m->last_error = result;
    }
    return 0;
}

int ktel_data_control_machine_reconcile(
    struct ktel_data_control_machine *m, bool enabled)
{
    if (!m)
        return -EINVAL;
    if (m->generation == UINT64_MAX)
        return -EOVERFLOW;

    ++m->generation;
    m->state = enabled ? KTEL_DATA_MACHINE_ENABLED :
                         KTEL_DATA_MACHINE_DISABLED;
    m->last_error = 0;
    return 0;
}

const char *ktel_data_machine_state_name(enum ktel_data_machine_state state)
{
    switch (state) {
    case KTEL_DATA_MACHINE_UNKNOWN: return "unknown";
    case KTEL_DATA_MACHINE_DISABLED: return "disabled";
    case KTEL_DATA_MACHINE_ENABLED: return "enabled";
    case KTEL_DATA_MACHINE_ACTIVATING: return "activating";
    case KTEL_DATA_MACHINE_DEACTIVATING: return "deactivating";
    case KTEL_DATA_MACHINE_FAILED: return "failed";
    default: return "unknown";
    }
}
