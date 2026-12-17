#ifndef SEVENKTEL_DATA_CONTROLLER_H
#define SEVENKTEL_DATA_CONTROLLER_H

#include <stdbool.h>

enum ktel_data_control_state {
    KTEL_DATA_CONTROL_UNAVAILABLE = 0,
    KTEL_DATA_CONTROL_DISABLED,
    KTEL_DATA_CONTROL_ENABLED
};

struct ktel_data_control_status {
    enum ktel_data_control_state state;
    bool backend_available;
};

/* Independent of telephony-ui and the legacy telephony socket. */
int ktel_data_controller_status(struct ktel_data_control_status *status);
int ktel_data_controller_set_enabled(bool enabled);

const char *ktel_data_control_state_name(enum ktel_data_control_state state);

#endif
