#ifndef SEVENKTEL_DATA_CONTROL_MACHINE_H
#define SEVENKTEL_DATA_CONTROL_MACHINE_H
#include <stdbool.h>
#include <stdint.h>
enum ktel_data_machine_state { KTEL_DATA_MACHINE_UNKNOWN=0, KTEL_DATA_MACHINE_DISABLED, KTEL_DATA_MACHINE_ENABLED, KTEL_DATA_MACHINE_ACTIVATING, KTEL_DATA_MACHINE_DEACTIVATING, KTEL_DATA_MACHINE_FAILED };
struct ktel_data_control_machine { enum ktel_data_machine_state state; uint64_t generation; uint64_t deadline_ms; int last_error; };
void ktel_data_control_machine_init(struct ktel_data_control_machine *machine);
int ktel_data_control_machine_request(struct ktel_data_control_machine *machine, bool enabled, uint64_t now_ms, uint64_t timeout_ms, uint64_t *generation);
int ktel_data_control_machine_complete(struct ktel_data_control_machine *machine, uint64_t generation, int result);
int ktel_data_control_machine_expire(struct ktel_data_control_machine *machine, uint64_t generation, uint64_t now_ms);
int ktel_data_control_machine_reconcile(struct ktel_data_control_machine *machine, bool enabled);
const char *ktel_data_machine_state_name(enum ktel_data_machine_state state);
#endif
