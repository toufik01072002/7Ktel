#ifndef SEVENKTEL_DATA_STATE_H
#define SEVENKTEL_DATA_STATE_H
#include <stdint.h>
#define KTEL_DATA_IPV4_MAX 15u
#define KTEL_DATA_IPV6_MAX 45u
#define KTEL_DATA_IFNAME_MAX 15u
enum ktel_network_registration { KTEL_REG_UNKNOWN=0, KTEL_REG_NOT_REGISTERED, KTEL_REG_SEARCHING, KTEL_REG_REGISTERED, KTEL_REG_DENIED, KTEL_REG_ROAMING, KTEL_REG_COUNT };
enum ktel_radio_technology { KTEL_RAT_UNKNOWN=0, KTEL_RAT_GPRS, KTEL_RAT_EDGE, KTEL_RAT_UMTS, KTEL_RAT_HSPA, KTEL_RAT_LTE, KTEL_RAT_NR, KTEL_RAT_COUNT };
enum ktel_data_session { KTEL_SESSION_UNKNOWN=0, KTEL_SESSION_INACTIVE, KTEL_SESSION_ACTIVATING, KTEL_SESSION_ACTIVE, KTEL_SESSION_FAILED, KTEL_SESSION_COUNT };
enum ktel_interface_state { KTEL_IF_UNKNOWN=0, KTEL_IF_DOWN, KTEL_IF_UP, KTEL_IF_COUNT };
struct ktel_data_state {
 enum ktel_network_registration registration;
 enum ktel_radio_technology technology;
 enum ktel_data_session session;
 enum ktel_interface_state interface_state;
 char interface_name[KTEL_DATA_IFNAME_MAX+1u];
 char ipv4[KTEL_DATA_IPV4_MAX+1u];
 char ipv6[KTEL_DATA_IPV6_MAX+1u];
 uint64_t rx_bytes, tx_bytes, sequence;
};
void ktel_data_state_init(struct ktel_data_state *state);
int ktel_data_state_set_registration(struct ktel_data_state *state, enum ktel_network_registration value);
int ktel_data_state_set_technology(struct ktel_data_state *state, enum ktel_radio_technology value);
int ktel_data_state_set_session(struct ktel_data_state *state, enum ktel_data_session value);
int ktel_data_state_set_interface(struct ktel_data_state *state, const char *name, enum ktel_interface_state value, uint64_t rx_bytes, uint64_t tx_bytes);
const char *ktel_registration_name(enum ktel_network_registration value);
const char *ktel_radio_technology_name(enum ktel_radio_technology value);
const char *ktel_data_session_name(enum ktel_data_session value);
const char *ktel_interface_state_name(enum ktel_interface_state value);
#endif
