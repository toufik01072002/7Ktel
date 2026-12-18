#ifndef SEVENKTEL_DATA_CONTROL_MACHINE_H
#define SEVENKTEL_DATA_CONTROL_MACHINE_H

#include <stdbool.h>
#include <stdint.h>

enum ktel_data_machine_state {
    KTEL_DATA_MACHINE_UNKNOWN = 0,
    KTEL_DATA_MACHINE_DISABLED,
    KTEL_DATA_MACHINE_ENABLED,
    KTEL_DATA_MACHINE_ACTIVATING,
    KTEL_DATA_MACHINE_DEACTIVATING,
    KTEL_DATA_MACHINE_FAILED
};

struct ktel_data_control_machine {
    enum ktel_data_machine_state state;
    uint64_t generation;
    int last_error;
};

/* A fresh daemon starts unknown until modem state is authoritatively read. */
void ktel_data_control_machine_init(struct ktel_data_control_machine *machine);

/* Begin a request and return its generation token. This performs no I/O. */
int ktel_data_control_machine_request(
    struct ktel_data_control_machine *machine, bool enabled,
    uint64_t *generation);

/*
 * Complete only from a verified backend result: result is zero on confirmed
 * success or a negative errno-style value on failure. Stale tokens are
 * rejected with -ESTALE. This function performs no I/O.
 */
int ktel_data_control_machine_complete(
    struct ktel_data_control_machine *machine, uint64_t generation,
    int result);

/* Reconcile only from an authoritative modem observation. */
int ktel_data_control_machine_reconcile(
    struct ktel_data_control_machine *machine, bool enabled);

const char *ktel_data_machine_state_name(enum ktel_data_machine_state state);

#endif
