#include "7ktel/data_backend.h"

#include <errno.h>

/*
 * No PDP activation/deactivation command has been validated for the installed
 * modem firmware. Do not borrow the legacy Telephony-UI socket or send
 * guessed SIPC5 commands. Keep the production backend unavailable.
 */
int ktel_data_backend_available(void)
{
    return 0;
}

int ktel_data_backend_set_enabled(bool enabled)
{
    (void)enabled;
    return -ENOTSUP;
}

int ktel_data_backend_get_enabled(bool *enabled)
{
    if (!enabled)
        return -EINVAL;
    return -ENOTSUP;
}
